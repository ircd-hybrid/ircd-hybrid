/*
 * SPDX-FileCopyrightText: 1997-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file resolver.c
 * @brief Asynchronous DNS resolver implementation.
 */

#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/uio.h>

#include "address.h"
#include "dns.h"
#include "io_random.h"
#include "io_socket.h"
#include "io_string.h"
#include "io_time.h"
#include "list.h"
#include "memory.h"
#include "resolver.h"
#include "resolver_config.h"

enum
{
  RESOLVER_UDP_MESSAGE_CAPACITY = 1024,
  RESOLVER_READ_PACKET_BUDGET = 64,
  RESOLVER_INITIAL_TIMEOUT_MS = 4000,
  RESOLVER_TIMEOUT_SCAN_INTERVAL_MS = 1000,
  RESOLVER_MAX_ROUNDS = 2,
  RESOLVER_MAX_PENDING_REQUESTS = 4096
};

_Static_assert(RESOLVER_MAX_PENDING_REQUESTS <= UINT16_MAX + 1U,
               "resolver request limit exceeds transaction ID space");

enum resolver_nameserver_state
{
  RESOLVER_NAMESERVER_STATE_UNQUERIED = 0,
  RESOLVER_NAMESERVER_STATE_QUERIED,
  RESOLVER_NAMESERVER_STATE_EXCLUDED
};

enum resolver_response_result
{
  RESOLVER_RESPONSE_RESULT_MATCH,
  RESOLVER_RESPONSE_RESULT_NO_MATCH,
  RESOLVER_RESPONSE_RESULT_MALFORMED
};

enum resolver_response_disposition
{
  RESOLVER_RESPONSE_DISPOSITION_PROCESS,
  RESOLVER_RESPONSE_DISPOSITION_RETRY,
  RESOLVER_RESPONSE_DISPOSITION_EXCLUDE
};

enum resolver_completion_type
{
  RESOLVER_COMPLETION_TYPE_NAME,
  RESOLVER_COMPLETION_TYPE_ADDRESSES
};

union resolver_callback
{
  resolver_lookup_addr_callback_fn lookup_addr;
  resolver_lookup_name_callback_fn lookup_name;
};

union resolver_result_data
{
  struct
  {
    char value[DNS_NAME_TEXT_CAPACITY];
    size_t length;
  } name;

  struct
  {
    struct io_addr *items;
    size_t count;
  } addresses;
};

struct resolver_completion
{
  enum resolver_completion_type type;
  void *callback_ctx;
  union resolver_callback callback;
  union resolver_result_data result;
};

struct resolver_socket
{
  int family;
  const char *description;
  struct io_socket *handle;
  uint64_t generation;
};

struct resolver_request
{
  list_node_t node;
  uint16_t transaction_id;
  uint16_t query_type;
  size_t nameserver_index;
  unsigned int round_index;
  uint64_t config_generation;
  enum resolver_nameserver_state nameserver_states[RESOLVER_CONFIG_NAMESERVER_CAPACITY];
  uintmax_t last_sent_at_ms;
  char query_name[DNS_NAME_TEXT_CAPACITY];
  size_t query_name_length;

  union resolver_callback callback;
  void *callback_ctx;
};

static struct resolver_socket resolver_sockets[] =
{
  { .family = AF_INET,  .description = "IPv4 UDP resolver socket" },
  { .family = AF_INET6, .description = "IPv6 UDP resolver socket" }
};

static struct resolver_config resolver_config;
static struct io_socket_context *resolver_socket_context;
static event_handle_t resolver_timeout_event;
static uint64_t resolver_config_generation;
static list_t request_list;
static struct resolver_request *requests_by_transaction_id[UINT16_MAX + 1U];

static void _resolver_read_reply(struct io_socket *, void *);

static const struct resolver_socket *
_resolver_socket_find_by_family(int family)
{
  for (size_t i = 0; i < IO_ARRAY_LENGTH(resolver_sockets); ++i)
    if (resolver_sockets[i].family == family)
      return &resolver_sockets[i];

  return NULL;
}

static bool
_resolver_socket_open(struct io_socket_context *socket_context, struct resolver_socket *socket)
{
  assert(socket);
  assert(socket->family == AF_INET || socket->family == AF_INET6);
  assert(socket->description);

  if (socket->handle)
    return true;

  struct io_socket *const handle =
    io_socket_create_udp(socket_context, socket->family, socket->description);
  if (handle == NULL)
    return false;

  if (io_socket_watch_read(handle, _resolver_read_reply, socket) == -1)
  {
    const int error = errno;

    io_socket_close(handle);
    errno = error;
    return false;
  }

  socket->handle = handle;
  return true;
}

static void
_resolver_socket_close(struct resolver_socket *socket)
{
  if (socket->handle == NULL)
    return;

  struct io_socket *const handle = socket->handle;
  socket->handle = NULL;
  ++socket->generation;
  io_socket_close(handle);
}

static bool
_resolver_socket_reconfigure(struct io_socket_context *socket_context, const struct resolver_config *config)
{
  assert(config);
  assert(config->nameserver_count > 0);
  assert(config->nameserver_count <= IO_ARRAY_LENGTH(config->nameservers));

  bool opened[IO_ARRAY_LENGTH(resolver_sockets)] = { false };

  for (size_t i = 0; i < IO_ARRAY_LENGTH(resolver_sockets); ++i)
  {
    struct resolver_socket *const socket = &resolver_sockets[i];
    if (!resolver_config_has_family(config, socket->family) || socket->handle)
      continue;

    if (!_resolver_socket_open(socket_context, socket))
    {
      for (size_t j = 0; j < IO_ARRAY_LENGTH(resolver_sockets); ++j)
      {
        if (opened[j])
          _resolver_socket_close(&resolver_sockets[j]);
      }

      return false;
    }

    opened[i] = true;
  }

  for (size_t i = 0; i < IO_ARRAY_LENGTH(resolver_sockets); ++i)
  {
    struct resolver_socket *const socket = &resolver_sockets[i];
    if (!resolver_config_has_family(config, socket->family))
      _resolver_socket_close(socket);
  }

  return true;
}

static bool
_resolver_send_packet(const unsigned char *packet, size_t packet_length, size_t nameserver_index)
{
  assert(packet);
  assert(packet_length > 0);
  assert(resolver_config.nameserver_count > 0);
  assert(resolver_config.nameserver_count <= IO_ARRAY_LENGTH(resolver_config.nameservers));
  assert(nameserver_index < resolver_config.nameserver_count);

  const struct io_addr *const nameserver = &resolver_config.nameservers[nameserver_index];
  const struct resolver_socket *const socket =
    _resolver_socket_find_by_family(address_get_family(nameserver));
  if (socket == NULL || socket->handle == NULL)
    return false;

  ssize_t bytes_sent;
  do
    bytes_sent = sendto(io_socket_fd(socket->handle), packet, packet_length, 0,
                        address_get_sockaddr(nameserver), address_get_sockaddr_length(nameserver));
  while (bytes_sent == -1 && errno == EINTR);

  return bytes_sent >= 0 && (size_t)bytes_sent == packet_length;
}

static bool
_resolver_nameserver_find_index_by_source(const struct resolver_socket *socket, const struct io_addr *source,
                                          size_t *nameserver_index)
{
  assert(socket);
  assert(source);
  assert(nameserver_index);
  assert(resolver_config.nameserver_count <= IO_ARRAY_LENGTH(resolver_config.nameservers));

  if (address_get_family(source) != socket->family)
    return false;

  for (size_t i = 0; i < resolver_config.nameserver_count; ++i)
  {
    if (!address_endpoint_equal(source, &resolver_config.nameservers[i]))
      continue;

    *nameserver_index = i;
    return true;
  }

  return false;
}

static struct resolver_request *
_resolver_request_create(void *callback_ctx)
{
  const size_t request_count = list_length(&request_list);
  assert(request_count <= RESOLVER_MAX_PENDING_REQUESTS);

  if (request_count == RESOLVER_MAX_PENDING_REQUESTS)
    return NULL;

  struct resolver_request *const request = io_calloc(sizeof(*request));
  request->callback_ctx = callback_ctx;
  return request;
}

static void
_resolver_request_publish(struct resolver_request *request)
{
  assert(request);
  assert(list_length(&request_list) < RESOLVER_MAX_PENDING_REQUESTS);
  assert(requests_by_transaction_id[request->transaction_id] == NULL);

  requests_by_transaction_id[request->transaction_id] = request;
  list_add(request, &request->node, &request_list);
}

static void
_resolver_request_destroy(struct resolver_request *request)
{
  assert(request);
  assert(list_length(&request_list) > 0);
  assert(requests_by_transaction_id[request->transaction_id] == request);

  requests_by_transaction_id[request->transaction_id] = NULL;
  list_remove(&request->node, &request_list);
  io_free(request);
}

static void
_resolver_request_finalize_failure(struct resolver_request *request, struct resolver_completion *completion)
{
  assert(request);
  assert(completion);

  completion->callback_ctx = request->callback_ctx;

  switch (request->query_type)
  {
    case DNS_TYPE_PTR:
      assert(request->callback.lookup_addr);
      completion->type = RESOLVER_COMPLETION_TYPE_NAME;
      completion->callback.lookup_addr = request->callback.lookup_addr;
      completion->result.name.value[0] = '\0';
      completion->result.name.length = 0;
      break;

    case DNS_TYPE_A:
    case DNS_TYPE_AAAA:
      assert(request->callback.lookup_name);
      completion->type = RESOLVER_COMPLETION_TYPE_ADDRESSES;
      completion->callback.lookup_name = request->callback.lookup_name;
      completion->result.addresses.items = NULL;
      completion->result.addresses.count = 0;
      break;

    default:
      assert(!"unsupported resolver query type");
  }

  _resolver_request_destroy(request);
}

static void
_resolver_request_finalize_name(struct resolver_request *request, struct resolver_completion *completion,
                                const char *name, size_t name_length)
{
  assert(request);
  assert(completion);
  assert(request->query_type == DNS_TYPE_PTR);
  assert(request->callback.lookup_addr);
  assert(name_length > 0);
  assert(name_length < sizeof(completion->result.name.value));
  assert(name[name_length] == '\0');

  completion->type = RESOLVER_COMPLETION_TYPE_NAME;
  completion->callback_ctx = request->callback_ctx;
  completion->callback.lookup_addr = request->callback.lookup_addr;
  memcpy(completion->result.name.value, name, name_length + 1);
  completion->result.name.length = name_length;

  _resolver_request_destroy(request);
}

static void
_resolver_request_finalize_addresses(struct resolver_request *request, struct resolver_completion *completion,
                                     struct io_addr *addresses, size_t address_count)
{
  assert(request);
  assert(completion);
  assert(request->query_type == DNS_TYPE_A || request->query_type == DNS_TYPE_AAAA);
  assert(request->callback.lookup_name);
  assert(addresses);
  assert(address_count > 0);

  completion->type = RESOLVER_COMPLETION_TYPE_ADDRESSES;
  completion->callback_ctx = request->callback_ctx;
  completion->callback.lookup_name = request->callback.lookup_name;
  completion->result.addresses.items = addresses;
  completion->result.addresses.count = address_count;

  _resolver_request_destroy(request);
}

static struct resolver_request *
_resolver_request_find_by_transaction_id(uint16_t transaction_id)
{
  return requests_by_transaction_id[transaction_id];
}

static bool
_resolver_transaction_id_generate(uint16_t *transaction_id)
{
  assert(transaction_id);

  const size_t request_count = list_length(&request_list);
  assert(request_count < RESOLVER_MAX_PENDING_REQUESTS);

  uint16_t first;
  if (io_random_bytes(&first, sizeof(first)) == -1)
    return false;

  for (size_t offset = 0; offset <= request_count; ++offset)
  {
    const uint16_t candidate = (uint16_t)(first + offset);
    if (_resolver_request_find_by_transaction_id(candidate))
      continue;

    *transaction_id = candidate;
    return true;
  }

  assert(!"resolver transaction ID registry is inconsistent");
  return false;
}

static uint16_t
_resolver_query_type_from_family(int family)
{
  switch (family)
  {
    case AF_INET:
      return DNS_TYPE_A;
    case AF_INET6:
      return DNS_TYPE_AAAA;
    default:
      assert(!"unsupported address family");
      return 0;
  }
}

static uintmax_t
_resolver_timeout_interval_ms(unsigned int round_index)
{
  assert(round_index < RESOLVER_MAX_ROUNDS);

  uintmax_t timeout_interval_ms = RESOLVER_INITIAL_TIMEOUT_MS;
  for (unsigned int i = 0; i < round_index; ++i)
    timeout_interval_ms *= 2;

  return timeout_interval_ms;
}

static bool
_resolver_request_submit(struct resolver_request *request,
                         size_t start_index, unsigned int round_index)
{
  assert(request);
  assert(request->query_type == DNS_TYPE_A ||
         request->query_type == DNS_TYPE_AAAA ||
         request->query_type == DNS_TYPE_PTR);
  assert(request->query_name_length < sizeof(request->query_name));
  assert(request->query_name[request->query_name_length] == '\0');
  assert(requests_by_transaction_id[request->transaction_id] == NULL ||
         requests_by_transaction_id[request->transaction_id] == request);
  assert(resolver_config.nameserver_count > 0);
  assert(resolver_config.nameserver_count <= IO_ARRAY_LENGTH(resolver_config.nameservers));
  assert(start_index < resolver_config.nameserver_count);
  assert(round_index < RESOLVER_MAX_ROUNDS);

  const struct dns_query query =
  {
    .name = request->query_name,
    .transaction_id = request->transaction_id,
    .type = request->query_type,
    .class = DNS_CLASS_IN,
    .recursion_desired = true
  };

  unsigned char packet[DNS_QUERY_WIRE_MAX_LENGTH];
  size_t packet_length;
  if (!dns_query_encode(&query, packet, sizeof(packet), &packet_length))
    return false;

  for (size_t i = start_index; i < resolver_config.nameserver_count; ++i)
  {
    if (request->nameserver_states[i] == RESOLVER_NAMESERVER_STATE_EXCLUDED ||
        !_resolver_send_packet(packet, packet_length, i))
      continue;

    request->nameserver_index = i;
    request->nameserver_states[i] = RESOLVER_NAMESERVER_STATE_QUERIED;
    request->round_index = round_index;
    request->config_generation = resolver_config_generation;
    request->last_sent_at_ms = io_time_get_monotonic_ms_total();
    return true;
  }

  return false;
}

static bool
_resolver_request_set_query_name(struct resolver_request *request, const char *name)
{
  assert(request);
  assert(name);

  request->query_name_length = strlcpy(request->query_name, name, sizeof(request->query_name));
  return request->query_name_length < sizeof(request->query_name);
}

static bool
_resolver_request_start(struct resolver_request *request)
{
  assert(request);
  assert(request->query_name_length < sizeof(request->query_name));
  assert(request->query_name[request->query_name_length] == '\0');

  if (!_resolver_transaction_id_generate(&request->transaction_id) ||
      !_resolver_request_submit(request, 0, 0))
  {
    io_free(request);
    return false;
  }

  _resolver_request_publish(request);
  return true;
}

static bool
_resolver_query_name(resolver_lookup_name_callback_fn callback, void *callback_ctx,
                     const char *name, uint16_t query_type)
{
  assert(callback);
  assert(name);
  assert(query_type == DNS_TYPE_A || query_type == DNS_TYPE_AAAA);

  struct resolver_request *const request = _resolver_request_create(callback_ctx);
  if (request == NULL)
    return false;

  request->query_type = query_type;
  request->callback.lookup_name = callback;

  if (!_resolver_request_set_query_name(request, name))
  {
    io_free(request);
    return false;
  }

  return _resolver_request_start(request);
}

static bool
_resolver_query_addr(resolver_lookup_addr_callback_fn callback, void *callback_ctx, const struct io_addr *addr)
{
  assert(callback);
  assert(addr);
  assert(address_is_ipv4(addr) || address_is_ipv6(addr));

  char reverse_name[ADDRESS_REVERSE_NAME_BUFSIZE];
  if (!address_to_reverse_name(addr, reverse_name, sizeof(reverse_name)))
    return false;

  struct resolver_request *const request = _resolver_request_create(callback_ctx);
  if (request == NULL)
    return false;

  request->query_type = DNS_TYPE_PTR;
  request->callback.lookup_addr = callback;

  if (!_resolver_request_set_query_name(request, reverse_name))
  {
    io_free(request);
    return false;
  }

  return _resolver_request_start(request);
}

static bool
_resolver_request_retry_current_round(struct resolver_request *request)
{
  assert(request);
  assert(request->config_generation == resolver_config_generation);
  assert(request->round_index < RESOLVER_MAX_ROUNDS);
  assert(request->nameserver_index < resolver_config.nameserver_count);
  assert(request->nameserver_states[request->nameserver_index] !=
         RESOLVER_NAMESERVER_STATE_UNQUERIED);

  if (request->nameserver_index + 1 >= resolver_config.nameserver_count)
    return false;

  return _resolver_request_submit(request, request->nameserver_index + 1, request->round_index);
}

static bool
_resolver_request_can_retry_next_round(const struct resolver_request *request)
{
  assert(request);
  assert(request->config_generation == resolver_config_generation);
  assert(request->round_index < RESOLVER_MAX_ROUNDS);
  assert(resolver_config.nameserver_count > 0);
  assert(resolver_config.nameserver_count <= IO_ARRAY_LENGTH(resolver_config.nameservers));

  if (request->round_index + 1 >= RESOLVER_MAX_ROUNDS)
    return false;

  for (size_t i = 0; i < resolver_config.nameserver_count; ++i)
    if (request->nameserver_states[i] != RESOLVER_NAMESERVER_STATE_EXCLUDED)
      return true;

  return false;
}

static bool
_resolver_request_retry_after_timeout(struct resolver_request *request)
{
  assert(request);
  assert(request->round_index < RESOLVER_MAX_ROUNDS);
  assert(request->query_name_length < sizeof(request->query_name));
  assert(request->query_name[request->query_name_length] == '\0');
  assert(resolver_config.nameserver_count > 0);
  assert(resolver_config.nameserver_count <= IO_ARRAY_LENGTH(resolver_config.nameservers));

  size_t next_nameserver_index;
  unsigned int round_index = request->round_index;

  if (request->config_generation != resolver_config_generation ||
      request->nameserver_index >= resolver_config.nameserver_count)
  {
    for (size_t i = 0; i < IO_ARRAY_LENGTH(request->nameserver_states); ++i)
      request->nameserver_states[i] = RESOLVER_NAMESERVER_STATE_UNQUERIED;

    next_nameserver_index = 0;
  }
  else if (request->nameserver_index + 1 < resolver_config.nameserver_count)
    next_nameserver_index = request->nameserver_index + 1;
  else if (++round_index < RESOLVER_MAX_ROUNDS)
    next_nameserver_index = 0;
  else
    return false;

  while (round_index < RESOLVER_MAX_ROUNDS)
  {
    if (_resolver_request_submit(request, next_nameserver_index, round_index))
      return true;

    if (++round_index >= RESOLVER_MAX_ROUNDS)
      break;

    next_nameserver_index = 0;
  }

  return false;
}

static void
_resolver_request_exclude_nameserver(struct resolver_request *request, size_t nameserver_index)
{
  assert(request);
  assert(request->config_generation == resolver_config_generation);
  assert(nameserver_index < resolver_config.nameserver_count);
  assert(request->nameserver_states[nameserver_index] != RESOLVER_NAMESERVER_STATE_UNQUERIED);

  request->nameserver_states[nameserver_index] = RESOLVER_NAMESERVER_STATE_EXCLUDED;
}

static enum resolver_response_disposition
_resolver_response_code_disposition(uint8_t response_code)
{
  switch (response_code)
  {
    case DNS_RESPONSE_CODE_NOERROR:
    case DNS_RESPONSE_CODE_NXDOMAIN:
      return RESOLVER_RESPONSE_DISPOSITION_PROCESS;

    case DNS_RESPONSE_CODE_SERVFAIL:
      return RESOLVER_RESPONSE_DISPOSITION_RETRY;

    case DNS_RESPONSE_CODE_FORMERR:
    case DNS_RESPONSE_CODE_NOTIMP:
    case DNS_RESPONSE_CODE_REFUSED:
    default:
      return RESOLVER_RESPONSE_DISPOSITION_EXCLUDE;
  }
}

static bool
_resolver_question_matches_request(const struct resolver_request *request,
                                   const struct dns_message_view *packet,
                                   const struct dns_question *question)
{
  assert(request);
  assert(packet);
  assert(question);
  assert(request->query_type == DNS_TYPE_A ||
         request->query_type == DNS_TYPE_AAAA ||
         request->query_type == DNS_TYPE_PTR);
  assert(request->query_name_length < sizeof(request->query_name));
  assert(request->query_name[request->query_name_length] == '\0');

  return question->type == request->query_type &&
         question->class == DNS_CLASS_IN &&
         dns_name_equal_text(packet, question->name, request->query_name);
}

static bool
_resolver_validate_response_records(const struct resolver_request *request,
                                    struct dns_reader *reader,
                                    const struct dns_header *header)
{
  assert(request);
  assert(reader);
  assert(header);

  for (uint16_t i = 0; i < header->answer_count; ++i)
  {
    struct dns_record record;
    if (!dns_reader_read_record(reader, &record))
      return false;

    if (record.class != DNS_CLASS_IN)
      continue;

    if (record.type == DNS_TYPE_CNAME)
    {
      char name[DNS_NAME_TEXT_CAPACITY];
      size_t name_length;

      if (!dns_name_decode(&reader->packet, record.rdata, name, sizeof(name), &name_length))
        return false;
      continue;
    }

    if (record.type != request->query_type)
      continue;

    switch (request->query_type)
    {
      case DNS_TYPE_A:
      case DNS_TYPE_AAAA:
      {
        const int family = request->query_type == DNS_TYPE_A ? AF_INET : AF_INET6;
        const unsigned char *const rdata = reader->packet.data + record.rdata.offset;
        struct io_addr addr;

        if (!address_from_bytes(&addr, family, rdata, record.rdata.length))
          return false;
        break;
      }

      case DNS_TYPE_PTR:
      {
        char name[DNS_NAME_TEXT_CAPACITY];
        size_t name_length;

        if (!dns_name_decode(&reader->packet, record.rdata, name, sizeof(name), &name_length))
          return false;
        break;
      }

      default:
        assert(!"unsupported resolver query type");
        return false;
    }
  }

  const size_t remaining_record_count =
    (size_t)header->authority_count + (size_t)header->additional_count;

  for (size_t i = 0; i < remaining_record_count; ++i)
  {
    struct dns_record record;
    if (!dns_reader_read_record(reader, &record))
      return false;
  }

  return reader->offset == reader->packet.length;
}

static bool
_resolver_follow_cname_chain(const struct resolver_request *request,
                             const struct dns_reader *answers,
                             const struct dns_header *header,
                             char *terminal_name, size_t terminal_name_capacity)
{
  assert(request);
  assert(answers);
  assert(header);
  assert(terminal_name);
  assert(terminal_name_capacity > 0);

  char current_name[DNS_NAME_TEXT_CAPACITY];
  memcpy(current_name, request->query_name, request->query_name_length + 1);

  for (size_t hop = 0; hop <= header->answer_count; ++hop)
  {
    struct dns_reader reader = *answers;
    char cname_target[DNS_NAME_TEXT_CAPACITY];
    size_t cname_target_length = 0;
    bool cname_found = false;
    bool terminal_record_found = false;

    for (uint16_t i = 0; i < header->answer_count; ++i)
    {
      struct dns_record record;
      if (!dns_reader_read_record(&reader, &record))
        return false;

      if (record.class != DNS_CLASS_IN ||
          !dns_name_equal_text(&reader.packet, record.name, current_name))
        continue;

      if (record.type == request->query_type)
        terminal_record_found = true;

      if (record.type != DNS_TYPE_CNAME)
        continue;

      char target[DNS_NAME_TEXT_CAPACITY];
      size_t target_length;
      if (!dns_name_decode(&reader.packet, record.rdata, target, sizeof(target), &target_length))
        return false;

      if (!cname_found)
      {
        memcpy(cname_target, target, target_length + 1);
        cname_target_length = target_length;
        cname_found = true;
      }
      else if (!dns_name_equal_text(&reader.packet, record.rdata, cname_target))
        return false;
    }

    if (!cname_found)
    {
      const size_t length = strlen(current_name);
      if (length >= terminal_name_capacity)
        return false;

      memcpy(terminal_name, current_name, length + 1);
      return true;
    }

    if (terminal_record_found || hop == header->answer_count)
      return false;

    memcpy(current_name, cname_target, cname_target_length + 1);
  }

  assert(!"unreachable CNAME-chain state");
  return false;
}

static enum resolver_response_result
_resolver_collect_addresses(const struct resolver_request *request,
                            const struct dns_reader *answers,
                            const struct dns_header *header,
                            const char *terminal_name,
                            struct io_addr **addresses_out, size_t *address_count_out)
{
  assert(request);
  assert(answers);
  assert(header);
  assert(terminal_name);
  assert(addresses_out);
  assert(address_count_out);
  assert(request->query_type == DNS_TYPE_A || request->query_type == DNS_TYPE_AAAA);

  size_t matching_record_count = 0;
  struct dns_reader reader = *answers;

  for (uint16_t i = 0; i < header->answer_count; ++i)
  {
    struct dns_record record;
    if (!dns_reader_read_record(&reader, &record))
      return RESOLVER_RESPONSE_RESULT_MALFORMED;

    if (record.class == DNS_CLASS_IN && record.type == request->query_type &&
        dns_name_equal_text(&reader.packet, record.name, terminal_name))
      ++matching_record_count;
  }

  if (matching_record_count == 0)
    return RESOLVER_RESPONSE_RESULT_NO_MATCH;

  struct io_addr *const addresses = io_calloc(matching_record_count * sizeof(*addresses));
  size_t address_count = 0;
  reader = *answers;

  for (uint16_t i = 0; i < header->answer_count; ++i)
  {
    struct dns_record record;
    if (!dns_reader_read_record(&reader, &record))
    {
      io_free(addresses);
      return RESOLVER_RESPONSE_RESULT_MALFORMED;
    }

    if (record.class != DNS_CLASS_IN || record.type != request->query_type ||
        !dns_name_equal_text(&reader.packet, record.name, terminal_name))
      continue;

    const int family = request->query_type == DNS_TYPE_A ? AF_INET : AF_INET6;
    const unsigned char *const rdata = reader.packet.data + record.rdata.offset;
    struct io_addr address;

    if (!address_from_bytes(&address, family, rdata, record.rdata.length))
    {
      io_free(addresses);
      return RESOLVER_RESPONSE_RESULT_MALFORMED;
    }

    bool duplicate = false;
    for (size_t j = 0; j < address_count; ++j)
    {
      if (address_equal(&addresses[j], &address))
      {
        duplicate = true;
        break;
      }
    }

    if (!duplicate)
      address_copy(&addresses[address_count++], &address);
  }

  assert(address_count > 0);
  *addresses_out = addresses;
  *address_count_out = address_count;
  return RESOLVER_RESPONSE_RESULT_MATCH;
}

static enum resolver_response_result
_resolver_find_ptr_name(const struct resolver_request *request,
                        const struct dns_reader *answers,
                        const struct dns_header *header,
                        const char *terminal_name,
                        char *name, size_t name_capacity, size_t *name_length)
{
  assert(request);
  assert(answers);
  assert(header);
  assert(terminal_name);
  assert(name);
  assert(name_capacity > 0);
  assert(name_length);
  assert(request->query_type == DNS_TYPE_PTR);

  struct dns_reader reader = *answers;

  for (uint16_t i = 0; i < header->answer_count; ++i)
  {
    struct dns_record record;
    if (!dns_reader_read_record(&reader, &record))
      return RESOLVER_RESPONSE_RESULT_MALFORMED;

    if (record.class != DNS_CLASS_IN || record.type != DNS_TYPE_PTR ||
        !dns_name_equal_text(&reader.packet, record.name, terminal_name))
      continue;

    size_t decoded_length;
    if (!dns_name_decode(&reader.packet, record.rdata, name, name_capacity, &decoded_length))
      return RESOLVER_RESPONSE_RESULT_MALFORMED;

    if (decoded_length == 0)
      continue;

    *name_length = decoded_length;
    return RESOLVER_RESPONSE_RESULT_MATCH;
  }

  return RESOLVER_RESPONSE_RESULT_NO_MATCH;
}

static enum resolver_response_result
_resolver_process_response(const struct resolver_request *request, struct dns_reader *reader,
                           const struct dns_header *header, union resolver_result_data *result_data)
{
  assert(request);
  assert(reader);
  assert(header);
  assert(result_data);
  assert(request->query_type == DNS_TYPE_A ||
         request->query_type == DNS_TYPE_AAAA ||
         request->query_type == DNS_TYPE_PTR);

  const uint8_t response_code = dns_header_get_response_code(header);
  assert(response_code == DNS_RESPONSE_CODE_NOERROR ||
         response_code == DNS_RESPONSE_CODE_NXDOMAIN);
  assert(header->question_count == 1);

  const struct dns_reader answers = *reader;
  if (!_resolver_validate_response_records(request, reader, header))
    return RESOLVER_RESPONSE_RESULT_MALFORMED;

  char terminal_name[DNS_NAME_TEXT_CAPACITY];
  if (!_resolver_follow_cname_chain(request, &answers, header, terminal_name, sizeof(terminal_name)))
    return RESOLVER_RESPONSE_RESULT_MALFORMED;

  if (response_code != DNS_RESPONSE_CODE_NOERROR)
    return RESOLVER_RESPONSE_RESULT_NO_MATCH;

  switch (request->query_type)
  {
    case DNS_TYPE_PTR:
    {
      char name[DNS_NAME_TEXT_CAPACITY];
      size_t name_length;
      const enum resolver_response_result result =
        _resolver_find_ptr_name(request, &answers, header, terminal_name, name, sizeof(name), &name_length);
      if (result != RESOLVER_RESPONSE_RESULT_MATCH)
        return result;

      result_data->name.length = name_length;
      memcpy(result_data->name.value, name, name_length + 1);
      return RESOLVER_RESPONSE_RESULT_MATCH;
    }

    case DNS_TYPE_A:
    case DNS_TYPE_AAAA:
      return _resolver_collect_addresses(request, &answers, header, terminal_name,
                                         &result_data->addresses.items,
                                         &result_data->addresses.count);

    default:
      assert(!"unsupported resolver query type");
      return RESOLVER_RESPONSE_RESULT_MALFORMED;
  }
}

static void
_resolver_completion_dispatch(const struct resolver_completion *completion)
{
  assert(completion);

  switch (completion->type)
  {
    case RESOLVER_COMPLETION_TYPE_NAME:
      assert(completion->callback.lookup_addr);
      assert(completion->result.name.length < sizeof(completion->result.name.value));
      assert(completion->result.name.value[completion->result.name.length] == '\0');

      if (completion->result.name.length == 0)
        completion->callback.lookup_addr(completion->callback_ctx, NULL, 0);
      else
        completion->callback.lookup_addr(completion->callback_ctx, completion->result.name.value,
                                         completion->result.name.length);
      return;

    case RESOLVER_COMPLETION_TYPE_ADDRESSES:
      assert(completion->callback.lookup_name);

      if (completion->result.addresses.count == 0)
      {
        assert(completion->result.addresses.items == NULL);
        completion->callback.lookup_name(completion->callback_ctx, NULL, 0);
        return;
      }

      assert(completion->result.addresses.items);
      completion->callback.lookup_name(completion->callback_ctx,
                                       completion->result.addresses.items,
                                       completion->result.addresses.count);
      io_free(completion->result.addresses.items);
      return;
  }

  assert(!"invalid resolver completion type");
}

static bool
_resolver_process_packet(const struct resolver_socket *socket,
                         const unsigned char *packet, size_t packet_length,
                         const struct io_addr *source,
                         struct resolver_completion *completion)
{
  assert(socket);
  assert(packet);
  assert(source);
  assert(completion);

  if (packet_length < DNS_HEADER_WIRE_SIZE)
    return false;

  size_t source_nameserver_index;
  if (!_resolver_nameserver_find_index_by_source(socket, source, &source_nameserver_index))
    return false;

  struct dns_reader reader;
  dns_reader_init(&reader, packet, packet_length);

  struct dns_header header;
  if (!dns_reader_read_header(&reader, &header) ||
      !dns_header_is_response(&header) || dns_header_get_opcode(&header) != DNS_OPCODE_QUERY)
    return false;

  struct resolver_request *const request =
    _resolver_request_find_by_transaction_id(header.transaction_id);
  if (request == NULL)
    return false;

  if (request->config_generation != resolver_config_generation ||
      request->nameserver_states[source_nameserver_index] == RESOLVER_NAMESERVER_STATE_UNQUERIED)
    return false;

  if (header.question_count != 1)
    return false;

  struct dns_question question;
  if (!dns_reader_read_question(&reader, &question) ||
      !_resolver_question_matches_request(request, &reader.packet, &question))
    return false;

  const bool source_nameserver_is_current = source_nameserver_index == request->nameserver_index;

  const uint8_t response_code = dns_header_get_response_code(&header);
  const enum resolver_response_disposition response_disposition =
    dns_header_is_truncated(&header) ?
      RESOLVER_RESPONSE_DISPOSITION_EXCLUDE :
      _resolver_response_code_disposition(response_code);

  if (response_disposition != RESOLVER_RESPONSE_DISPOSITION_PROCESS)
  {
    if (response_disposition == RESOLVER_RESPONSE_DISPOSITION_EXCLUDE)
      _resolver_request_exclude_nameserver(request, source_nameserver_index);

    if (!source_nameserver_is_current ||
        _resolver_request_retry_current_round(request) ||
        _resolver_request_can_retry_next_round(request))
      return false;

    _resolver_request_finalize_failure(request, completion);
    return true;
  }

  union resolver_result_data result_data = { 0 };
  switch (_resolver_process_response(request, &reader, &header, &result_data))
  {
    case RESOLVER_RESPONSE_RESULT_MATCH:
      break;

    case RESOLVER_RESPONSE_RESULT_NO_MATCH:
      _resolver_request_finalize_failure(request, completion);
      return true;

    case RESOLVER_RESPONSE_RESULT_MALFORMED:
      _resolver_request_exclude_nameserver(request, source_nameserver_index);

      if (!source_nameserver_is_current ||
          _resolver_request_retry_current_round(request) ||
          _resolver_request_can_retry_next_round(request))
        return false;

      _resolver_request_finalize_failure(request, completion);
      return true;
  }

  switch (request->query_type)
  {
    case DNS_TYPE_PTR:
      _resolver_request_finalize_name(request, completion,
                                      result_data.name.value,
                                      result_data.name.length);
      return true;

    case DNS_TYPE_A:
    case DNS_TYPE_AAAA:
      _resolver_request_finalize_addresses(request, completion,
                                           result_data.addresses.items,
                                           result_data.addresses.count);
      return true;

    default:
      assert(!"unsupported resolver query type");
      return false;
  }
}

static void
_resolver_read_reply(struct io_socket *handle, void *context)
{
  struct resolver_socket *const socket = context;
  assert(socket);
  assert(socket->handle == handle);

  const uint64_t generation = socket->generation;
  unsigned char packet[RESOLVER_UDP_MESSAGE_CAPACITY];
  struct iovec buffer =
  {
    .iov_base = packet,
    .iov_len = sizeof(packet)
  };

  /* Keep reception armed before callbacks can reconfigure the resolver. */
  if (io_socket_watch_read(handle, _resolver_read_reply, socket) == -1)
  {
    _resolver_socket_close(socket);
    return;
  }

  const int fd = io_socket_fd(handle);
  for (size_t packets_read = 0; packets_read < RESOLVER_READ_PACKET_BUDGET; ++packets_read)
  {
    struct io_addr source = { 0 };
    struct msghdr message;
    ssize_t bytes_received;

    do
    {
      message = (struct msghdr)
      {
        .msg_name = &source.ss,
        .msg_namelen = sizeof(source.ss),
        .msg_iov = &buffer,
        .msg_iovlen = 1
      };

      bytes_received = recvmsg(fd, &message, 0);
    } while (bytes_received == -1 && errno == EINTR);

    if (bytes_received == -1)
      return;

    if (message.msg_flags & MSG_TRUNC)
      continue;

    const size_t source_length = (size_t)message.msg_namelen;
    const size_t family_end = offsetof(struct sockaddr_storage, ss_family) + sizeof(source.ss.ss_family);
    if (source_length < family_end || source_length > sizeof(source.ss))
      continue;

    const socklen_t expected_length = address_get_sockaddr_length(&source);
    if (expected_length == 0 || source_length < (size_t)expected_length)
      continue;

    struct resolver_completion completion;
    if (!_resolver_process_packet(socket, packet, (size_t)bytes_received, &source, &completion))
      continue;

    _resolver_completion_dispatch(&completion);

    /* A callback may close and reopen the socket, reusing the same descriptor. */
    if (socket->generation != generation)
      return;
  }
}

static void
_resolver_process_timeouts(void *unused)
{
  (void)unused;

  if (list_is_empty(&request_list))
    return;

  const event_handle_t timeout_event = resolver_timeout_event;
  const uintmax_t now_ms = io_time_get_monotonic_ms_total();

  for (size_t i = 0; i < IO_ARRAY_LENGTH(requests_by_transaction_id); ++i)
  {
    struct resolver_request *const request = requests_by_transaction_id[i];
    if (request == NULL)
      continue;

    assert(request->transaction_id == (uint16_t)i);
    assert(request->round_index < RESOLVER_MAX_ROUNDS);

    const uintmax_t timeout_interval_ms = _resolver_timeout_interval_ms(request->round_index);
    if (now_ms < request->last_sent_at_ms ||
        now_ms - request->last_sent_at_ms < timeout_interval_ms)
      continue;

    if (_resolver_request_retry_after_timeout(request))
      continue;

    struct resolver_completion completion;
    _resolver_request_finalize_failure(request, &completion);
    _resolver_completion_dispatch(&completion);
    if (resolver_timeout_event != timeout_event)
      return;
  }
}

static bool
_resolver_config_update(struct io_socket_context *socket_context)
{
  struct resolver_config candidate;

  if (!resolver_config_load(&candidate))
    return false;

  if (!_resolver_socket_reconfigure(socket_context, &candidate))
    return false;

  if (resolver_config_equal(&resolver_config, &candidate))
    return true;

  resolver_config = candidate;
  ++resolver_config_generation;
  return true;
}

bool
resolver_init(struct io_socket_context *socket_context, event_manager_t manager)
{
  assert(socket_context && resolver_socket_context == NULL);

  const event_handle_t timeout_event =
    event_create(manager, "_resolver_process_timeouts", _resolver_process_timeouts,
                 RESOLVER_TIMEOUT_SCAN_INTERVAL_MS, false, NULL);
  if (timeout_event == NULL)
    return false;

  if (event_set_priority(timeout_event, 1) != EVENT_SUCCESS ||
      event_schedule(timeout_event) != EVENT_SUCCESS ||
      !_resolver_config_update(socket_context))
  {
    const event_status_t status = event_destroy(timeout_event);
    assert(status == EVENT_SUCCESS);
    (void)status;
    return false;
  }

  resolver_timeout_event = timeout_event;
  resolver_socket_context = socket_context;
  return true;
}

void
resolver_shutdown(void)
{
  if (resolver_socket_context == NULL)
    return;

  resolver_socket_context = NULL;
  const event_handle_t timeout_event = resolver_timeout_event;
  resolver_timeout_event = NULL;
  const event_status_t status = event_destroy(timeout_event);
  assert(status == EVENT_SUCCESS);
  (void)status;

  struct resolver_request *request;
  while ((request = list_peek_head(&request_list)))
    _resolver_request_destroy(request);

  for (size_t i = 0; i < IO_ARRAY_LENGTH(resolver_sockets); ++i)
    _resolver_socket_close(&resolver_sockets[i]);

  resolver_config = (struct resolver_config){ 0 };
}

bool
resolver_reload(void)
{
  return resolver_socket_context && _resolver_config_update(resolver_socket_context);
}

size_t
resolver_nameserver_count(void)
{
  assert(resolver_config.nameserver_count <= IO_ARRAY_LENGTH(resolver_config.nameservers));
  return resolver_config.nameserver_count;
}

bool
resolver_nameserver_get(size_t index, struct io_addr *nameserver)
{
  assert(nameserver);
  assert(resolver_config.nameserver_count <= IO_ARRAY_LENGTH(resolver_config.nameservers));

  if (index >= resolver_config.nameserver_count)
    return false;

  address_copy(nameserver, &resolver_config.nameservers[index]);
  return true;
}

bool
resolver_lookup_name(resolver_lookup_name_callback_fn callback, void *callback_ctx, const char *name, int family)
{
  assert(callback);
  assert(name);
  assert(family == AF_INET || family == AF_INET6);

  if (resolver_socket_context == NULL)
    return false;

  const uint16_t query_type = _resolver_query_type_from_family(family);
  return _resolver_query_name(callback, callback_ctx, name, query_type);
}

bool
resolver_lookup_addr(resolver_lookup_addr_callback_fn callback, void *callback_ctx, const struct io_addr *addr)
{
  assert(callback);
  assert(addr);
  assert(address_is_ipv4(addr) || address_is_ipv6(addr));

  return resolver_socket_context && _resolver_query_addr(callback, callback_ctx, addr);
}

void
resolver_cancel_by_context(const void *callback_ctx)
{
  list_node_t *node, *node_next;

  LIST_FOREACH_SAFE(node, node_next, request_list.head)
  {
    struct resolver_request *const request = node->data;
    if (request->callback_ctx == callback_ctx)
      _resolver_request_destroy(request);
  }
}
