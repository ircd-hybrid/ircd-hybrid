/* A Bison parser, made by GNU Bison 3.8.2.  */

/* Bison implementation for Yacc-like parsers in C

   Copyright (C) 1984, 1989-1990, 2000-2015, 2018-2021 Free Software Foundation,
   Inc.

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <https://www.gnu.org/licenses/>.  */

/* As a special exception, you may create a larger work that contains
   part or all of the Bison parser skeleton and distribute that work
   under terms of your choice, so long as that work isn't itself a
   parser generator using the skeleton or a modified version thereof
   as a parser skeleton.  Alternatively, if you modify or redistribute
   the parser skeleton itself, you may (at your option) remove this
   special exception, which will cause the skeleton and the resulting
   Bison output files to be licensed under the GNU General Public
   License without this special exception.

   This special exception was added by the Free Software Foundation in
   version 2.2 of Bison.  */

/* C LALR(1) parser skeleton written by Richard Stallman, by
   simplifying the original so-called "semantic" parser.  */

/* DO NOT RELY ON FEATURES THAT ARE NOT DOCUMENTED in the manual,
   especially those whose name start with YY_ or yy_.  They are
   private implementation details that can be changed or removed.  */

/* All symbols defined below should begin with yy or YY, to avoid
   infringing on user name space.  This should be done even for local
   variables, as they might otherwise be expanded by user macros.
   There are some unavoidable exceptions within include files to
   define necessary library symbols; they are noted "INFRINGES ON
   USER NAME SPACE" below.  */

/* Identify Bison output, and Bison version.  */
#define YYBISON 30802

/* Bison version string.  */
#define YYBISON_VERSION "3.8.2"

/* Skeleton name.  */
#define YYSKELETON_NAME "yacc.c"

/* Pure parsers.  */
#define YYPURE 0

/* Push parsers.  */
#define YYPUSH 0

/* Pull parsers.  */
#define YYPULL 1




/* First part of user prologue.  */
#line 18 "conf_parser.y"

#include <assert.h>
#include <inttypes.h>
#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "address.h"
#include "io_string.h"
#include "list.h"
#include "log.h"
#include "memory.h"
#include "module.h"

#include "client.h"
#include "client_id.h"
#include "cloak.h"
#include "command.h"
#include "conf.h"
#include "conf_auth.h"
#include "conf_class.h"
#include "conf_cluster.h"
#include "conf_connect.h"
#include "conf_deny.h"
#include "conf_exempt.h"
#include "conf_gecos.h"
#include "conf_kill.h"
#include "conf_oper.h"
#include "conf_pseudo.h"
#include "conf_resv.h"
#include "conf_service.h"
#include "conf_shared.h"
#include "defaults.h"
#include "ircd.h"
#include "ircd_module.h"
#include "ircd_defs.h"
#include "listener.h"
#include "motd.h"
#include "nuh.h"
#include "server.h"
#include "user.h"

int yylex(void);

static struct
{
  struct
  {
    list_t list;
  } mask,
    leaf,
    hub;

  struct
  {
    char buf[IRCD_BUFSIZE];
  } name,
    target,
    user,
    host,
    addr,
    bind,
    file,
    cert,
    rpass,
    whois,
    modes,
    klass,
    prepend,
    command;

  struct
  {
    unsigned int value;
  } flags,
    size,
    type;

  char *connect_accept_password;
  char *connect_send_password;

  struct class_spec class_spec;
  struct connect_spec connect_spec;
  struct oper_spec oper_spec;
  struct shared_spec shared_spec;
  struct cluster_spec cluster_spec;
} block_state;

static void
_conf_parser_clear_password(char **password)
{
  if (*password)
  {
    io_memzero(*password, strlen(*password));
    io_free(*password);
    *password = NULL;
  }
}

static void
_conf_parser_set_connect_password(char **password, const char *value)
{
  const connect_config_result_t result = connect_password_validate(value);
  if (result != CONNECT_CONFIG_SUCCESS && result != CONNECT_CONFIG_INCOMPLETE)
  {
    conf_report_error(connect_config_result_to_string(result));
    return;
  }

  _conf_parser_clear_password(password);
  *password = io_strdup(value);
}

void
conf_parser_reset(void)
{
  list_t *const lists[] = { &block_state.mask.list, &block_state.leaf.list,
                           &block_state.hub.list, NULL };

  for (list_t *const *list = lists; *list; ++list)
  {
    list_node_t *node;

    while ((node = list_pop_head(*list)))
    {
      io_free(node->data);
      list_free_node(node);
    }
  }

  _conf_parser_clear_password(&block_state.connect_accept_password);
  _conf_parser_clear_password(&block_state.connect_send_password);
  io_memzero(block_state.rpass.buf, sizeof(block_state.rpass.buf));
  memset(&block_state, 0, sizeof(block_state));
}

static void
_conf_parser_add_listeners(uint16_t first_port, uint16_t last_port, const char *address, listener_flag_t flags)
{
  if (first_port > last_port)
  {
    conf_report_error("Invalid listener port range");
    return;
  }

  for (unsigned int port = first_port; port <= last_port; ++port)
  {
    const listener_result_t result = listener_add((uint16_t)port, address, flags);
    if (result == LISTENER_SUCCESS)
      continue;

    char message[IRCD_BUFSIZE];
    snprintf(message, sizeof(message), "Listener on port %u: %s (address: %s)", port,
             listener_result_to_string(result), string_is_empty(address) ? "all addresses" : address);

    if (result == LISTENER_PARTIAL_SUCCESS)
      conf_report_warning(message);
    else
      conf_report_error(message);

    if (result == LISTENER_INVALID_ADDRESS || result == LISTENER_TLS_UNAVAILABLE)
      break;
  }
}

static bool
_conf_parser_quantity_add(uintmax_t total, uintmax_t amount, uintmax_t unit, uintmax_t *result)
{
  assert(unit > 0);

  if (amount > (UINTMAX_MAX - total) / unit)
    return false;

  *result = total + amount * unit;
  return true;
}

enum conf_quantity_status
{
  CONF_QUANTITY_OK,
  CONF_QUANTITY_OUT_OF_RANGE,
  CONF_QUANTITY_INEXACT,
};

static enum conf_quantity_status
_conf_parser_quantity_from_decimal(const char *text, uintmax_t unit, uintmax_t *result)
{
  uintmax_t whole = 0;

  const char *fraction = text;
  while (*fraction != '.')
  {
    const unsigned int digit = (unsigned int)(*fraction++ - '0');
    if (whole > (UINTMAX_MAX - digit) / 10U)
      return CONF_QUANTITY_OUT_OF_RANGE;

    whole = whole * 10U + digit;
  }

  ++fraction;

  uintmax_t scaled_fraction = 0;

  for (const char *cursor = fraction + strlen(fraction); cursor != fraction;)
  {
    const unsigned int digit = (unsigned int)(*--cursor - '0');
    const uintmax_t decimal_tail = digit * (unit % 10U) + scaled_fraction % 10U;
    if (decimal_tail % 10U != 0)
      return CONF_QUANTITY_INEXACT;

    scaled_fraction = digit * (unit / 10U) + scaled_fraction / 10U + decimal_tail / 10U;
  }

  if (!_conf_parser_quantity_add(scaled_fraction, whole, unit, result))
    return CONF_QUANTITY_OUT_OF_RANGE;

  return CONF_QUANTITY_OK;
}


#line 295 "conf_parser.c"

# ifndef YY_CAST
#  ifdef __cplusplus
#   define YY_CAST(Type, Val) static_cast<Type> (Val)
#   define YY_REINTERPRET_CAST(Type, Val) reinterpret_cast<Type> (Val)
#  else
#   define YY_CAST(Type, Val) ((Type) (Val))
#   define YY_REINTERPRET_CAST(Type, Val) ((Type) (Val))
#  endif
# endif
# ifndef YY_NULLPTR
#  if defined __cplusplus
#   if 201103L <= __cplusplus
#    define YY_NULLPTR nullptr
#   else
#    define YY_NULLPTR 0
#   endif
#  else
#   define YY_NULLPTR ((void*)0)
#  endif
# endif

#include "conf_parser.h"
/* Symbol kind.  */
enum yysymbol_kind_t
{
  YYSYMBOL_YYEMPTY = -2,
  YYSYMBOL_YYEOF = 0,                      /* "end of file"  */
  YYSYMBOL_YYerror = 1,                    /* error  */
  YYSYMBOL_YYUNDEF = 2,                    /* "invalid token"  */
  YYSYMBOL_ACCEPT_PASSWORD = 3,            /* ACCEPT_PASSWORD  */
  YYSYMBOL_ADMIN = 4,                      /* ADMIN  */
  YYSYMBOL_AFTYPE = 5,                     /* AFTYPE  */
  YYSYMBOL_ANTI_SPAM_EXIT_MESSAGE_TIME = 6, /* ANTI_SPAM_EXIT_MESSAGE_TIME  */
  YYSYMBOL_AUTOCONN = 7,                   /* AUTOCONN  */
  YYSYMBOL_AUTOCONNECT = 8,                /* AUTOCONNECT  */
  YYSYMBOL_AWAY_COUNT = 9,                 /* AWAY_COUNT  */
  YYSYMBOL_AWAY_TIME = 10,                 /* AWAY_TIME  */
  YYSYMBOL_BYPASS = 11,                    /* BYPASS  */
  YYSYMBOL_BYTES = 12,                     /* BYTES  */
  YYSYMBOL_KBYTES = 13,                    /* KBYTES  */
  YYSYMBOL_KIBYTES = 14,                   /* KIBYTES  */
  YYSYMBOL_MBYTES = 15,                    /* MBYTES  */
  YYSYMBOL_MIBYTES = 16,                   /* MIBYTES  */
  YYSYMBOL_GBYTES = 17,                    /* GBYTES  */
  YYSYMBOL_GIBYTES = 18,                   /* GIBYTES  */
  YYSYMBOL_CALLER_ID_WAIT = 19,            /* CALLER_ID_WAIT  */
  YYSYMBOL_CAN_FLOOD = 20,                 /* CAN_FLOOD  */
  YYSYMBOL_CHANNEL = 21,                   /* CHANNEL  */
  YYSYMBOL_CIDR_BITLEN_IPV4 = 22,          /* CIDR_BITLEN_IPV4  */
  YYSYMBOL_CIDR_BITLEN_IPV6 = 23,          /* CIDR_BITLEN_IPV6  */
  YYSYMBOL_CIDR_LEN_IPV4 = 24,             /* CIDR_LEN_IPV4  */
  YYSYMBOL_CIDR_LEN_IPV6 = 25,             /* CIDR_LEN_IPV6  */
  YYSYMBOL_CLASS = 26,                     /* CLASS  */
  YYSYMBOL_CLIENT = 27,                    /* CLIENT  */
  YYSYMBOL_CLOAK = 28,                     /* CLOAK  */
  YYSYMBOL_CLOSE = 29,                     /* CLOSE  */
  YYSYMBOL_CONNECT = 30,                   /* CONNECT  */
  YYSYMBOL_DEFER = 31,                     /* DEFER  */
  YYSYMBOL_DENY = 32,                      /* DENY  */
  YYSYMBOL_DESCRIPTION = 33,               /* DESCRIPTION  */
  YYSYMBOL_DIE = 34,                       /* DIE  */
  YYSYMBOL_DISABLE_DNS = 35,               /* DISABLE_DNS  */
  YYSYMBOL_DISABLE_IDENT = 36,             /* DISABLE_IDENT  */
  YYSYMBOL_DISABLE_FAKE_CHANNELS = 37,     /* DISABLE_FAKE_CHANNELS  */
  YYSYMBOL_DISABLE_REMOTE_COMMANDS = 38,   /* DISABLE_REMOTE_COMMANDS  */
  YYSYMBOL_DLINE_MIN_CIDR = 39,            /* DLINE_MIN_CIDR  */
  YYSYMBOL_DLINE_MIN_CIDR6 = 40,           /* DLINE_MIN_CIDR6  */
  YYSYMBOL_EMAIL = 41,                     /* EMAIL  */
  YYSYMBOL_ENABLED = 42,                   /* ENABLED  */
  YYSYMBOL_ENCRYPTED = 43,                 /* ENCRYPTED  */
  YYSYMBOL_EXCEED_LIMIT = 44,              /* EXCEED_LIMIT  */
  YYSYMBOL_EXEMPT = 45,                    /* EXEMPT  */
  YYSYMBOL_FLATTEN_LINKS = 46,             /* FLATTEN_LINKS  */
  YYSYMBOL_FLATTEN_LINKS_DELAY = 47,       /* FLATTEN_LINKS_DELAY  */
  YYSYMBOL_FLATTEN_LINKS_FILE = 48,        /* FLATTEN_LINKS_FILE  */
  YYSYMBOL_GECOS = 49,                     /* GECOS  */
  YYSYMBOL_GENERAL = 50,                   /* GENERAL  */
  YYSYMBOL_HIDDEN = 51,                    /* HIDDEN  */
  YYSYMBOL_HIDDEN_NAME = 52,               /* HIDDEN_NAME  */
  YYSYMBOL_HIDE_SERVERS = 53,              /* HIDE_SERVERS  */
  YYSYMBOL_HIDE_SERVICES = 54,             /* HIDE_SERVICES  */
  YYSYMBOL_HOST = 55,                      /* HOST  */
  YYSYMBOL_HUB = 56,                       /* HUB  */
  YYSYMBOL_HUB_MASK = 57,                  /* HUB_MASK  */
  YYSYMBOL_INPUT_FLOOD = 58,               /* INPUT_FLOOD  */
  YYSYMBOL_INVISIBLE_ON_CONNECT = 59,      /* INVISIBLE_ON_CONNECT  */
  YYSYMBOL_INVITE_CLIENT_COUNT = 60,       /* INVITE_CLIENT_COUNT  */
  YYSYMBOL_INVITE_CLIENT_TIME = 61,        /* INVITE_CLIENT_TIME  */
  YYSYMBOL_INVITE_DELAY_CHANNEL = 62,      /* INVITE_DELAY_CHANNEL  */
  YYSYMBOL_INVITE_EXPIRE_TIME = 63,        /* INVITE_EXPIRE_TIME  */
  YYSYMBOL_IP = 64,                        /* IP  */
  YYSYMBOL_IRCD_AUTH = 65,                 /* IRCD_AUTH  */
  YYSYMBOL_IRCD_FLAGS = 66,                /* IRCD_FLAGS  */
  YYSYMBOL_IRCD_SID = 67,                  /* IRCD_SID  */
  YYSYMBOL_JOIN = 68,                      /* JOIN  */
  YYSYMBOL_JOIN_FLOOD_COUNT = 69,          /* JOIN_FLOOD_COUNT  */
  YYSYMBOL_JOIN_FLOOD_TIME = 70,           /* JOIN_FLOOD_TIME  */
  YYSYMBOL_JOIN_PART_SPAM_COUNT = 71,      /* JOIN_PART_SPAM_COUNT  */
  YYSYMBOL_JOIN_PART_SPAM_TIME = 72,       /* JOIN_PART_SPAM_TIME  */
  YYSYMBOL_KILL = 73,                      /* KILL  */
  YYSYMBOL_KILL_CHASE_TIME_LIMIT = 74,     /* KILL_CHASE_TIME_LIMIT  */
  YYSYMBOL_KLINE = 75,                     /* KLINE  */
  YYSYMBOL_KLINE_EXEMPT = 76,              /* KLINE_EXEMPT  */
  YYSYMBOL_KLINE_MIN_CIDR = 77,            /* KLINE_MIN_CIDR  */
  YYSYMBOL_KLINE_MIN_CIDR6 = 78,           /* KLINE_MIN_CIDR6  */
  YYSYMBOL_KNOCK_CLIENT_COUNT = 79,        /* KNOCK_CLIENT_COUNT  */
  YYSYMBOL_KNOCK_CLIENT_TIME = 80,         /* KNOCK_CLIENT_TIME  */
  YYSYMBOL_KNOCK_DELAY_CHANNEL = 81,       /* KNOCK_DELAY_CHANNEL  */
  YYSYMBOL_LEAF_MASK = 82,                 /* LEAF_MASK  */
  YYSYMBOL_LISTEN = 83,                    /* LISTEN  */
  YYSYMBOL_LOADMODULE = 84,                /* LOADMODULE  */
  YYSYMBOL_MASK = 85,                      /* MASK  */
  YYSYMBOL_MASS = 86,                      /* MASS  */
  YYSYMBOL_MAX_ACCEPT = 87,                /* MAX_ACCEPT  */
  YYSYMBOL_MAX_AWAY_LENGTH = 88,           /* MAX_AWAY_LENGTH  */
  YYSYMBOL_MAX_BANS = 89,                  /* MAX_BANS  */
  YYSYMBOL_MAX_BANS_LARGE = 90,            /* MAX_BANS_LARGE  */
  YYSYMBOL_MAX_CHANNELS = 91,              /* MAX_CHANNELS  */
  YYSYMBOL_MAX_CLIENTS = 92,               /* MAX_CLIENTS  */
  YYSYMBOL_MAX_INVITES = 93,               /* MAX_INVITES  */
  YYSYMBOL_MAX_KICK_LENGTH = 94,           /* MAX_KICK_LENGTH  */
  YYSYMBOL_MAX_MONITOR = 95,               /* MAX_MONITOR  */
  YYSYMBOL_MAX_NICK_CHANGES = 96,          /* MAX_NICK_CHANGES  */
  YYSYMBOL_MAX_NICK_LENGTH = 97,           /* MAX_NICK_LENGTH  */
  YYSYMBOL_MAX_NICK_TIME = 98,             /* MAX_NICK_TIME  */
  YYSYMBOL_MAX_NUMBER = 99,                /* MAX_NUMBER  */
  YYSYMBOL_MAX_TARGETS = 100,              /* MAX_TARGETS  */
  YYSYMBOL_MAX_TOPIC_LENGTH = 101,         /* MAX_TOPIC_LENGTH  */
  YYSYMBOL_MESSAGE = 102,                  /* MESSAGE  */
  YYSYMBOL_MESSAGE_FLOOD_COUNT = 103,      /* MESSAGE_FLOOD_COUNT  */
  YYSYMBOL_MESSAGE_FLOOD_TIME = 104,       /* MESSAGE_FLOOD_TIME  */
  YYSYMBOL_MIN_NONWILDCARD = 105,          /* MIN_NONWILDCARD  */
  YYSYMBOL_MIN_NONWILDCARD_SIMPLE = 106,   /* MIN_NONWILDCARD_SIMPLE  */
  YYSYMBOL_MODULE = 107,                   /* MODULE  */
  YYSYMBOL_MODULE_BASE_PATH = 108,         /* MODULE_BASE_PATH  */
  YYSYMBOL_MOTD = 109,                     /* MOTD  */
  YYSYMBOL_MOTD_FILE = 110,                /* MOTD_FILE  */
  YYSYMBOL_NAME = 111,                     /* NAME  */
  YYSYMBOL_NEED_IDENT = 112,               /* NEED_IDENT  */
  YYSYMBOL_NEED_PASSWORD = 113,            /* NEED_PASSWORD  */
  YYSYMBOL_NETWORK_DESCRIPTION = 114,      /* NETWORK_DESCRIPTION  */
  YYSYMBOL_NETWORK_NAME = 115,             /* NETWORK_NAME  */
  YYSYMBOL_NICK = 116,                     /* NICK  */
  YYSYMBOL_NO_TILDE = 117,                 /* NO_TILDE  */
  YYSYMBOL_NUM_BITS = 118,                 /* NUM_BITS  */
  YYSYMBOL_NUMBER_PER_CIDR = 119,          /* NUMBER_PER_CIDR  */
  YYSYMBOL_NUMBER_PER_IP_GLOBAL = 120,     /* NUMBER_PER_IP_GLOBAL  */
  YYSYMBOL_NUMBER_PER_IP_LOCAL = 121,      /* NUMBER_PER_IP_LOCAL  */
  YYSYMBOL_OPER_UMODES = 122,              /* OPER_UMODES  */
  YYSYMBOL_OPERATOR = 123,                 /* OPERATOR  */
  YYSYMBOL_OPERS_BYPASS_CALLERID = 124,    /* OPERS_BYPASS_CALLERID  */
  YYSYMBOL_PACE_WAIT = 125,                /* PACE_WAIT  */
  YYSYMBOL_PACE_WAIT_SIMPLE = 126,         /* PACE_WAIT_SIMPLE  */
  YYSYMBOL_PASSWORD = 127,                 /* PASSWORD  */
  YYSYMBOL_PING_COOKIE = 128,              /* PING_COOKIE  */
  YYSYMBOL_PING_TIME = 129,                /* PING_TIME  */
  YYSYMBOL_PORT = 130,                     /* PORT  */
  YYSYMBOL_REASON = 131,                   /* REASON  */
  YYSYMBOL_REGISTRATION_TIMEOUT = 132,     /* REGISTRATION_TIMEOUT  */
  YYSYMBOL_REHASH = 133,                   /* REHASH  */
  YYSYMBOL_REMOTE = 134,                   /* REMOTE  */
  YYSYMBOL_REMOTEBAN = 135,                /* REMOTEBAN  */
  YYSYMBOL_REQUIRED = 136,                 /* REQUIRED  */
  YYSYMBOL_RESIDENT = 137,                 /* RESIDENT  */
  YYSYMBOL_RESV = 138,                     /* RESV  */
  YYSYMBOL_RESV_EXEMPT = 139,              /* RESV_EXEMPT  */
  YYSYMBOL_RETRY_DELAY = 140,              /* RETRY_DELAY  */
  YYSYMBOL_SASL_SERVICE = 141,             /* SASL_SERVICE  */
  YYSYMBOL_SECRET = 142,                   /* SECRET  */
  YYSYMBOL_SECONDS = 143,                  /* SECONDS  */
  YYSYMBOL_MINUTES = 144,                  /* MINUTES  */
  YYSYMBOL_HOURS = 145,                    /* HOURS  */
  YYSYMBOL_DAYS = 146,                     /* DAYS  */
  YYSYMBOL_WEEKS = 147,                    /* WEEKS  */
  YYSYMBOL_SEND_PASSWORD = 148,            /* SEND_PASSWORD  */
  YYSYMBOL_SENDQ = 149,                    /* SENDQ  */
  YYSYMBOL_SERVERHIDE = 150,               /* SERVERHIDE  */
  YYSYMBOL_SERVERINFO = 151,               /* SERVERINFO  */
  YYSYMBOL_SHORT_MOTD = 152,               /* SHORT_MOTD  */
  YYSYMBOL_SPECIALS_IN_IDENT = 153,        /* SPECIALS_IN_IDENT  */
  YYSYMBOL_SPOOF = 154,                    /* SPOOF  */
  YYSYMBOL_SQUIT = 155,                    /* SQUIT  */
  YYSYMBOL_STATS_E_DISABLED = 156,         /* STATS_E_DISABLED  */
  YYSYMBOL_STATS_U_OPER_ONLY = 157,        /* STATS_U_OPER_ONLY  */
  YYSYMBOL_SUFFIX = 158,                   /* SUFFIX  */
  YYSYMBOL_T_ALL = 159,                    /* T_ALL  */
  YYSYMBOL_T_BIND = 160,                   /* T_BIND  */
  YYSYMBOL_T_COMMAND = 161,                /* T_COMMAND  */
  YYSYMBOL_T_CLUSTER = 162,                /* T_CLUSTER  */
  YYSYMBOL_T_DEBUG = 163,                  /* T_DEBUG  */
  YYSYMBOL_T_DLINE = 164,                  /* T_DLINE  */
  YYSYMBOL_T_FILE = 165,                   /* T_FILE  */
  YYSYMBOL_T_GLOBOPS = 166,                /* T_GLOBOPS  */
  YYSYMBOL_T_IPV4 = 167,                   /* T_IPV4  */
  YYSYMBOL_T_IPV6 = 168,                   /* T_IPV6  */
  YYSYMBOL_T_LOCOPS = 169,                 /* T_LOCOPS  */
  YYSYMBOL_T_LOG = 170,                    /* T_LOG  */
  YYSYMBOL_T_PREPEND = 171,                /* T_PREPEND  */
  YYSYMBOL_T_PSEUDO = 172,                 /* T_PSEUDO  */
  YYSYMBOL_T_RECVQ = 173,                  /* T_RECVQ  */
  YYSYMBOL_T_RESTART = 174,                /* T_RESTART  */
  YYSYMBOL_T_SERVER = 175,                 /* T_SERVER  */
  YYSYMBOL_T_SERVICE = 176,                /* T_SERVICE  */
  YYSYMBOL_T_SHARED = 177,                 /* T_SHARED  */
  YYSYMBOL_T_SIZE = 178,                   /* T_SIZE  */
  YYSYMBOL_T_TARGET = 179,                 /* T_TARGET  */
  YYSYMBOL_T_TLS = 180,                    /* T_TLS  */
  YYSYMBOL_T_UMODES = 181,                 /* T_UMODES  */
  YYSYMBOL_T_UNDLINE = 182,                /* T_UNDLINE  */
  YYSYMBOL_T_UNLIMITED = 183,              /* T_UNLIMITED  */
  YYSYMBOL_T_UNRESV = 184,                 /* T_UNRESV  */
  YYSYMBOL_T_UNXLINE = 185,                /* T_UNXLINE  */
  YYSYMBOL_T_WEBIRC = 186,                 /* T_WEBIRC  */
  YYSYMBOL_TBOOL = 187,                    /* TBOOL  */
  YYSYMBOL_THROTTLE_COUNT = 188,           /* THROTTLE_COUNT  */
  YYSYMBOL_THROTTLE_TIME = 189,            /* THROTTLE_TIME  */
  YYSYMBOL_TIMEOUT = 190,                  /* TIMEOUT  */
  YYSYMBOL_TLS_CERTIFICATE_FILE = 191,     /* TLS_CERTIFICATE_FILE  */
  YYSYMBOL_TLS_CERTIFICATE_FINGERPRINT = 192, /* TLS_CERTIFICATE_FINGERPRINT  */
  YYSYMBOL_TLS_PRIVATE_KEY_FILE = 193,     /* TLS_PRIVATE_KEY_FILE  */
  YYSYMBOL_TLS_CONNECTION_REQUIRED = 194,  /* TLS_CONNECTION_REQUIRED  */
  YYSYMBOL_TS_MAX_DELTA = 195,             /* TS_MAX_DELTA  */
  YYSYMBOL_TS_WARN_DELTA = 196,            /* TS_WARN_DELTA  */
  YYSYMBOL_TWODOTS = 197,                  /* TWODOTS  */
  YYSYMBOL_TYPE = 198,                     /* TYPE  */
  YYSYMBOL_UNKLINE = 199,                  /* UNKLINE  */
  YYSYMBOL_USE_LOGGING = 200,              /* USE_LOGGING  */
  YYSYMBOL_USER = 201,                     /* USER  */
  YYSYMBOL_WARN_NO_CONNECT_BLOCK = 202,    /* WARN_NO_CONNECT_BLOCK  */
  YYSYMBOL_WHOIS = 203,                    /* WHOIS  */
  YYSYMBOL_WHOWAS_HISTORY_LENGTH = 204,    /* WHOWAS_HISTORY_LENGTH  */
  YYSYMBOL_XLINE = 205,                    /* XLINE  */
  YYSYMBOL_XLINE_EXEMPT = 206,             /* XLINE_EXEMPT  */
  YYSYMBOL_QSTRING = 207,                  /* QSTRING  */
  YYSYMBOL_DECIMAL = 208,                  /* DECIMAL  */
  YYSYMBOL_NUMBER = 209,                   /* NUMBER  */
  YYSYMBOL_210_ = 210,                     /* ';'  */
  YYSYMBOL_211_ = 211,                     /* '}'  */
  YYSYMBOL_212_ = 212,                     /* '='  */
  YYSYMBOL_213_ = 213,                     /* ':'  */
  YYSYMBOL_214_ = 214,                     /* ','  */
  YYSYMBOL_215_ = 215,                     /* '{'  */
  YYSYMBOL_YYACCEPT = 216,                 /* $accept  */
  YYSYMBOL_conf = 217,                     /* conf  */
  YYSYMBOL_conf_item = 218,                /* conf_item  */
  YYSYMBOL_unsigned_number = 219,          /* unsigned_number  */
  YYSYMBOL_uint32_number = 220,            /* uint32_number  */
  YYSYMBOL_size_number = 221,              /* size_number  */
  YYSYMBOL_unsigned_timespec = 222,        /* unsigned_timespec  */
  YYSYMBOL_uint32_timespec = 223,          /* uint32_timespec  */
  YYSYMBOL_uintmax_timespec = 224,         /* uintmax_timespec  */
  YYSYMBOL_time_components = 225,          /* time_components  */
  YYSYMBOL_time_component = 226,           /* time_component  */
  YYSYMBOL_time_unit = 227,                /* time_unit  */
  YYSYMBOL_unsigned_sizespec = 228,        /* unsigned_sizespec  */
  YYSYMBOL_size_components = 229,          /* size_components  */
  YYSYMBOL_size_component = 230,           /* size_component  */
  YYSYMBOL_size_unit = 231,                /* size_unit  */
  YYSYMBOL_port_number = 232,              /* port_number  */
  YYSYMBOL_module_base_path_entry = 233,   /* module_base_path_entry  */
  YYSYMBOL_loadmodule_entry = 234,         /* loadmodule_entry  */
  YYSYMBOL_module_string = 235,            /* module_string  */
  YYSYMBOL_module_attributes = 236,        /* module_attributes  */
  YYSYMBOL_module_attributes_items = 237,  /* module_attributes_items  */
  YYSYMBOL_module_attributes_item = 238,   /* module_attributes_item  */
  YYSYMBOL_serverinfo_entry = 239,         /* serverinfo_entry  */
  YYSYMBOL_serverinfo_items = 240,         /* serverinfo_items  */
  YYSYMBOL_serverinfo_item = 241,          /* serverinfo_item  */
  YYSYMBOL_serverinfo_tls_certificate_file = 242, /* serverinfo_tls_certificate_file  */
  YYSYMBOL_serverinfo_tls_private_key_file = 243, /* serverinfo_tls_private_key_file  */
  YYSYMBOL_serverinfo_name = 244,          /* serverinfo_name  */
  YYSYMBOL_serverinfo_sid = 245,           /* serverinfo_sid  */
  YYSYMBOL_serverinfo_description = 246,   /* serverinfo_description  */
  YYSYMBOL_serverinfo_network_name = 247,  /* serverinfo_network_name  */
  YYSYMBOL_serverinfo_network_description = 248, /* serverinfo_network_description  */
  YYSYMBOL_serverinfo_autoconnect = 249,   /* serverinfo_autoconnect  */
  YYSYMBOL_serverinfo_max_clients = 250,   /* serverinfo_max_clients  */
  YYSYMBOL_serverinfo_max_nick_length = 251, /* serverinfo_max_nick_length  */
  YYSYMBOL_serverinfo_motd_file = 252,     /* serverinfo_motd_file  */
  YYSYMBOL_serverinfo_hub = 253,           /* serverinfo_hub  */
  YYSYMBOL_admin_entry = 254,              /* admin_entry  */
  YYSYMBOL_admin_items = 255,              /* admin_items  */
  YYSYMBOL_admin_item = 256,               /* admin_item  */
  YYSYMBOL_admin_name = 257,               /* admin_name  */
  YYSYMBOL_admin_email = 258,              /* admin_email  */
  YYSYMBOL_admin_description = 259,        /* admin_description  */
  YYSYMBOL_motd_entry = 260,               /* motd_entry  */
  YYSYMBOL_261_1 = 261,                    /* $@1  */
  YYSYMBOL_motd_items = 262,               /* motd_items  */
  YYSYMBOL_motd_item = 263,                /* motd_item  */
  YYSYMBOL_motd_mask = 264,                /* motd_mask  */
  YYSYMBOL_motd_file = 265,                /* motd_file  */
  YYSYMBOL_pseudo_entry = 266,             /* pseudo_entry  */
  YYSYMBOL_267_2 = 267,                    /* $@2  */
  YYSYMBOL_pseudo_items = 268,             /* pseudo_items  */
  YYSYMBOL_pseudo_item = 269,              /* pseudo_item  */
  YYSYMBOL_pseudo_command = 270,           /* pseudo_command  */
  YYSYMBOL_pseudo_name = 271,              /* pseudo_name  */
  YYSYMBOL_pseudo_prepend = 272,           /* pseudo_prepend  */
  YYSYMBOL_pseudo_target = 273,            /* pseudo_target  */
  YYSYMBOL_logging_entry = 274,            /* logging_entry  */
  YYSYMBOL_logging_items = 275,            /* logging_items  */
  YYSYMBOL_logging_item = 276,             /* logging_item  */
  YYSYMBOL_logging_use_logging = 277,      /* logging_use_logging  */
  YYSYMBOL_logging_file_entry = 278,       /* logging_file_entry  */
  YYSYMBOL_279_3 = 279,                    /* $@3  */
  YYSYMBOL_logging_file_items = 280,       /* logging_file_items  */
  YYSYMBOL_logging_file_item = 281,        /* logging_file_item  */
  YYSYMBOL_logging_file_name = 282,        /* logging_file_name  */
  YYSYMBOL_logging_file_size = 283,        /* logging_file_size  */
  YYSYMBOL_logging_file_type = 284,        /* logging_file_type  */
  YYSYMBOL_285_4 = 285,                    /* $@4  */
  YYSYMBOL_logging_file_type_item = 286,   /* logging_file_type_item  */
  YYSYMBOL_oper_entry = 287,               /* oper_entry  */
  YYSYMBOL_288_5 = 288,                    /* $@5  */
  YYSYMBOL_oper_items = 289,               /* oper_items  */
  YYSYMBOL_oper_item = 290,                /* oper_item  */
  YYSYMBOL_oper_name = 291,                /* oper_name  */
  YYSYMBOL_oper_user = 292,                /* oper_user  */
  YYSYMBOL_oper_password = 293,            /* oper_password  */
  YYSYMBOL_oper_whois = 294,               /* oper_whois  */
  YYSYMBOL_oper_encrypted = 295,           /* oper_encrypted  */
  YYSYMBOL_oper_tls_certificate_fingerprint = 296, /* oper_tls_certificate_fingerprint  */
  YYSYMBOL_oper_tls_connection_required = 297, /* oper_tls_connection_required  */
  YYSYMBOL_oper_class = 298,               /* oper_class  */
  YYSYMBOL_oper_umodes = 299,              /* oper_umodes  */
  YYSYMBOL_oper_flags = 300,               /* oper_flags  */
  YYSYMBOL_301_6 = 301,                    /* $@6  */
  YYSYMBOL_oper_flags_items = 302,         /* oper_flags_items  */
  YYSYMBOL_oper_flags_item = 303,          /* oper_flags_item  */
  YYSYMBOL_class_entry = 304,              /* class_entry  */
  YYSYMBOL_305_7 = 305,                    /* $@7  */
  YYSYMBOL_class_items = 306,              /* class_items  */
  YYSYMBOL_class_item = 307,               /* class_item  */
  YYSYMBOL_class_name = 308,               /* class_name  */
  YYSYMBOL_class_ping_time = 309,          /* class_ping_time  */
  YYSYMBOL_class_number_per_ip_local = 310, /* class_number_per_ip_local  */
  YYSYMBOL_class_number_per_ip_global = 311, /* class_number_per_ip_global  */
  YYSYMBOL_class_max_channels = 312,       /* class_max_channels  */
  YYSYMBOL_class_max_number = 313,         /* class_max_number  */
  YYSYMBOL_class_sendq = 314,              /* class_sendq  */
  YYSYMBOL_class_recvq = 315,              /* class_recvq  */
  YYSYMBOL_class_cidr_bitlen_ipv4 = 316,   /* class_cidr_bitlen_ipv4  */
  YYSYMBOL_class_cidr_bitlen_ipv6 = 317,   /* class_cidr_bitlen_ipv6  */
  YYSYMBOL_class_number_per_cidr = 318,    /* class_number_per_cidr  */
  YYSYMBOL_listen_entry = 319,             /* listen_entry  */
  YYSYMBOL_320_8 = 320,                    /* $@8  */
  YYSYMBOL_listen_flags = 321,             /* listen_flags  */
  YYSYMBOL_322_9 = 322,                    /* $@9  */
  YYSYMBOL_listen_flags_items = 323,       /* listen_flags_items  */
  YYSYMBOL_listen_flags_item = 324,        /* listen_flags_item  */
  YYSYMBOL_listen_items = 325,             /* listen_items  */
  YYSYMBOL_listen_item = 326,              /* listen_item  */
  YYSYMBOL_listen_port = 327,              /* listen_port  */
  YYSYMBOL_328_10 = 328,                   /* $@10  */
  YYSYMBOL_port_items = 329,               /* port_items  */
  YYSYMBOL_port_item = 330,                /* port_item  */
  YYSYMBOL_listen_address = 331,           /* listen_address  */
  YYSYMBOL_listen_host = 332,              /* listen_host  */
  YYSYMBOL_auth_entry = 333,               /* auth_entry  */
  YYSYMBOL_334_11 = 334,                   /* $@11  */
  YYSYMBOL_auth_items = 335,               /* auth_items  */
  YYSYMBOL_auth_item = 336,                /* auth_item  */
  YYSYMBOL_auth_user = 337,                /* auth_user  */
  YYSYMBOL_auth_passwd = 338,              /* auth_passwd  */
  YYSYMBOL_auth_class = 339,               /* auth_class  */
  YYSYMBOL_auth_encrypted = 340,           /* auth_encrypted  */
  YYSYMBOL_auth_flags = 341,               /* auth_flags  */
  YYSYMBOL_342_12 = 342,                   /* $@12  */
  YYSYMBOL_auth_flags_items = 343,         /* auth_flags_items  */
  YYSYMBOL_auth_flags_item = 344,          /* auth_flags_item  */
  YYSYMBOL_auth_spoof = 345,               /* auth_spoof  */
  YYSYMBOL_resv_entry = 346,               /* resv_entry  */
  YYSYMBOL_347_13 = 347,                   /* $@13  */
  YYSYMBOL_resv_items = 348,               /* resv_items  */
  YYSYMBOL_resv_item = 349,                /* resv_item  */
  YYSYMBOL_resv_mask = 350,                /* resv_mask  */
  YYSYMBOL_resv_reason = 351,              /* resv_reason  */
  YYSYMBOL_resv_exempt = 352,              /* resv_exempt  */
  YYSYMBOL_service_entry = 353,            /* service_entry  */
  YYSYMBOL_service_items = 354,            /* service_items  */
  YYSYMBOL_service_item = 355,             /* service_item  */
  YYSYMBOL_service_name = 356,             /* service_name  */
  YYSYMBOL_shared_entry = 357,             /* shared_entry  */
  YYSYMBOL_358_14 = 358,                   /* $@14  */
  YYSYMBOL_shared_items = 359,             /* shared_items  */
  YYSYMBOL_shared_item = 360,              /* shared_item  */
  YYSYMBOL_shared_name = 361,              /* shared_name  */
  YYSYMBOL_shared_user = 362,              /* shared_user  */
  YYSYMBOL_shared_type = 363,              /* shared_type  */
  YYSYMBOL_364_15 = 364,                   /* $@15  */
  YYSYMBOL_shared_types = 365,             /* shared_types  */
  YYSYMBOL_shared_type_item = 366,         /* shared_type_item  */
  YYSYMBOL_cluster_entry = 367,            /* cluster_entry  */
  YYSYMBOL_368_16 = 368,                   /* $@16  */
  YYSYMBOL_cluster_items = 369,            /* cluster_items  */
  YYSYMBOL_cluster_item = 370,             /* cluster_item  */
  YYSYMBOL_cluster_name = 371,             /* cluster_name  */
  YYSYMBOL_cluster_type = 372,             /* cluster_type  */
  YYSYMBOL_373_17 = 373,                   /* $@17  */
  YYSYMBOL_cluster_types = 374,            /* cluster_types  */
  YYSYMBOL_cluster_type_item = 375,        /* cluster_type_item  */
  YYSYMBOL_connect_entry = 376,            /* connect_entry  */
  YYSYMBOL_377_18 = 377,                   /* $@18  */
  YYSYMBOL_connect_items = 378,            /* connect_items  */
  YYSYMBOL_connect_item = 379,             /* connect_item  */
  YYSYMBOL_connect_name = 380,             /* connect_name  */
  YYSYMBOL_connect_host = 381,             /* connect_host  */
  YYSYMBOL_connect_timeout = 382,          /* connect_timeout  */
  YYSYMBOL_connect_retry_delay = 383,      /* connect_retry_delay  */
  YYSYMBOL_connect_bind = 384,             /* connect_bind  */
  YYSYMBOL_connect_send_password = 385,    /* connect_send_password  */
  YYSYMBOL_connect_accept_password = 386,  /* connect_accept_password  */
  YYSYMBOL_connect_tls_certificate_fingerprint = 387, /* connect_tls_certificate_fingerprint  */
  YYSYMBOL_connect_port = 388,             /* connect_port  */
  YYSYMBOL_connect_aftype = 389,           /* connect_aftype  */
  YYSYMBOL_connect_flags = 390,            /* connect_flags  */
  YYSYMBOL_391_19 = 391,                   /* $@19  */
  YYSYMBOL_connect_flags_items = 392,      /* connect_flags_items  */
  YYSYMBOL_connect_flags_item = 393,       /* connect_flags_item  */
  YYSYMBOL_connect_encrypted = 394,        /* connect_encrypted  */
  YYSYMBOL_connect_hub_mask = 395,         /* connect_hub_mask  */
  YYSYMBOL_connect_leaf_mask = 396,        /* connect_leaf_mask  */
  YYSYMBOL_connect_class = 397,            /* connect_class  */
  YYSYMBOL_kill_entry = 398,               /* kill_entry  */
  YYSYMBOL_399_20 = 399,                   /* $@20  */
  YYSYMBOL_kill_items = 400,               /* kill_items  */
  YYSYMBOL_kill_item = 401,                /* kill_item  */
  YYSYMBOL_kill_user = 402,                /* kill_user  */
  YYSYMBOL_kill_reason = 403,              /* kill_reason  */
  YYSYMBOL_deny_entry = 404,               /* deny_entry  */
  YYSYMBOL_405_21 = 405,                   /* $@21  */
  YYSYMBOL_deny_items = 406,               /* deny_items  */
  YYSYMBOL_deny_item = 407,                /* deny_item  */
  YYSYMBOL_deny_ip = 408,                  /* deny_ip  */
  YYSYMBOL_deny_reason = 409,              /* deny_reason  */
  YYSYMBOL_exempt_entry = 410,             /* exempt_entry  */
  YYSYMBOL_exempt_items = 411,             /* exempt_items  */
  YYSYMBOL_exempt_item = 412,              /* exempt_item  */
  YYSYMBOL_exempt_ip = 413,                /* exempt_ip  */
  YYSYMBOL_gecos_entry = 414,              /* gecos_entry  */
  YYSYMBOL_415_22 = 415,                   /* $@22  */
  YYSYMBOL_gecos_items = 416,              /* gecos_items  */
  YYSYMBOL_gecos_item = 417,               /* gecos_item  */
  YYSYMBOL_gecos_name = 418,               /* gecos_name  */
  YYSYMBOL_gecos_reason = 419,             /* gecos_reason  */
  YYSYMBOL_general_entry = 420,            /* general_entry  */
  YYSYMBOL_general_items = 421,            /* general_items  */
  YYSYMBOL_general_item = 422,             /* general_item  */
  YYSYMBOL_general_away_count = 423,       /* general_away_count  */
  YYSYMBOL_general_away_time = 424,        /* general_away_time  */
  YYSYMBOL_general_max_monitor = 425,      /* general_max_monitor  */
  YYSYMBOL_general_whowas_history_length = 426, /* general_whowas_history_length  */
  YYSYMBOL_general_dline_min_cidr = 427,   /* general_dline_min_cidr  */
  YYSYMBOL_general_dline_min_cidr6 = 428,  /* general_dline_min_cidr6  */
  YYSYMBOL_general_kline_min_cidr = 429,   /* general_kline_min_cidr  */
  YYSYMBOL_general_kline_min_cidr6 = 430,  /* general_kline_min_cidr6  */
  YYSYMBOL_general_kill_chase_time_limit = 431, /* general_kill_chase_time_limit  */
  YYSYMBOL_general_max_nick_time = 432,    /* general_max_nick_time  */
  YYSYMBOL_general_max_nick_changes = 433, /* general_max_nick_changes  */
  YYSYMBOL_general_max_accept = 434,       /* general_max_accept  */
  YYSYMBOL_general_max_away_length = 435,  /* general_max_away_length  */
  YYSYMBOL_general_anti_spam_exit_message_time = 436, /* general_anti_spam_exit_message_time  */
  YYSYMBOL_general_ts_warn_delta = 437,    /* general_ts_warn_delta  */
  YYSYMBOL_general_ts_max_delta = 438,     /* general_ts_max_delta  */
  YYSYMBOL_general_invisible_on_connect = 439, /* general_invisible_on_connect  */
  YYSYMBOL_general_warn_no_connect_block = 440, /* general_warn_no_connect_block  */
  YYSYMBOL_general_stats_e_disabled = 441, /* general_stats_e_disabled  */
  YYSYMBOL_general_stats_u_oper_only = 442, /* general_stats_u_oper_only  */
  YYSYMBOL_general_pace_wait = 443,        /* general_pace_wait  */
  YYSYMBOL_general_caller_id_wait = 444,   /* general_caller_id_wait  */
  YYSYMBOL_general_opers_bypass_callerid = 445, /* general_opers_bypass_callerid  */
  YYSYMBOL_general_pace_wait_simple = 446, /* general_pace_wait_simple  */
  YYSYMBOL_general_short_motd = 447,       /* general_short_motd  */
  YYSYMBOL_general_specials_in_ident = 448, /* general_specials_in_ident  */
  YYSYMBOL_general_max_targets = 449,      /* general_max_targets  */
  YYSYMBOL_general_ping_cookie = 450,      /* general_ping_cookie  */
  YYSYMBOL_general_disable_ident = 451,    /* general_disable_ident  */
  YYSYMBOL_general_disable_dns = 452,      /* general_disable_dns  */
  YYSYMBOL_general_throttle_count = 453,   /* general_throttle_count  */
  YYSYMBOL_general_throttle_time = 454,    /* general_throttle_time  */
  YYSYMBOL_general_oper_umodes = 455,      /* general_oper_umodes  */
  YYSYMBOL_general_min_nonwildcard = 456,  /* general_min_nonwildcard  */
  YYSYMBOL_general_min_nonwildcard_simple = 457, /* general_min_nonwildcard_simple  */
  YYSYMBOL_general_message_flood_count = 458, /* general_message_flood_count  */
  YYSYMBOL_general_message_flood_time = 459, /* general_message_flood_time  */
  YYSYMBOL_general_registration_timeout = 460, /* general_registration_timeout  */
  YYSYMBOL_general_sasl_service = 461,     /* general_sasl_service  */
  YYSYMBOL_cloak_entry = 462,              /* cloak_entry  */
  YYSYMBOL_cloak_items = 463,              /* cloak_items  */
  YYSYMBOL_cloak_item = 464,               /* cloak_item  */
  YYSYMBOL_cloak_enabled = 465,            /* cloak_enabled  */
  YYSYMBOL_cloak_cidr_len_ipv4 = 466,      /* cloak_cidr_len_ipv4  */
  YYSYMBOL_cloak_cidr_len_ipv6 = 467,      /* cloak_cidr_len_ipv6  */
  YYSYMBOL_cloak_num_bits = 468,           /* cloak_num_bits  */
  YYSYMBOL_cloak_secret = 469,             /* cloak_secret  */
  YYSYMBOL_cloak_suffix = 470,             /* cloak_suffix  */
  YYSYMBOL_channel_entry = 471,            /* channel_entry  */
  YYSYMBOL_channel_items = 472,            /* channel_items  */
  YYSYMBOL_channel_item = 473,             /* channel_item  */
  YYSYMBOL_channel_disable_fake_channels = 474, /* channel_disable_fake_channels  */
  YYSYMBOL_channel_invite_client_count = 475, /* channel_invite_client_count  */
  YYSYMBOL_channel_invite_client_time = 476, /* channel_invite_client_time  */
  YYSYMBOL_channel_invite_delay_channel = 477, /* channel_invite_delay_channel  */
  YYSYMBOL_channel_invite_expire_time = 478, /* channel_invite_expire_time  */
  YYSYMBOL_channel_knock_client_count = 479, /* channel_knock_client_count  */
  YYSYMBOL_channel_knock_client_time = 480, /* channel_knock_client_time  */
  YYSYMBOL_channel_knock_delay_channel = 481, /* channel_knock_delay_channel  */
  YYSYMBOL_channel_max_channels = 482,     /* channel_max_channels  */
  YYSYMBOL_channel_max_invites = 483,      /* channel_max_invites  */
  YYSYMBOL_channel_max_bans = 484,         /* channel_max_bans  */
  YYSYMBOL_channel_max_bans_large = 485,   /* channel_max_bans_large  */
  YYSYMBOL_channel_max_kick_length = 486,  /* channel_max_kick_length  */
  YYSYMBOL_channel_max_topic_length = 487, /* channel_max_topic_length  */
  YYSYMBOL_channel_join_flood_count = 488, /* channel_join_flood_count  */
  YYSYMBOL_channel_join_flood_time = 489,  /* channel_join_flood_time  */
  YYSYMBOL_channel_join_part_spam_count = 490, /* channel_join_part_spam_count  */
  YYSYMBOL_channel_join_part_spam_time = 491, /* channel_join_part_spam_time  */
  YYSYMBOL_serverhide_entry = 492,         /* serverhide_entry  */
  YYSYMBOL_serverhide_items = 493,         /* serverhide_items  */
  YYSYMBOL_serverhide_item = 494,          /* serverhide_item  */
  YYSYMBOL_serverhide_flatten_links = 495, /* serverhide_flatten_links  */
  YYSYMBOL_serverhide_flatten_links_delay = 496, /* serverhide_flatten_links_delay  */
  YYSYMBOL_serverhide_flatten_links_file = 497, /* serverhide_flatten_links_file  */
  YYSYMBOL_serverhide_disable_remote_commands = 498, /* serverhide_disable_remote_commands  */
  YYSYMBOL_serverhide_hide_servers = 499,  /* serverhide_hide_servers  */
  YYSYMBOL_serverhide_hide_services = 500, /* serverhide_hide_services  */
  YYSYMBOL_serverhide_hidden_name = 501,   /* serverhide_hidden_name  */
  YYSYMBOL_serverhide_hidden = 502         /* serverhide_hidden  */
};
typedef enum yysymbol_kind_t yysymbol_kind_t;




#ifdef short
# undef short
#endif

/* On compilers that do not define __PTRDIFF_MAX__ etc., make sure
   <limits.h> and (if available) <stdint.h> are included
   so that the code can choose integer types of a good width.  */

#ifndef __PTRDIFF_MAX__
# include <limits.h> /* INFRINGES ON USER NAME SPACE */
# if defined __STDC_VERSION__ && 199901 <= __STDC_VERSION__
#  include <stdint.h> /* INFRINGES ON USER NAME SPACE */
#  define YY_STDINT_H
# endif
#endif

/* Narrow types that promote to a signed type and that can represent a
   signed or unsigned integer of at least N bits.  In tables they can
   save space and decrease cache pressure.  Promoting to a signed type
   helps avoid bugs in integer arithmetic.  */

#ifdef __INT_LEAST8_MAX__
typedef __INT_LEAST8_TYPE__ yytype_int8;
#elif defined YY_STDINT_H
typedef int_least8_t yytype_int8;
#else
typedef signed char yytype_int8;
#endif

#ifdef __INT_LEAST16_MAX__
typedef __INT_LEAST16_TYPE__ yytype_int16;
#elif defined YY_STDINT_H
typedef int_least16_t yytype_int16;
#else
typedef short yytype_int16;
#endif

/* Work around bug in HP-UX 11.23, which defines these macros
   incorrectly for preprocessor constants.  This workaround can likely
   be removed in 2023, as HPE has promised support for HP-UX 11.23
   (aka HP-UX 11i v2) only through the end of 2022; see Table 2 of
   <https://h20195.www2.hpe.com/V2/getpdf.aspx/4AA4-7673ENW.pdf>.  */
#ifdef __hpux
# undef UINT_LEAST8_MAX
# undef UINT_LEAST16_MAX
# define UINT_LEAST8_MAX 255
# define UINT_LEAST16_MAX 65535
#endif

#if defined __UINT_LEAST8_MAX__ && __UINT_LEAST8_MAX__ <= __INT_MAX__
typedef __UINT_LEAST8_TYPE__ yytype_uint8;
#elif (!defined __UINT_LEAST8_MAX__ && defined YY_STDINT_H \
       && UINT_LEAST8_MAX <= INT_MAX)
typedef uint_least8_t yytype_uint8;
#elif !defined __UINT_LEAST8_MAX__ && UCHAR_MAX <= INT_MAX
typedef unsigned char yytype_uint8;
#else
typedef short yytype_uint8;
#endif

#if defined __UINT_LEAST16_MAX__ && __UINT_LEAST16_MAX__ <= __INT_MAX__
typedef __UINT_LEAST16_TYPE__ yytype_uint16;
#elif (!defined __UINT_LEAST16_MAX__ && defined YY_STDINT_H \
       && UINT_LEAST16_MAX <= INT_MAX)
typedef uint_least16_t yytype_uint16;
#elif !defined __UINT_LEAST16_MAX__ && USHRT_MAX <= INT_MAX
typedef unsigned short yytype_uint16;
#else
typedef int yytype_uint16;
#endif

#ifndef YYPTRDIFF_T
# if defined __PTRDIFF_TYPE__ && defined __PTRDIFF_MAX__
#  define YYPTRDIFF_T __PTRDIFF_TYPE__
#  define YYPTRDIFF_MAXIMUM __PTRDIFF_MAX__
# elif defined PTRDIFF_MAX
#  ifndef ptrdiff_t
#   include <stddef.h> /* INFRINGES ON USER NAME SPACE */
#  endif
#  define YYPTRDIFF_T ptrdiff_t
#  define YYPTRDIFF_MAXIMUM PTRDIFF_MAX
# else
#  define YYPTRDIFF_T long
#  define YYPTRDIFF_MAXIMUM LONG_MAX
# endif
#endif

#ifndef YYSIZE_T
# ifdef __SIZE_TYPE__
#  define YYSIZE_T __SIZE_TYPE__
# elif defined size_t
#  define YYSIZE_T size_t
# elif defined __STDC_VERSION__ && 199901 <= __STDC_VERSION__
#  include <stddef.h> /* INFRINGES ON USER NAME SPACE */
#  define YYSIZE_T size_t
# else
#  define YYSIZE_T unsigned
# endif
#endif

#define YYSIZE_MAXIMUM                                  \
  YY_CAST (YYPTRDIFF_T,                                 \
           (YYPTRDIFF_MAXIMUM < YY_CAST (YYSIZE_T, -1)  \
            ? YYPTRDIFF_MAXIMUM                         \
            : YY_CAST (YYSIZE_T, -1)))

#define YYSIZEOF(X) YY_CAST (YYPTRDIFF_T, sizeof (X))


/* Stored state numbers (used for stacks). */
typedef yytype_int16 yy_state_t;

/* State numbers in computations.  */
typedef int yy_state_fast_t;

#ifndef YY_
# if defined YYENABLE_NLS && YYENABLE_NLS
#  if ENABLE_NLS
#   include <libintl.h> /* INFRINGES ON USER NAME SPACE */
#   define YY_(Msgid) dgettext ("bison-runtime", Msgid)
#  endif
# endif
# ifndef YY_
#  define YY_(Msgid) Msgid
# endif
#endif


#ifndef YY_ATTRIBUTE_PURE
# if defined __GNUC__ && 2 < __GNUC__ + (96 <= __GNUC_MINOR__)
#  define YY_ATTRIBUTE_PURE __attribute__ ((__pure__))
# else
#  define YY_ATTRIBUTE_PURE
# endif
#endif

#ifndef YY_ATTRIBUTE_UNUSED
# if defined __GNUC__ && 2 < __GNUC__ + (7 <= __GNUC_MINOR__)
#  define YY_ATTRIBUTE_UNUSED __attribute__ ((__unused__))
# else
#  define YY_ATTRIBUTE_UNUSED
# endif
#endif

/* Suppress unused-variable warnings by "using" E.  */
#if ! defined lint || defined __GNUC__
# define YY_USE(E) ((void) (E))
#else
# define YY_USE(E) /* empty */
#endif

/* Suppress an incorrect diagnostic about yylval being uninitialized.  */
#if defined __GNUC__ && ! defined __ICC && 406 <= __GNUC__ * 100 + __GNUC_MINOR__
# if __GNUC__ * 100 + __GNUC_MINOR__ < 407
#  define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN                           \
    _Pragma ("GCC diagnostic push")                                     \
    _Pragma ("GCC diagnostic ignored \"-Wuninitialized\"")
# else
#  define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN                           \
    _Pragma ("GCC diagnostic push")                                     \
    _Pragma ("GCC diagnostic ignored \"-Wuninitialized\"")              \
    _Pragma ("GCC diagnostic ignored \"-Wmaybe-uninitialized\"")
# endif
# define YY_IGNORE_MAYBE_UNINITIALIZED_END      \
    _Pragma ("GCC diagnostic pop")
#else
# define YY_INITIAL_VALUE(Value) Value
#endif
#ifndef YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
# define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
# define YY_IGNORE_MAYBE_UNINITIALIZED_END
#endif
#ifndef YY_INITIAL_VALUE
# define YY_INITIAL_VALUE(Value) /* Nothing. */
#endif

#if defined __cplusplus && defined __GNUC__ && ! defined __ICC && 6 <= __GNUC__
# define YY_IGNORE_USELESS_CAST_BEGIN                          \
    _Pragma ("GCC diagnostic push")                            \
    _Pragma ("GCC diagnostic ignored \"-Wuseless-cast\"")
# define YY_IGNORE_USELESS_CAST_END            \
    _Pragma ("GCC diagnostic pop")
#endif
#ifndef YY_IGNORE_USELESS_CAST_BEGIN
# define YY_IGNORE_USELESS_CAST_BEGIN
# define YY_IGNORE_USELESS_CAST_END
#endif


#define YY_ASSERT(E) ((void) (0 && (E)))

#if 1

/* The parser invokes alloca or malloc; define the necessary symbols.  */

# ifdef YYSTACK_USE_ALLOCA
#  if YYSTACK_USE_ALLOCA
#   ifdef __GNUC__
#    define YYSTACK_ALLOC __builtin_alloca
#   elif defined __BUILTIN_VA_ARG_INCR
#    include <alloca.h> /* INFRINGES ON USER NAME SPACE */
#   elif defined _AIX
#    define YYSTACK_ALLOC __alloca
#   elif defined _MSC_VER
#    include <malloc.h> /* INFRINGES ON USER NAME SPACE */
#    define alloca _alloca
#   else
#    define YYSTACK_ALLOC alloca
#    if ! defined _ALLOCA_H && ! defined EXIT_SUCCESS
#     include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
      /* Use EXIT_SUCCESS as a witness for stdlib.h.  */
#     ifndef EXIT_SUCCESS
#      define EXIT_SUCCESS 0
#     endif
#    endif
#   endif
#  endif
# endif

# ifdef YYSTACK_ALLOC
   /* Pacify GCC's 'empty if-body' warning.  */
#  define YYSTACK_FREE(Ptr) do { /* empty */; } while (0)
#  ifndef YYSTACK_ALLOC_MAXIMUM
    /* The OS might guarantee only one guard page at the bottom of the stack,
       and a page size can be as small as 4096 bytes.  So we cannot safely
       invoke alloca (N) if N exceeds 4096.  Use a slightly smaller number
       to allow for a few compiler-allocated temporary stack slots.  */
#   define YYSTACK_ALLOC_MAXIMUM 4032 /* reasonable circa 2006 */
#  endif
# else
#  define YYSTACK_ALLOC YYMALLOC
#  define YYSTACK_FREE YYFREE
#  ifndef YYSTACK_ALLOC_MAXIMUM
#   define YYSTACK_ALLOC_MAXIMUM YYSIZE_MAXIMUM
#  endif
#  if (defined __cplusplus && ! defined EXIT_SUCCESS \
       && ! ((defined YYMALLOC || defined malloc) \
             && (defined YYFREE || defined free)))
#   include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
#   ifndef EXIT_SUCCESS
#    define EXIT_SUCCESS 0
#   endif
#  endif
#  ifndef YYMALLOC
#   define YYMALLOC malloc
#   if ! defined malloc && ! defined EXIT_SUCCESS
void *malloc (YYSIZE_T); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
#  ifndef YYFREE
#   define YYFREE free
#   if ! defined free && ! defined EXIT_SUCCESS
void free (void *); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
# endif
#endif /* 1 */

#if (! defined yyoverflow \
     && (! defined __cplusplus \
         || (defined YYSTYPE_IS_TRIVIAL && YYSTYPE_IS_TRIVIAL)))

/* A type that is properly aligned for any stack member.  */
union yyalloc
{
  yy_state_t yyss_alloc;
  YYSTYPE yyvs_alloc;
};

/* The size of the maximum gap between one aligned stack and the next.  */
# define YYSTACK_GAP_MAXIMUM (YYSIZEOF (union yyalloc) - 1)

/* The size of an array large to enough to hold all stacks, each with
   N elements.  */
# define YYSTACK_BYTES(N) \
     ((N) * (YYSIZEOF (yy_state_t) + YYSIZEOF (YYSTYPE)) \
      + YYSTACK_GAP_MAXIMUM)

# define YYCOPY_NEEDED 1

/* Relocate STACK from its old location to the new one.  The
   local variables YYSIZE and YYSTACKSIZE give the old and new number of
   elements in the stack, and YYPTR gives the new location of the
   stack.  Advance YYPTR to a properly aligned location for the next
   stack.  */
# define YYSTACK_RELOCATE(Stack_alloc, Stack)                           \
    do                                                                  \
      {                                                                 \
        YYPTRDIFF_T yynewbytes;                                         \
        YYCOPY (&yyptr->Stack_alloc, Stack, yysize);                    \
        Stack = &yyptr->Stack_alloc;                                    \
        yynewbytes = yystacksize * YYSIZEOF (*Stack) + YYSTACK_GAP_MAXIMUM; \
        yyptr += yynewbytes / YYSIZEOF (*yyptr);                        \
      }                                                                 \
    while (0)

#endif

#if defined YYCOPY_NEEDED && YYCOPY_NEEDED
/* Copy COUNT objects from SRC to DST.  The source and destination do
   not overlap.  */
# ifndef YYCOPY
#  if defined __GNUC__ && 1 < __GNUC__
#   define YYCOPY(Dst, Src, Count) \
      __builtin_memcpy (Dst, Src, YY_CAST (YYSIZE_T, (Count)) * sizeof (*(Src)))
#  else
#   define YYCOPY(Dst, Src, Count)              \
      do                                        \
        {                                       \
          YYPTRDIFF_T yyi;                      \
          for (yyi = 0; yyi < (Count); yyi++)   \
            (Dst)[yyi] = (Src)[yyi];            \
        }                                       \
      while (0)
#  endif
# endif
#endif /* !YYCOPY_NEEDED */

/* YYFINAL -- State number of the termination state.  */
#define YYFINAL  2
/* YYLAST -- Last index in YYTABLE.  */
#define YYLAST   1157

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  216
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  287
/* YYNRULES -- Number of rules.  */
#define YYNRULES  589
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  1204

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   464


/* YYTRANSLATE(TOKEN-NUM) -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex, with out-of-bounds checking.  */
#define YYTRANSLATE(YYX)                                \
  (0 <= (YYX) && (YYX) <= YYMAXUTOK                     \
   ? YY_CAST (yysymbol_kind_t, yytranslate[YYX])        \
   : YYSYMBOL_YYUNDEF)

/* YYTRANSLATE[TOKEN-NUM] -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex.  */
static const yytype_uint8 yytranslate[] =
{
       0,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,   214,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,   213,   210,
       2,   212,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,   215,     2,   211,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     1,     2,     3,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    39,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    51,    52,    53,    54,
      55,    56,    57,    58,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    74,
      75,    76,    77,    78,    79,    80,    81,    82,    83,    84,
      85,    86,    87,    88,    89,    90,    91,    92,    93,    94,
      95,    96,    97,    98,    99,   100,   101,   102,   103,   104,
     105,   106,   107,   108,   109,   110,   111,   112,   113,   114,
     115,   116,   117,   118,   119,   120,   121,   122,   123,   124,
     125,   126,   127,   128,   129,   130,   131,   132,   133,   134,
     135,   136,   137,   138,   139,   140,   141,   142,   143,   144,
     145,   146,   147,   148,   149,   150,   151,   152,   153,   154,
     155,   156,   157,   158,   159,   160,   161,   162,   163,   164,
     165,   166,   167,   168,   169,   170,   171,   172,   173,   174,
     175,   176,   177,   178,   179,   180,   181,   182,   183,   184,
     185,   186,   187,   188,   189,   190,   191,   192,   193,   194,
     195,   196,   197,   198,   199,   200,   201,   202,   203,   204,
     205,   206,   207,   208,   209
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,   459,   459,   460,   463,   464,   465,   466,   467,   468,
     469,   470,   471,   472,   473,   474,   475,   476,   477,   478,
     479,   480,   481,   482,   483,   484,   485,   486,   487,   488,
     492,   503,   514,   525,   536,   547,   556,   558,   558,   567,
     574,   586,   587,   588,   589,   590,   593,   602,   613,   613,
     622,   629,   641,   642,   643,   644,   645,   646,   647,   650,
     665,   680,   692,   698,   700,   705,   708,   713,   716,   725,
     727,   727,   728,   729,   730,   731,   732,   733,   734,   735,
     736,   737,   738,   739,   740,   743,   752,   761,   775,   789,
     799,   813,   822,   828,   852,   875,   884,   894,   896,   896,
     897,   898,   899,   900,   902,   911,   920,   934,   933,   951,
     951,   952,   952,   952,   954,   960,   971,   970,  1010,  1010,
    1011,  1011,  1011,  1011,  1011,  1013,  1019,  1025,  1031,  1046,
    1047,  1047,  1049,  1049,  1050,  1052,  1062,  1062,  1075,  1076,
    1078,  1078,  1079,  1079,  1081,  1089,  1092,  1098,  1097,  1103,
    1107,  1111,  1115,  1119,  1123,  1127,  1131,  1142,  1141,  1188,
    1188,  1189,  1190,  1191,  1192,  1193,  1194,  1195,  1196,  1197,
    1198,  1199,  1201,  1207,  1213,  1219,  1225,  1236,  1242,  1253,
    1259,  1266,  1265,  1271,  1271,  1272,  1276,  1280,  1284,  1288,
    1292,  1296,  1300,  1304,  1308,  1312,  1316,  1320,  1324,  1328,
    1332,  1336,  1340,  1344,  1348,  1352,  1356,  1360,  1364,  1368,
    1372,  1376,  1380,  1391,  1390,  1407,  1407,  1408,  1409,  1410,
    1411,  1412,  1413,  1414,  1415,  1416,  1417,  1418,  1419,  1421,
    1427,  1433,  1439,  1445,  1451,  1457,  1463,  1471,  1477,  1483,
    1493,  1492,  1499,  1498,  1503,  1503,  1504,  1508,  1512,  1516,
    1522,  1522,  1523,  1523,  1523,  1523,  1523,  1525,  1525,  1527,
    1527,  1529,  1533,  1539,  1545,  1556,  1555,  1611,  1611,  1612,
    1613,  1614,  1615,  1616,  1617,  1618,  1620,  1626,  1632,  1638,
    1650,  1649,  1655,  1655,  1657,  1661,  1665,  1669,  1673,  1677,
    1681,  1685,  1689,  1695,  1710,  1709,  1732,  1732,  1733,  1733,
    1733,  1733,  1735,  1741,  1747,  1757,  1759,  1759,  1760,  1760,
    1762,  1775,  1774,  1791,  1791,  1792,  1792,  1792,  1792,  1794,
    1803,  1825,  1824,  1830,  1830,  1831,  1835,  1839,  1843,  1847,
    1851,  1855,  1859,  1863,  1867,  1871,  1882,  1881,  1898,  1898,
    1899,  1899,  1899,  1901,  1911,  1910,  1916,  1916,  1917,  1921,
    1925,  1929,  1933,  1937,  1941,  1945,  1949,  1953,  1964,  1963,
    2011,  2011,  2012,  2013,  2014,  2015,  2016,  2017,  2018,  2019,
    2020,  2021,  2022,  2023,  2024,  2025,  2026,  2027,  2029,  2035,
    2041,  2047,  2053,  2059,  2067,  2075,  2081,  2087,  2091,  2098,
    2097,  2103,  2103,  2104,  2108,  2114,  2125,  2131,  2137,  2148,
    2147,  2172,  2172,  2173,  2173,  2173,  2175,  2195,  2206,  2205,
    2228,  2228,  2229,  2229,  2229,  2231,  2237,  2247,  2249,  2249,
    2250,  2250,  2252,  2266,  2265,  2284,  2284,  2285,  2285,  2285,
    2287,  2293,  2303,  2305,  2305,  2306,  2307,  2308,  2309,  2310,
    2311,  2312,  2313,  2314,  2315,  2316,  2317,  2318,  2319,  2320,
    2321,  2322,  2323,  2324,  2325,  2326,  2327,  2328,  2329,  2330,
    2331,  2332,  2333,  2334,  2335,  2336,  2337,  2338,  2339,  2340,
    2341,  2342,  2343,  2344,  2345,  2348,  2353,  2358,  2363,  2368,
    2373,  2378,  2383,  2388,  2393,  2398,  2403,  2408,  2416,  2421,
    2426,  2431,  2436,  2441,  2446,  2451,  2456,  2461,  2466,  2471,
    2476,  2481,  2486,  2491,  2496,  2501,  2506,  2511,  2520,  2525,
    2530,  2535,  2540,  2545,  2569,  2571,  2571,  2572,  2573,  2574,
    2575,  2576,  2577,  2578,  2580,  2592,  2600,  2608,  2616,  2626,
    2640,  2642,  2642,  2643,  2644,  2645,  2646,  2647,  2648,  2649,
    2650,  2651,  2652,  2653,  2654,  2655,  2656,  2657,  2658,  2659,
    2660,  2661,  2663,  2668,  2673,  2678,  2683,  2688,  2693,  2698,
    2703,  2708,  2713,  2718,  2723,  2741,  2749,  2754,  2759,  2764,
    2772,  2774,  2774,  2775,  2776,  2777,  2778,  2779,  2780,  2781,
    2782,  2783,  2785,  2791,  2797,  2806,  2812,  2818,  2824,  2833
};
#endif

/** Accessing symbol of state STATE.  */
#define YY_ACCESSING_SYMBOL(State) YY_CAST (yysymbol_kind_t, yystos[State])

#if 1
/* The user-facing name of the symbol whose (internal) number is
   YYSYMBOL.  No bounds checking.  */
static const char *yysymbol_name (yysymbol_kind_t yysymbol) YY_ATTRIBUTE_UNUSED;

/* YYTNAME[SYMBOL-NUM] -- String name of the symbol SYMBOL-NUM.
   First, the terminals, then, starting at YYNTOKENS, nonterminals.  */
static const char *const yytname[] =
{
  "\"end of file\"", "error", "\"invalid token\"", "ACCEPT_PASSWORD",
  "ADMIN", "AFTYPE", "ANTI_SPAM_EXIT_MESSAGE_TIME", "AUTOCONN",
  "AUTOCONNECT", "AWAY_COUNT", "AWAY_TIME", "BYPASS", "BYTES", "KBYTES",
  "KIBYTES", "MBYTES", "MIBYTES", "GBYTES", "GIBYTES", "CALLER_ID_WAIT",
  "CAN_FLOOD", "CHANNEL", "CIDR_BITLEN_IPV4", "CIDR_BITLEN_IPV6",
  "CIDR_LEN_IPV4", "CIDR_LEN_IPV6", "CLASS", "CLIENT", "CLOAK", "CLOSE",
  "CONNECT", "DEFER", "DENY", "DESCRIPTION", "DIE", "DISABLE_DNS",
  "DISABLE_IDENT", "DISABLE_FAKE_CHANNELS", "DISABLE_REMOTE_COMMANDS",
  "DLINE_MIN_CIDR", "DLINE_MIN_CIDR6", "EMAIL", "ENABLED", "ENCRYPTED",
  "EXCEED_LIMIT", "EXEMPT", "FLATTEN_LINKS", "FLATTEN_LINKS_DELAY",
  "FLATTEN_LINKS_FILE", "GECOS", "GENERAL", "HIDDEN", "HIDDEN_NAME",
  "HIDE_SERVERS", "HIDE_SERVICES", "HOST", "HUB", "HUB_MASK",
  "INPUT_FLOOD", "INVISIBLE_ON_CONNECT", "INVITE_CLIENT_COUNT",
  "INVITE_CLIENT_TIME", "INVITE_DELAY_CHANNEL", "INVITE_EXPIRE_TIME", "IP",
  "IRCD_AUTH", "IRCD_FLAGS", "IRCD_SID", "JOIN", "JOIN_FLOOD_COUNT",
  "JOIN_FLOOD_TIME", "JOIN_PART_SPAM_COUNT", "JOIN_PART_SPAM_TIME", "KILL",
  "KILL_CHASE_TIME_LIMIT", "KLINE", "KLINE_EXEMPT", "KLINE_MIN_CIDR",
  "KLINE_MIN_CIDR6", "KNOCK_CLIENT_COUNT", "KNOCK_CLIENT_TIME",
  "KNOCK_DELAY_CHANNEL", "LEAF_MASK", "LISTEN", "LOADMODULE", "MASK",
  "MASS", "MAX_ACCEPT", "MAX_AWAY_LENGTH", "MAX_BANS", "MAX_BANS_LARGE",
  "MAX_CHANNELS", "MAX_CLIENTS", "MAX_INVITES", "MAX_KICK_LENGTH",
  "MAX_MONITOR", "MAX_NICK_CHANGES", "MAX_NICK_LENGTH", "MAX_NICK_TIME",
  "MAX_NUMBER", "MAX_TARGETS", "MAX_TOPIC_LENGTH", "MESSAGE",
  "MESSAGE_FLOOD_COUNT", "MESSAGE_FLOOD_TIME", "MIN_NONWILDCARD",
  "MIN_NONWILDCARD_SIMPLE", "MODULE", "MODULE_BASE_PATH", "MOTD",
  "MOTD_FILE", "NAME", "NEED_IDENT", "NEED_PASSWORD",
  "NETWORK_DESCRIPTION", "NETWORK_NAME", "NICK", "NO_TILDE", "NUM_BITS",
  "NUMBER_PER_CIDR", "NUMBER_PER_IP_GLOBAL", "NUMBER_PER_IP_LOCAL",
  "OPER_UMODES", "OPERATOR", "OPERS_BYPASS_CALLERID", "PACE_WAIT",
  "PACE_WAIT_SIMPLE", "PASSWORD", "PING_COOKIE", "PING_TIME", "PORT",
  "REASON", "REGISTRATION_TIMEOUT", "REHASH", "REMOTE", "REMOTEBAN",
  "REQUIRED", "RESIDENT", "RESV", "RESV_EXEMPT", "RETRY_DELAY",
  "SASL_SERVICE", "SECRET", "SECONDS", "MINUTES", "HOURS", "DAYS", "WEEKS",
  "SEND_PASSWORD", "SENDQ", "SERVERHIDE", "SERVERINFO", "SHORT_MOTD",
  "SPECIALS_IN_IDENT", "SPOOF", "SQUIT", "STATS_E_DISABLED",
  "STATS_U_OPER_ONLY", "SUFFIX", "T_ALL", "T_BIND", "T_COMMAND",
  "T_CLUSTER", "T_DEBUG", "T_DLINE", "T_FILE", "T_GLOBOPS", "T_IPV4",
  "T_IPV6", "T_LOCOPS", "T_LOG", "T_PREPEND", "T_PSEUDO", "T_RECVQ",
  "T_RESTART", "T_SERVER", "T_SERVICE", "T_SHARED", "T_SIZE", "T_TARGET",
  "T_TLS", "T_UMODES", "T_UNDLINE", "T_UNLIMITED", "T_UNRESV", "T_UNXLINE",
  "T_WEBIRC", "TBOOL", "THROTTLE_COUNT", "THROTTLE_TIME", "TIMEOUT",
  "TLS_CERTIFICATE_FILE", "TLS_CERTIFICATE_FINGERPRINT",
  "TLS_PRIVATE_KEY_FILE", "TLS_CONNECTION_REQUIRED", "TS_MAX_DELTA",
  "TS_WARN_DELTA", "TWODOTS", "TYPE", "UNKLINE", "USE_LOGGING", "USER",
  "WARN_NO_CONNECT_BLOCK", "WHOIS", "WHOWAS_HISTORY_LENGTH", "XLINE",
  "XLINE_EXEMPT", "QSTRING", "DECIMAL", "NUMBER", "';'", "'}'", "'='",
  "':'", "','", "'{'", "$accept", "conf", "conf_item", "unsigned_number",
  "uint32_number", "size_number", "unsigned_timespec", "uint32_timespec",
  "uintmax_timespec", "time_components", "time_component", "time_unit",
  "unsigned_sizespec", "size_components", "size_component", "size_unit",
  "port_number", "module_base_path_entry", "loadmodule_entry",
  "module_string", "module_attributes", "module_attributes_items",
  "module_attributes_item", "serverinfo_entry", "serverinfo_items",
  "serverinfo_item", "serverinfo_tls_certificate_file",
  "serverinfo_tls_private_key_file", "serverinfo_name", "serverinfo_sid",
  "serverinfo_description", "serverinfo_network_name",
  "serverinfo_network_description", "serverinfo_autoconnect",
  "serverinfo_max_clients", "serverinfo_max_nick_length",
  "serverinfo_motd_file", "serverinfo_hub", "admin_entry", "admin_items",
  "admin_item", "admin_name", "admin_email", "admin_description",
  "motd_entry", "$@1", "motd_items", "motd_item", "motd_mask", "motd_file",
  "pseudo_entry", "$@2", "pseudo_items", "pseudo_item", "pseudo_command",
  "pseudo_name", "pseudo_prepend", "pseudo_target", "logging_entry",
  "logging_items", "logging_item", "logging_use_logging",
  "logging_file_entry", "$@3", "logging_file_items", "logging_file_item",
  "logging_file_name", "logging_file_size", "logging_file_type", "$@4",
  "logging_file_type_item", "oper_entry", "$@5", "oper_items", "oper_item",
  "oper_name", "oper_user", "oper_password", "oper_whois",
  "oper_encrypted", "oper_tls_certificate_fingerprint",
  "oper_tls_connection_required", "oper_class", "oper_umodes",
  "oper_flags", "$@6", "oper_flags_items", "oper_flags_item",
  "class_entry", "$@7", "class_items", "class_item", "class_name",
  "class_ping_time", "class_number_per_ip_local",
  "class_number_per_ip_global", "class_max_channels", "class_max_number",
  "class_sendq", "class_recvq", "class_cidr_bitlen_ipv4",
  "class_cidr_bitlen_ipv6", "class_number_per_cidr", "listen_entry", "$@8",
  "listen_flags", "$@9", "listen_flags_items", "listen_flags_item",
  "listen_items", "listen_item", "listen_port", "$@10", "port_items",
  "port_item", "listen_address", "listen_host", "auth_entry", "$@11",
  "auth_items", "auth_item", "auth_user", "auth_passwd", "auth_class",
  "auth_encrypted", "auth_flags", "$@12", "auth_flags_items",
  "auth_flags_item", "auth_spoof", "resv_entry", "$@13", "resv_items",
  "resv_item", "resv_mask", "resv_reason", "resv_exempt", "service_entry",
  "service_items", "service_item", "service_name", "shared_entry", "$@14",
  "shared_items", "shared_item", "shared_name", "shared_user",
  "shared_type", "$@15", "shared_types", "shared_type_item",
  "cluster_entry", "$@16", "cluster_items", "cluster_item", "cluster_name",
  "cluster_type", "$@17", "cluster_types", "cluster_type_item",
  "connect_entry", "$@18", "connect_items", "connect_item", "connect_name",
  "connect_host", "connect_timeout", "connect_retry_delay", "connect_bind",
  "connect_send_password", "connect_accept_password",
  "connect_tls_certificate_fingerprint", "connect_port", "connect_aftype",
  "connect_flags", "$@19", "connect_flags_items", "connect_flags_item",
  "connect_encrypted", "connect_hub_mask", "connect_leaf_mask",
  "connect_class", "kill_entry", "$@20", "kill_items", "kill_item",
  "kill_user", "kill_reason", "deny_entry", "$@21", "deny_items",
  "deny_item", "deny_ip", "deny_reason", "exempt_entry", "exempt_items",
  "exempt_item", "exempt_ip", "gecos_entry", "$@22", "gecos_items",
  "gecos_item", "gecos_name", "gecos_reason", "general_entry",
  "general_items", "general_item", "general_away_count",
  "general_away_time", "general_max_monitor",
  "general_whowas_history_length", "general_dline_min_cidr",
  "general_dline_min_cidr6", "general_kline_min_cidr",
  "general_kline_min_cidr6", "general_kill_chase_time_limit",
  "general_max_nick_time", "general_max_nick_changes",
  "general_max_accept", "general_max_away_length",
  "general_anti_spam_exit_message_time", "general_ts_warn_delta",
  "general_ts_max_delta", "general_invisible_on_connect",
  "general_warn_no_connect_block", "general_stats_e_disabled",
  "general_stats_u_oper_only", "general_pace_wait",
  "general_caller_id_wait", "general_opers_bypass_callerid",
  "general_pace_wait_simple", "general_short_motd",
  "general_specials_in_ident", "general_max_targets",
  "general_ping_cookie", "general_disable_ident", "general_disable_dns",
  "general_throttle_count", "general_throttle_time", "general_oper_umodes",
  "general_min_nonwildcard", "general_min_nonwildcard_simple",
  "general_message_flood_count", "general_message_flood_time",
  "general_registration_timeout", "general_sasl_service", "cloak_entry",
  "cloak_items", "cloak_item", "cloak_enabled", "cloak_cidr_len_ipv4",
  "cloak_cidr_len_ipv6", "cloak_num_bits", "cloak_secret", "cloak_suffix",
  "channel_entry", "channel_items", "channel_item",
  "channel_disable_fake_channels", "channel_invite_client_count",
  "channel_invite_client_time", "channel_invite_delay_channel",
  "channel_invite_expire_time", "channel_knock_client_count",
  "channel_knock_client_time", "channel_knock_delay_channel",
  "channel_max_channels", "channel_max_invites", "channel_max_bans",
  "channel_max_bans_large", "channel_max_kick_length",
  "channel_max_topic_length", "channel_join_flood_count",
  "channel_join_flood_time", "channel_join_part_spam_count",
  "channel_join_part_spam_time", "serverhide_entry", "serverhide_items",
  "serverhide_item", "serverhide_flatten_links",
  "serverhide_flatten_links_delay", "serverhide_flatten_links_file",
  "serverhide_disable_remote_commands", "serverhide_hide_servers",
  "serverhide_hide_services", "serverhide_hidden_name",
  "serverhide_hidden", YY_NULLPTR
};

static const char *
yysymbol_name (yysymbol_kind_t yysymbol)
{
  return yytname[yysymbol];
}
#endif

#define YYPACT_NINF (-653)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-137)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
    -653,   598,  -653,  -157,  -194,  -183,  -653,  -168,  -653,  -653,
    -147,  -653,  -142,  -653,  -653,  -653,  -178,  -136,  -653,  -653,
    -653,  -137,  -123,  -653,  -106,  -653,   -90,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,    19,   754,   -84,   479,   -74,
     -67,    16,   -63,   353,   -53,   -45,   -28,  -653,  -172,  -178,
     -12,    -9,    43,   651,   372,    49,    15,    51,   110,    54,
      35,   -92,    39,    44,     5,  -653,  -653,  -653,  -653,  -653,
      67,    71,   106,   107,   115,   118,   121,   124,   125,   129,
     131,   134,   136,   137,   153,   154,   158,   163,    95,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,   589,  -653,
     165,   166,   167,   173,   175,   179,    76,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,   525,    11,  -653,   184,    29,  -653,
    -653,   170,  -653,   186,   187,   189,   192,   195,   197,   198,
     201,   202,   206,   207,   209,   210,   214,   217,   220,   221,
     226,   232,   235,   242,   243,   248,   250,   251,   253,   254,
     256,   258,   261,   264,   276,   278,   285,   286,   288,   289,
     290,   296,   172,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,   368,   122,   331,   -51,   174,   193,    14,
     380,    12,  -653,   299,   300,   301,   304,   305,   306,   308,
     311,    18,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,   314,   315,   317,   319,   320,   321,   322,   325,   326,
     327,   338,   340,   342,   224,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,   109,   346,
     347,    62,  -653,  -653,  -653,   271,   313,  -653,   352,    25,
    -653,  -653,    87,  -653,   265,   318,   359,   357,  -653,   383,
     362,  -118,  -118,  -118,   364,  -118,   364,  -118,   362,  -118,
    -118,   362,   362,   362,   362,   366,   366,   367,  -653,   369,
     373,   374,   376,   377,   381,   382,   384,   388,   392,   394,
     396,   191,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,   362,   362,   389,   366,   371,   403,
     385,  -653,   404,   401,   405,   410,   413,   415,   419,  -653,
     420,   421,   422,   426,   427,   429,   430,   432,   260,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,   433,   434,    30,  -653,
    -653,  -653,   408,   406,  -653,  -653,   438,   445,    88,  -653,
    -653,  -653,  -118,   362,  -118,  -118,   397,   448,   362,   362,
     471,  -118,   362,   362,   362,   366,   362,   362,  -118,   366,
     364,  -118,   362,   362,   453,   474,  -118,  -118,   475,  -118,
     457,   487,   362,   488,   489,   362,  -118,  -118,  -118,   490,
     362,   456,  -653,   462,   466,   467,  -653,   480,   483,   484,
      41,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,   499,
     500,    73,  -653,  -653,  -653,   476,   501,   504,  -653,   508,
    -653,    60,  -653,  -653,  -653,  -653,  -653,  -653,   168,  -653,
    -653,  -653,   477,   517,   518,    32,  -653,  -653,  -653,   481,
     520,   521,  -653,   522,   527,   529,   531,   532,   535,   539,
      36,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,   491,   540,   541,   542,    13,  -653,  -653,  -653,
    -653,   550,   555,  -118,   549,   570,   551,   572,   574,   554,
    -653,  -653,   582,   564,   586,   569,   364,   366,   571,   575,
     576,   577,   578,   580,   579,  -653,   584,   567,  -653,   133,
    -653,  -653,  -653,  -653,   594,   585,  -653,   573,   587,   588,
     590,   591,   592,    22,  -653,  -653,  -653,  -653,  -653,   599,
     595,  -653,   600,   596,  -653,   597,    94,  -653,  -653,  -653,
    -653,   601,   602,   609,  -653,   610,  -653,   611,   400,   400,
     612,   -95,  -653,   617,   618,  -653,   619,   620,  -653,   621,
     622,   626,   627,   628,   629,   630,   631,   632,  -653,   636,
     639,  -653,  -653,   362,   362,   362,   362,   643,   362,   362,
     362,  -118,     1,     1,   641,  -653,   642,   644,   646,   647,
     648,   649,  -653,  -653,   653,   141,   654,   614,   655,   656,
     606,   657,   658,   659,  -118,   660,   662,  -118,   663,   661,
    -653,   665,   666,   664,  -653,   667,  -653,   668,   669,   670,
    -653,   671,   672,   673,   674,   675,   676,   677,   678,   679,
     680,   681,   682,   683,   684,   685,   686,   687,   688,   689,
     690,   691,   692,   693,   694,   695,   696,   697,   698,   699,
     700,   701,   702,   703,   704,   705,   706,   707,   708,   709,
    -653,  -653,   713,   734,   711,   715,   717,   718,   716,  -653,
     720,   721,   719,  -653,  -653,   723,   724,   722,   659,   725,
    -653,   -51,  -653,   726,   729,   727,  -653,  -653,   731,   745,
     728,   732,   735,   736,   737,   758,   739,   740,   738,  -653,
    -653,   742,   743,   744,   746,  -653,   747,   748,   749,   750,
     751,   752,   753,   755,  -653,   756,   757,   759,   760,   761,
     762,   763,   764,   765,   766,   767,   768,  -653,  -653,   772,
     741,   770,  -653,   771,  -653,   247,  -653,   775,   776,   777,
     778,   779,  -653,   780,  -653,  -653,   781,   774,   784,   782,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,   400,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,   783,   785,   786,   787,   788,   789,   790,   791,   792,
    -653,   710,   710,   793,    46,  -653,   794,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,   795,   796,   797,   798,   799,   800,
     801,    20,   802,   803,  -653,   804,   805,   806,   807,   808,
     809,  -653,   810,   811,  -653,  -653,   812,   813,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,   814,   815,
     423,   816,   817,   818,  -653,   819,   820,  -653,   821,   822,
     262,   836,   652,  -653,  -653,  -653,   824,   825,  -653,   826,
     827,   485,   828,   829,   830,   831,   832,   833,   834,  -653,
     835,   837,   838,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,   839,   608,  -653,  -653,   840,   841,
     842,  -653,    24,  -653,  -653,  -653,  -653,   845,   846,   847,
     848,  -653,  -653,   849,   581,   850,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,   710,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -192,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -186,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -171,  -653,   659,   659,
     851,  -653,  -653,  -653,  -653,  -653,   583,  -653,   640,  -653,
     852,   853,  -653,   854,  -653,   855,   856,  -653,  -653,   857,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -170,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -155,  -653,  -653,   844,  -174,   859,   862,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -127,  -653,  -653,  -653,
      20,  -653,   423,  -653,   262,  -653,  -653,  -653,   883,   860,
     908,   918,   712,   924,   929,   930,  -653,   485,  -653,   608,
     863,   864,   865,   530,  -653,  -653,   581,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,   866,  -653,  -653
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int16 yydefact[] =
{
       2,     0,     1,     0,     0,     0,   213,     0,   358,   408,
       0,   423,     0,   265,   399,   240,     0,     0,   107,   157,
     294,     0,     0,   336,     0,   116,     0,   311,     3,     4,
       5,    14,     6,    26,    27,     7,     8,    11,    12,    13,
      16,    17,    18,    19,    20,    21,    22,    23,    25,    24,
      10,     9,    15,    28,    29,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,    62,    63,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,    99,   100,   102,   101,   551,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   532,
     550,   535,   536,   537,   538,   539,   540,   541,   542,   543,
     533,   534,   544,   545,   546,   547,   548,   549,     0,   523,
       0,     0,     0,     0,     0,     0,     0,   516,   517,   518,
     519,   520,   521,   522,     0,     0,   421,     0,     0,   419,
     420,     0,   474,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   434,   435,   436,   471,   440,   466,   467,
     468,   469,   444,   437,   438,   439,   453,   441,   442,   443,
     445,   446,   470,   448,   449,   455,   456,   450,   451,   447,
     452,   463,   464,   465,   461,   462,   454,   459,   460,   457,
     458,   472,   473,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   581,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   572,   573,   574,   575,   576,   577,   578,   580,
     579,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,    71,    83,    81,    72,    82,
      75,    76,    77,    74,    78,    79,    80,    73,     0,     0,
       0,     0,   131,   132,   133,     0,     0,   309,     0,     0,
     307,   308,     0,   103,     0,     0,     0,     0,    98,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   531,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   216,   217,   220,   222,   223,   224,   225,   226,
     227,   218,   219,   221,     0,     0,     0,     0,     0,     0,
       0,   515,     0,     0,     0,     0,     0,     0,     0,   389,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   361,
     362,   363,   364,   365,   366,   367,   368,   369,   371,   370,
     372,   376,   373,   374,   375,   414,     0,     0,     0,   411,
     412,   413,     0,     0,   418,   429,     0,     0,     0,   426,
     427,   428,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   433,     0,     0,     0,   280,     0,     0,     0,
       0,   268,   269,   270,   271,   274,   272,   273,   405,     0,
       0,     0,   402,   403,   404,     0,     0,     0,   242,     0,
     253,     0,   251,   252,   254,   255,    68,    67,    64,    66,
      61,    60,     0,     0,     0,     0,   110,   111,   112,     0,
       0,     0,   181,     0,     0,     0,     0,     0,     0,     0,
       0,   160,   161,   162,   163,   164,   167,   168,   169,   166,
     165,   170,     0,     0,     0,     0,     0,   297,   298,   299,
     300,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     571,    84,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,    70,     0,     0,   344,     0,
     339,   340,   341,   134,     0,     0,   130,     0,     0,     0,
       0,     0,     0,     0,   119,   120,   122,   121,   123,     0,
       0,   306,     0,     0,   321,     0,     0,   314,   315,   316,
     317,     0,     0,     0,    97,     0,    30,     0,     0,    35,
       0,    36,    37,     0,     0,    31,     0,     0,    34,     0,
       0,     0,     0,     0,     0,     0,     0,     0,    32,     0,
       0,   530,   228,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   215,     0,     0,     0,     0,
       0,     0,   514,   377,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     360,     0,     0,     0,   410,     0,   417,     0,     0,     0,
     425,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     432,   275,     0,     0,     0,     0,     0,     0,     0,   267,
       0,     0,     0,   401,   256,     0,     0,     0,     0,     0,
     250,     0,   113,     0,     0,     0,   109,   171,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   159,
     301,     0,     0,     0,     0,   296,     0,     0,     0,     0,
       0,     0,     0,     0,   570,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,    69,   342,     0,
       0,     0,   338,     0,   129,     0,   124,     0,     0,     0,
       0,     0,   118,     0,   305,   318,     0,     0,     0,     0,
     313,   106,   105,   104,   552,   553,    41,    42,    43,    44,
      45,    40,    39,   554,     0,    38,   555,   556,   566,   567,
     568,   569,   557,   558,   559,   562,   563,   560,   561,   564,
     565,     0,     0,     0,     0,     0,     0,     0,     0,     0,
      33,     0,    46,     0,    47,    48,     0,   214,   525,   526,
     524,   527,   528,   529,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,    59,     0,     0,     0,     0,     0,
       0,   359,     0,     0,   409,   422,     0,     0,   424,   488,
     475,   476,   496,   504,   503,   479,   480,   491,   483,   481,
     482,   486,   487,   477,   485,   484,   501,   510,   511,   508,
     509,   507,   497,   495,   498,   502,   512,   513,   499,   500,
     493,   494,   505,   506,   490,   489,   492,   478,     0,     0,
       0,     0,     0,     0,   266,     0,     0,   400,     0,     0,
       0,   261,   257,   260,   241,    65,     0,     0,   108,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   158,
       0,     0,     0,   295,   585,   582,   583,   584,   589,   588,
     586,   587,    92,    89,    96,    88,    93,    94,    95,    87,
      91,    90,    85,    86,     0,     0,   337,   135,     0,     0,
       0,   147,     0,   139,   140,   142,   141,     0,     0,     0,
       0,   117,   310,     0,     0,     0,   312,   237,   238,   233,
     234,   229,   239,   232,   231,   230,    52,    53,    54,    55,
      56,    57,    58,    51,    50,   235,     0,    49,   236,   384,
     387,   388,   398,   395,   379,   396,   393,   394,     0,   392,
     397,   378,   386,   381,   383,   382,   380,   385,   415,   416,
     430,   431,   278,   279,   288,   284,   285,   287,   292,   289,
     290,   291,   286,     0,   283,   277,   293,   276,   407,   406,
     264,   263,   248,   249,   247,   246,     0,   245,     0,     0,
       0,   114,   115,   179,   176,   201,     0,   210,   188,   197,
       0,   186,   191,     0,   205,     0,   200,   204,   208,   190,
     193,   202,   203,   198,   194,   209,   196,   192,   195,     0,
     184,   172,   174,   180,   177,   178,   173,   175,   304,   302,
     303,   343,   348,   354,   357,   350,   356,   351,   355,   353,
     349,   352,     0,   347,   143,     0,     0,     0,     0,   138,
     126,   125,   127,   128,   319,   325,   331,   332,   335,   327,
     334,   328,   333,   330,   326,   329,     0,   324,   320,   390,
       0,   281,     0,   243,     0,   262,   259,   258,     0,     0,
       0,     0,     0,     0,     0,     0,   182,     0,   345,     0,
       0,     0,     0,     0,   137,   322,     0,   391,   282,   244,
     212,   187,   207,   185,   211,   206,   199,   189,   183,   346,
     144,   146,   145,   155,   154,   150,   152,   156,   153,   149,
     151,     0,   323,   148
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -653,  -653,  -653,  -273,  -308,  -321,  -653,  -310,  -309,  -653,
     277,   281,  -633,  -653,   108,   -42,  -652,  -653,  -653,   885,
    -653,  -653,   233,  -653,  -653,   823,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
     871,  -653,  -653,  -653,  -653,  -653,  -653,   473,  -653,  -653,
    -653,  -653,  -653,   414,  -653,  -653,  -653,  -653,  -653,  -653,
     843,  -653,  -653,  -653,  -653,    96,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,   593,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,   -88,  -653,  -653,
    -653,   769,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,   -77,  -653,
     603,  -653,  -653,  -653,    17,  -653,  -653,  -653,  -653,  -653,
     623,  -653,  -653,  -653,  -653,  -653,  -653,  -653,   -72,  -653,
    -653,  -653,  -653,   556,  -653,  -653,  -653,  -653,  -653,   858,
    -653,  -653,  -653,  -653,   495,  -653,  -653,  -653,  -653,  -653,
     -91,  -653,  -653,  -653,   528,  -653,  -653,  -653,  -653,   -81,
    -653,  -653,  -653,   714,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,   -61,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,   624,  -653,  -653,  -653,  -653,
    -653,   730,  -653,  -653,  -653,  -653,   942,  -653,  -653,  -653,
    -653,   733,  -653,  -653,  -653,  -653,   899,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,   957,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,   986,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,   861,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
       0,     1,    28,   597,   606,   619,   839,   607,   608,   601,
     602,   812,   843,   844,   845,  1014,   931,    29,    30,    68,
     237,   488,   489,    31,   274,   275,   276,   277,   278,   279,
     280,   281,   282,   283,   284,   285,   286,   287,    32,    84,
      85,    86,    87,    88,    33,    70,   495,   496,   497,   498,
      34,    77,   573,   574,   575,   576,   577,   578,    35,   291,
     292,   293,   294,   295,   982,   983,   984,   985,   986,  1127,
    1201,    36,    71,   510,   511,   512,   513,   514,   515,   516,
     517,   518,   519,   520,   521,   740,  1099,  1100,    37,    57,
     341,   342,   343,   344,   345,   346,   347,   348,   349,   350,
     351,   352,   353,    38,    66,   480,   727,  1066,  1067,   481,
     482,   483,  1070,   932,   933,   484,   485,    39,    64,   460,
     461,   462,   463,   464,   465,   466,   714,  1053,  1054,   467,
      40,    72,   526,   527,   528,   529,   530,    41,   299,   300,
     301,    42,    79,   586,   587,   588,   589,   590,   797,  1146,
    1147,    43,    75,   559,   560,   561,   562,   780,  1122,  1123,
      44,    59,   378,   379,   380,   381,   382,   383,   384,   385,
     386,   387,   388,   389,   390,   650,  1028,  1029,   391,   392,
     393,   394,    45,    65,   471,   472,   473,   474,    46,    60,
     398,   399,   400,   401,    47,   148,   149,   150,    48,    62,
     408,   409,   410,   411,    49,   192,   193,   194,   195,   196,
     197,   198,   199,   200,   201,   202,   203,   204,   205,   206,
     207,   208,   209,   210,   211,   212,   213,   214,   215,   216,
     217,   218,   219,   220,   221,   222,   223,   224,   225,   226,
     227,   228,   229,   230,   231,   232,    50,   136,   137,   138,
     139,   140,   141,   142,   143,    51,   108,   109,   110,   111,
     112,   113,   114,   115,   116,   117,   118,   119,   120,   121,
     122,   123,   124,   125,   126,   127,    52,   251,   252,   253,
     254,   255,   256,   257,   258,   259,   260
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
     846,   865,   600,   603,   604,   620,    80,   610,   609,  1171,
     612,   613,   395,   522,   522,   492,   289,   146,  1149,   242,
      80,    55,  1150,   568,  1151,   978,   297,  1026,  1152,    67,
     146,   395,    56,   492,   841,   842,   639,   499,    81,  1153,
    1166,   236,   453,  1154,  1167,   611,    82,    58,   614,   615,
     616,   617,    81,    53,    54,  1168,   243,   523,   523,  1169,
      82,   475,   500,   289,   244,   245,   246,   454,    61,   247,
     248,   249,   250,    63,   468,   396,    69,   129,    73,   501,
     147,   636,   637,  1175,   455,   486,   487,  1176,   582,   405,
     598,   599,    74,   147,   396,   582,    89,   524,   524,   493,
     130,   131,   502,   671,   684,   673,   674,   456,   688,    76,
     556,   297,   680,   598,   814,   476,    83,   493,   132,   687,
     304,   690,   689,   468,   477,    78,   478,   695,   696,   698,
      83,   128,    90,   569,   556,   979,   298,   705,   706,   707,
     672,   144,   397,   525,   525,   677,   678,   503,   145,   681,
     682,   683,   151,   685,   686,    91,    92,    93,    94,   691,
     692,   397,   233,   504,    95,    96,    97,    98,   457,   701,
     234,   405,   704,   152,    99,   100,   101,   709,   153,   494,
    -136,   154,   155,   570,   102,   103,   104,   235,   105,   106,
     479,   156,   329,   571,   133,   458,   107,   494,   583,   406,
    1027,   572,   980,   239,   469,   583,   240,   157,   158,   841,
     842,   159,   160,   330,   331,   290,   307,   505,   134,   407,
     557,   298,   981,   758,   754,   261,   770,  -136,   506,   539,
     507,   161,   262,   791,   135,  1128,   580,   508,   769,   509,
     403,   663,   459,   735,   557,   303,   162,   748,   978,   163,
     164,   305,   718,   469,   841,  1016,   306,   263,   241,   165,
     166,   362,   290,   363,   288,   364,   296,   167,   168,   302,
     169,   729,   170,   565,   470,   171,   172,   173,   174,   309,
     264,   406,   332,   310,   722,   584,   365,   360,   585,  1062,
     333,   265,   584,  1063,   175,   585,   176,   177,   178,   669,
     179,   407,   334,   366,   180,   799,   327,   558,   855,   856,
     335,   336,   337,   181,   568,   367,   266,   368,   311,   312,
     338,   267,   840,   470,   182,   183,   369,   313,   184,   185,
     314,   558,   475,   315,   268,   269,   316,   317,   270,   271,
     339,   318,   370,   319,   781,   866,   320,   869,   321,   322,
     831,   832,   833,   834,   152,   836,   837,   838,   979,   153,
     186,   187,   154,   155,   340,   323,   324,   188,   189,   453,
     325,   371,   156,   261,   190,   326,   191,   354,   355,   356,
     262,   499,   731,   451,   490,   357,   476,   358,   157,   158,
     372,   359,   159,   160,   454,   477,   402,   478,   412,   413,
     373,   414,   634,   491,   415,   263,   500,   416,   374,   417,
     418,   455,   161,   419,   420,   272,  1155,   273,   421,   422,
     375,   423,   424,   501,   569,   980,   425,   162,   264,   426,
     163,   164,   427,   428,   456,   554,   567,  1064,   429,   265,
     165,   166,  1065,  1044,   430,   981,   502,   431,   167,   168,
     376,   169,   377,   170,   432,   433,   171,   172,   173,   174,
     434,   479,   435,   436,   266,   437,   438,  1045,   439,   267,
     440,   659,   591,   441,   570,   175,   442,   176,   177,   178,
     129,   179,   268,   269,   571,   180,   270,   271,   443,  1075,
     444,   503,   572,  1172,   181,   457,  1076,   445,   446,  1046,
     447,   448,   449,   130,   131,   182,   183,   504,   450,   184,
     185,   531,   532,   533,  1077,  1078,   534,   535,   536,  1079,
     537,   132,   458,   538,   541,   592,   362,   542,   363,   543,
     364,   544,   545,   546,   547,  1047,  1048,   548,   549,   550,
    1049,   186,   187,   806,   807,   808,   809,   810,   188,   189,
     551,   365,   552,  1080,   553,   190,   563,   191,  1081,   564,
    1082,   505,  1050,   272,   579,   273,   593,   594,   366,   459,
     595,   596,   506,   605,   507,   618,   638,   621,   640,   622,
     367,   508,   368,   509,   675,   623,   624,  1083,   625,   626,
     329,   369,  1084,   627,   628,   642,   629,   133,     2,     3,
     630,  1085,     4,  1193,   631,  1194,   632,   370,   633,  1051,
     641,   330,   331,   644,   643,   665,   666,   645,  1086,     5,
    1087,   134,   646,  1088,     6,   647,     7,   648,     8,  1052,
       9,   649,   651,   652,   653,   676,   371,   135,   654,   655,
    1089,   656,   657,    10,   658,   661,   662,    11,    12,  1090,
     667,  1091,   242,  1195,  1092,   372,  1135,   668,   679,  1093,
     693,   694,   697,    13,   699,   373,   710,  1094,  1196,  1095,
    1096,    14,   711,   374,   700,   702,   703,   708,   712,   713,
     332,    15,    16,  1112,  1097,   375,   724,   732,   333,   243,
    1098,   737,   715,  1197,  1198,   716,   717,   244,   245,   246,
     334,   750,   247,   248,   249,   250,    17,    18,   335,   336,
     337,   720,   721,   725,  1136,   376,   726,   377,   338,  1137,
     728,    19,  1006,  1007,  1008,  1009,  1010,  1011,  1012,   733,
     734,  1199,   738,   739,   741,  1200,    20,   756,   339,   742,
    1138,   743,   757,   744,   745,  1139,  1113,   746,    21,    22,
    1140,   747,   751,   752,   753,    89,   759,   760,   761,   762,
      23,   763,   340,  1141,   764,  1142,  1143,  1114,    24,   765,
      25,   766,  1115,   767,    26,    27,   768,  1116,   771,   779,
    1144,   783,   772,   773,   774,   775,  1145,   776,   785,   777,
    1117,    90,  1118,  1119,   778,   784,  1158,   786,  1184,  1013,
     787,   858,   788,   789,   790,   794,   793,  1120,   796,   798,
     795,   801,   802,  1121,    91,    92,    93,    94,   861,   803,
     804,   805,   813,    95,    96,    97,    98,   816,   817,   818,
     819,   820,   821,    99,   100,   101,   822,   823,   824,   825,
     826,   827,   828,   102,   103,   104,   829,   105,   106,   830,
     835,   847,   848,  1159,   849,   107,   850,   851,   852,   853,
     854,   857,   859,   860,   862,   863,  1069,   867,   864,   868,
     870,   871,   872,   873,   874,   876,   877,   875,   815,   811,
     878,   879,   880,   881,   882,   883,   884,   885,   886,   887,
     888,   889,   890,   891,   892,   893,   894,   895,   896,   897,
     898,   899,   900,   901,   902,   903,   904,   905,   906,   907,
     908,   909,   910,   911,   912,   913,   914,   915,   916,   917,
     918,   919,   921,   920,   922,   923,   924,   925,   926,   927,
     928,   929,   940,   936,   930,   934,   937,   938,   939,   942,
     941,  1180,   943,   944,   945,   946,   947,   948,   949,   950,
     951,   952,  1017,   975,   238,   308,   953,   954,   955,   956,
     957,   958,   959,   960,   935,   961,   962,   963,   736,   964,
     965,   966,   967,   968,   969,   970,   971,   972,   973,   974,
     976,   977,   987,   988,   989,   990,   994,   792,   993,   991,
     992,   995,   996,   997,  1181,   998,   999,  1000,  1001,  1002,
    1003,  1004,  1005,  1015,  1018,  1019,  1020,  1021,  1022,  1023,
    1024,  1025,  1030,  1031,  1032,  1033,  1034,  1035,  1036,  1037,
    1038,  1039,  1040,  1041,  1042,  1043,  1055,  1056,  1057,  1058,
    1059,  1060,  1061,  1068,  1071,  1072,  1073,  1074,  1101,  1102,
    1103,  1104,  1105,  1106,  1107,  1108,  1182,  1109,  1110,  1111,
    1124,  1170,  1183,  1125,  1126,  1130,  1131,  1132,  1133,  1134,
    1148,  1157,  1185,  1186,  1187,  1160,  1161,  1162,  1163,  1164,
    1165,  1173,  1174,  1190,  1191,  1192,  1203,  1179,  1129,  1188,
    1178,   800,   755,   719,   730,  1202,  1156,   782,  1189,  1177,
     404,   452,   660,   361,   328,   723,     0,   555,     0,     0,
       0,     0,     0,   749,     0,     0,     0,     0,     0,     0,
     635,     0,   540,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   664,     0,
       0,     0,     0,     0,   566,     0,     0,     0,     0,     0,
       0,   670,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   581
};

static const yytype_int16 yycheck[] =
{
     633,   653,   311,   312,   313,   326,     1,   317,   316,   183,
     319,   320,     1,     1,     1,     1,     1,     1,   210,     1,
       1,   215,   214,     1,   210,     1,     1,     7,   214,   207,
       1,     1,   215,     1,   208,   209,   357,     1,    33,   210,
     210,   213,     1,   214,   214,   318,    41,   215,   321,   322,
     323,   324,    33,   210,   211,   210,    38,    45,    45,   214,
      41,     1,    26,     1,    46,    47,    48,    26,   215,    51,
      52,    53,    54,   215,     1,    64,   212,     1,   215,    43,
      64,   354,   355,   210,    43,   136,   137,   214,     1,     1,
     208,   209,   215,    64,    64,     1,     1,    85,    85,    85,
      24,    25,    66,   412,   425,   414,   415,    66,   429,   215,
       1,     1,   421,   208,   209,    55,   111,    85,    42,   428,
     212,   431,   430,     1,    64,   215,    66,   436,   437,   439,
     111,   215,    37,   111,     1,   111,   111,   446,   447,   448,
     413,   215,   131,   131,   131,   418,   419,   111,   215,   422,
     423,   424,   215,   426,   427,    60,    61,    62,    63,   432,
     433,   131,   215,   127,    69,    70,    71,    72,   127,   442,
     215,     1,   445,     1,    79,    80,    81,   450,     6,   165,
     165,     9,    10,   161,    89,    90,    91,   215,    93,    94,
     130,    19,     1,   171,   118,   154,   101,   165,   111,   111,
     180,   179,   178,   215,   131,   111,   215,    35,    36,   208,
     209,    39,    40,    22,    23,   200,   211,   181,   142,   131,
     111,   111,   198,   533,   211,     1,   547,   165,   192,   211,
     194,    59,     8,   211,   158,   211,   211,   201,   546,   203,
     211,   211,   201,   211,   111,   210,    74,   211,     1,    77,
      78,   212,   211,   131,   208,   209,   212,    33,   215,    87,
      88,     1,   200,     3,   215,     5,   215,    95,    96,   215,
      98,   211,   100,   211,   201,   103,   104,   105,   106,   212,
      56,   111,    91,   212,   211,   198,    26,   211,   201,    27,
      99,    67,   198,    31,   122,   201,   124,   125,   126,   211,
     128,   131,   111,    43,   132,   211,   211,   198,   167,   168,
     119,   120,   121,   141,     1,    55,    92,    57,   212,   212,
     129,    97,   631,   201,   152,   153,    66,   212,   156,   157,
     212,   198,     1,   212,   110,   111,   212,   212,   114,   115,
     149,   212,    82,   212,   211,   654,   212,   657,   212,   212,
     623,   624,   625,   626,     1,   628,   629,   630,   111,     6,
     188,   189,     9,    10,   173,   212,   212,   195,   196,     1,
     212,   111,    19,     1,   202,   212,   204,   212,   212,   212,
       8,     1,   214,   211,   210,   212,    55,   212,    35,    36,
     130,   212,    39,    40,    26,    64,   212,    66,   212,   212,
     140,   212,   211,   210,   212,    33,    26,   212,   148,   212,
     212,    43,    59,   212,   212,   191,  1068,   193,   212,   212,
     160,   212,   212,    43,   111,   178,   212,    74,    56,   212,
      77,    78,   212,   212,    66,   211,   165,   175,   212,    67,
      87,    88,   180,    20,   212,   198,    66,   212,    95,    96,
     190,    98,   192,   100,   212,   212,   103,   104,   105,   106,
     212,   130,   212,   212,    92,   212,   212,    44,   212,    97,
     212,   211,   207,   212,   161,   122,   212,   124,   125,   126,
       1,   128,   110,   111,   171,   132,   114,   115,   212,     4,
     212,   111,   179,  1126,   141,   127,    11,   212,   212,    76,
     212,   212,   212,    24,    25,   152,   153,   127,   212,   156,
     157,   212,   212,   212,    29,    30,   212,   212,   212,    34,
     212,    42,   154,   212,   210,   207,     1,   212,     3,   212,
       5,   212,   212,   212,   212,   112,   113,   212,   212,   212,
     117,   188,   189,   143,   144,   145,   146,   147,   195,   196,
     212,    26,   212,    68,   212,   202,   210,   204,    73,   212,
      75,   181,   139,   191,   212,   193,   207,   210,    43,   201,
     187,   209,   192,   209,   194,   209,   187,   210,   207,   210,
      55,   201,    57,   203,   187,   212,   212,   102,   212,   212,
       1,    66,   107,   212,   212,   210,   212,   118,     0,     1,
     212,   116,     4,    73,   212,    75,   212,    82,   212,   186,
     207,    22,    23,   212,   210,   207,   210,   212,   133,    21,
     135,   142,   212,   138,    26,   212,    28,   212,    30,   206,
      32,   212,   212,   212,   212,   187,   111,   158,   212,   212,
     155,   212,   212,    45,   212,   212,   212,    49,    50,   164,
     212,   166,     1,   123,   169,   130,    75,   212,   187,   174,
     207,   187,   187,    65,   207,   140,   210,   182,   138,   184,
     185,    73,   210,   148,   187,   187,   187,   187,   212,   212,
      91,    83,    84,    75,   199,   160,   210,   210,    99,    38,
     205,   210,   212,   163,   164,   212,   212,    46,    47,    48,
     111,   210,    51,    52,    53,    54,   108,   109,   119,   120,
     121,   212,   212,   212,   133,   190,   212,   192,   129,   138,
     212,   123,    12,    13,    14,    15,    16,    17,    18,   212,
     212,   201,   212,   212,   212,   205,   138,   187,   149,   212,
     159,   212,   187,   212,   212,   164,   138,   212,   150,   151,
     169,   212,   212,   212,   212,     1,   207,   187,   207,   187,
     162,   187,   173,   182,   210,   184,   185,   159,   170,   187,
     172,   207,   164,   187,   176,   177,   207,   169,   207,   212,
     199,   187,   207,   207,   207,   207,   205,   207,   215,   210,
     182,    37,   184,   185,   210,   210,   213,   210,    86,   841,
     212,   187,   212,   212,   212,   210,   207,   199,   212,   212,
     210,   210,   210,   205,    60,    61,    62,    63,   212,   210,
     210,   210,   210,    69,    70,    71,    72,   210,   210,   210,
     210,   210,   210,    79,    80,    81,   210,   210,   210,   210,
     210,   210,   210,    89,    90,    91,   210,    93,    94,   210,
     207,   210,   210,   213,   210,   101,   210,   210,   210,   210,
     207,   207,   207,   207,   207,   207,   214,   207,   209,   207,
     207,   210,   207,   207,   210,   207,   207,   210,   601,   598,
     210,   210,   210,   210,   210,   210,   210,   210,   210,   210,
     210,   210,   210,   210,   210,   210,   210,   210,   210,   210,
     210,   210,   210,   210,   210,   210,   210,   210,   210,   210,
     210,   210,   210,   210,   210,   210,   210,   210,   210,   210,
     207,   187,   207,   212,   207,   207,   210,   207,   207,   210,
     207,   207,   187,   207,   212,   210,   207,   210,   207,   207,
     212,    58,   207,   207,   207,   187,   207,   207,   210,   207,
     207,   207,   844,   212,    69,    84,   210,   210,   210,   210,
     210,   210,   210,   210,   731,   210,   210,   210,   495,   210,
     210,   210,   210,   210,   210,   210,   210,   210,   210,   207,
     210,   210,   207,   207,   207,   207,   212,   573,   207,   210,
     210,   207,   210,   210,   134,   210,   210,   210,   210,   210,
     210,   210,   210,   210,   210,   210,   210,   210,   210,   210,
     210,   210,   210,   210,   210,   210,   210,   210,   210,   210,
     210,   210,   210,   210,   210,   210,   210,   210,   210,   210,
     210,   210,   210,   197,   210,   210,   210,   210,   210,   210,
     210,   210,   210,   210,   210,   210,   138,   210,   210,   210,
     210,   207,   134,   212,   212,   210,   210,   210,   210,   210,
     210,   210,   138,   134,   134,   213,   213,   213,   213,   213,
     213,   212,   210,   210,   210,   210,   210,  1154,   982,  1167,
    1152,   586,   526,   460,   481,  1176,  1069,   559,  1169,  1150,
     148,   192,   378,   136,   108,   471,    -1,   274,    -1,    -1,
      -1,    -1,    -1,   510,    -1,    -1,    -1,    -1,    -1,    -1,
     341,    -1,   251,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   398,    -1,
      -1,    -1,    -1,    -1,   291,    -1,    -1,    -1,    -1,    -1,
      -1,   408,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   299
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_int16 yystos[] =
{
       0,   217,     0,     1,     4,    21,    26,    28,    30,    32,
      45,    49,    50,    65,    73,    83,    84,   108,   109,   123,
     138,   150,   151,   162,   170,   172,   176,   177,   218,   233,
     234,   239,   254,   260,   266,   274,   287,   304,   319,   333,
     346,   353,   357,   367,   376,   398,   404,   410,   414,   420,
     462,   471,   492,   210,   211,   215,   215,   305,   215,   377,
     405,   215,   415,   215,   334,   399,   320,   207,   235,   212,
     261,   288,   347,   215,   215,   368,   215,   267,   215,   358,
       1,    33,    41,   111,   255,   256,   257,   258,   259,     1,
      37,    60,    61,    62,    63,    69,    70,    71,    72,    79,
      80,    81,    89,    90,    91,    93,    94,   101,   472,   473,
     474,   475,   476,   477,   478,   479,   480,   481,   482,   483,
     484,   485,   486,   487,   488,   489,   490,   491,   215,     1,
      24,    25,    42,   118,   142,   158,   463,   464,   465,   466,
     467,   468,   469,   470,   215,   215,     1,    64,   411,   412,
     413,   215,     1,     6,     9,    10,    19,    35,    36,    39,
      40,    59,    74,    77,    78,    87,    88,    95,    96,    98,
     100,   103,   104,   105,   106,   122,   124,   125,   126,   128,
     132,   141,   152,   153,   156,   157,   188,   189,   195,   196,
     202,   204,   421,   422,   423,   424,   425,   426,   427,   428,
     429,   430,   431,   432,   433,   434,   435,   436,   437,   438,
     439,   440,   441,   442,   443,   444,   445,   446,   447,   448,
     449,   450,   451,   452,   453,   454,   455,   456,   457,   458,
     459,   460,   461,   215,   215,   215,   213,   236,   235,   215,
     215,   215,     1,    38,    46,    47,    48,    51,    52,    53,
      54,   493,   494,   495,   496,   497,   498,   499,   500,   501,
     502,     1,     8,    33,    56,    67,    92,    97,   110,   111,
     114,   115,   191,   193,   240,   241,   242,   243,   244,   245,
     246,   247,   248,   249,   250,   251,   252,   253,   215,     1,
     200,   275,   276,   277,   278,   279,   215,     1,   111,   354,
     355,   356,   215,   210,   212,   212,   212,   211,   256,   212,
     212,   212,   212,   212,   212,   212,   212,   212,   212,   212,
     212,   212,   212,   212,   212,   212,   212,   211,   473,     1,
      22,    23,    91,    99,   111,   119,   120,   121,   129,   149,
     173,   306,   307,   308,   309,   310,   311,   312,   313,   314,
     315,   316,   317,   318,   212,   212,   212,   212,   212,   212,
     211,   464,     1,     3,     5,    26,    43,    55,    57,    66,
      82,   111,   130,   140,   148,   160,   190,   192,   378,   379,
     380,   381,   382,   383,   384,   385,   386,   387,   388,   389,
     390,   394,   395,   396,   397,     1,    64,   131,   406,   407,
     408,   409,   212,   211,   412,     1,   111,   131,   416,   417,
     418,   419,   212,   212,   212,   212,   212,   212,   212,   212,
     212,   212,   212,   212,   212,   212,   212,   212,   212,   212,
     212,   212,   212,   212,   212,   212,   212,   212,   212,   212,
     212,   212,   212,   212,   212,   212,   212,   212,   212,   212,
     212,   211,   422,     1,    26,    43,    66,   127,   154,   201,
     335,   336,   337,   338,   339,   340,   341,   345,     1,   131,
     201,   400,   401,   402,   403,     1,    55,    64,    66,   130,
     321,   325,   326,   327,   331,   332,   136,   137,   237,   238,
     210,   210,     1,    85,   165,   262,   263,   264,   265,     1,
      26,    43,    66,   111,   127,   181,   192,   194,   201,   203,
     289,   290,   291,   292,   293,   294,   295,   296,   297,   298,
     299,   300,     1,    45,    85,   131,   348,   349,   350,   351,
     352,   212,   212,   212,   212,   212,   212,   212,   212,   211,
     494,   210,   212,   212,   212,   212,   212,   212,   212,   212,
     212,   212,   212,   212,   211,   241,     1,   111,   198,   369,
     370,   371,   372,   210,   212,   211,   276,   165,     1,   111,
     161,   171,   179,   268,   269,   270,   271,   272,   273,   212,
     211,   355,     1,   111,   198,   201,   359,   360,   361,   362,
     363,   207,   207,   207,   210,   187,   209,   219,   208,   209,
     224,   225,   226,   224,   224,   209,   220,   223,   224,   220,
     223,   219,   224,   224,   219,   219,   219,   219,   209,   221,
     221,   210,   210,   212,   212,   212,   212,   212,   212,   212,
     212,   212,   212,   212,   211,   307,   219,   219,   187,   221,
     207,   207,   210,   210,   212,   212,   212,   212,   212,   212,
     391,   212,   212,   212,   212,   212,   212,   212,   212,   211,
     379,   212,   212,   211,   407,   207,   210,   212,   212,   211,
     417,   224,   219,   224,   224,   187,   187,   219,   219,   187,
     224,   219,   219,   219,   221,   219,   219,   224,   221,   220,
     223,   219,   219,   207,   187,   224,   224,   187,   223,   207,
     187,   219,   187,   187,   219,   224,   224,   224,   187,   219,
     210,   210,   212,   212,   342,   212,   212,   212,   211,   336,
     212,   212,   211,   401,   210,   212,   212,   322,   212,   211,
     326,   214,   210,   212,   212,   211,   263,   210,   212,   212,
     301,   212,   212,   212,   212,   212,   212,   212,   211,   290,
     210,   212,   212,   212,   211,   349,   187,   187,   223,   207,
     187,   207,   187,   187,   210,   187,   207,   187,   207,   220,
     221,   207,   207,   207,   207,   207,   207,   210,   210,   212,
     373,   211,   370,   187,   210,   215,   210,   212,   212,   212,
     212,   211,   269,   207,   210,   210,   212,   364,   212,   211,
     360,   210,   210,   210,   210,   210,   143,   144,   145,   146,
     147,   227,   227,   210,   209,   226,   210,   210,   210,   210,
     210,   210,   210,   210,   210,   210,   210,   210,   210,   210,
     210,   219,   219,   219,   219,   207,   219,   219,   219,   222,
     224,   208,   209,   228,   229,   230,   228,   210,   210,   210,
     210,   210,   210,   210,   207,   167,   168,   207,   187,   207,
     207,   212,   207,   207,   209,   232,   224,   207,   207,   223,
     207,   210,   207,   207,   210,   210,   207,   207,   210,   210,
     210,   210,   210,   210,   210,   210,   210,   210,   210,   210,
     210,   210,   210,   210,   210,   210,   210,   210,   210,   210,
     210,   210,   210,   210,   210,   210,   210,   210,   210,   210,
     210,   210,   210,   210,   210,   210,   210,   210,   207,   187,
     212,   207,   207,   207,   210,   207,   207,   210,   207,   207,
     212,   232,   329,   330,   210,   238,   207,   207,   210,   207,
     187,   212,   207,   207,   207,   207,   187,   207,   207,   210,
     207,   207,   207,   210,   210,   210,   210,   210,   210,   210,
     210,   210,   210,   210,   210,   210,   210,   210,   210,   210,
     210,   210,   210,   210,   207,   212,   210,   210,     1,   111,
     178,   198,   280,   281,   282,   283,   284,   207,   207,   207,
     207,   210,   210,   207,   212,   207,   210,   210,   210,   210,
     210,   210,   210,   210,   210,   210,    12,    13,    14,    15,
      16,    17,    18,   231,   231,   210,   209,   230,   210,   210,
     210,   210,   210,   210,   210,   210,     7,   180,   392,   393,
     210,   210,   210,   210,   210,   210,   210,   210,   210,   210,
     210,   210,   210,   210,    20,    44,    76,   112,   113,   117,
     139,   186,   206,   343,   344,   210,   210,   210,   210,   210,
     210,   210,    27,    31,   175,   180,   323,   324,   197,   214,
     328,   210,   210,   210,   210,     4,    11,    29,    30,    34,
      68,    73,    75,   102,   107,   116,   133,   135,   138,   155,
     164,   166,   169,   174,   182,   184,   185,   199,   205,   302,
     303,   210,   210,   210,   210,   210,   210,   210,   210,   210,
     210,   210,    75,   138,   159,   164,   169,   182,   184,   185,
     199,   205,   374,   375,   210,   212,   212,   285,   211,   281,
     210,   210,   210,   210,   210,    75,   133,   138,   159,   164,
     169,   182,   184,   185,   199,   205,   365,   366,   210,   210,
     214,   210,   214,   210,   214,   232,   330,   210,   213,   213,
     213,   213,   213,   213,   213,   213,   210,   214,   210,   214,
     207,   183,   228,   212,   210,   210,   214,   393,   344,   324,
      58,   134,   138,   134,    86,   138,   134,   134,   303,   375,
     210,   210,   210,    73,    75,   123,   138,   163,   164,   201,
     205,   286,   366,   210
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_int16 yyr1[] =
{
       0,   216,   217,   217,   218,   218,   218,   218,   218,   218,
     218,   218,   218,   218,   218,   218,   218,   218,   218,   218,
     218,   218,   218,   218,   218,   218,   218,   218,   218,   218,
     219,   220,   221,   222,   223,   224,   224,   225,   225,   226,
     226,   227,   227,   227,   227,   227,   228,   228,   229,   229,
     230,   230,   231,   231,   231,   231,   231,   231,   231,   232,
     233,   234,   235,   236,   236,   237,   237,   238,   238,   239,
     240,   240,   241,   241,   241,   241,   241,   241,   241,   241,
     241,   241,   241,   241,   241,   242,   243,   244,   245,   246,
     247,   248,   249,   250,   251,   252,   253,   254,   255,   255,
     256,   256,   256,   256,   257,   258,   259,   261,   260,   262,
     262,   263,   263,   263,   264,   265,   267,   266,   268,   268,
     269,   269,   269,   269,   269,   270,   271,   272,   273,   274,
     275,   275,   276,   276,   276,   277,   279,   278,   280,   280,
     281,   281,   281,   281,   282,   283,   283,   285,   284,   286,
     286,   286,   286,   286,   286,   286,   286,   288,   287,   289,
     289,   290,   290,   290,   290,   290,   290,   290,   290,   290,
     290,   290,   291,   292,   293,   294,   295,   296,   297,   298,
     299,   301,   300,   302,   302,   303,   303,   303,   303,   303,
     303,   303,   303,   303,   303,   303,   303,   303,   303,   303,
     303,   303,   303,   303,   303,   303,   303,   303,   303,   303,
     303,   303,   303,   305,   304,   306,   306,   307,   307,   307,
     307,   307,   307,   307,   307,   307,   307,   307,   307,   308,
     309,   310,   311,   312,   313,   314,   315,   316,   317,   318,
     320,   319,   322,   321,   323,   323,   324,   324,   324,   324,
     325,   325,   326,   326,   326,   326,   326,   328,   327,   329,
     329,   330,   330,   331,   332,   334,   333,   335,   335,   336,
     336,   336,   336,   336,   336,   336,   337,   338,   339,   340,
     342,   341,   343,   343,   344,   344,   344,   344,   344,   344,
     344,   344,   344,   345,   347,   346,   348,   348,   349,   349,
     349,   349,   350,   351,   352,   353,   354,   354,   355,   355,
     356,   358,   357,   359,   359,   360,   360,   360,   360,   361,
     362,   364,   363,   365,   365,   366,   366,   366,   366,   366,
     366,   366,   366,   366,   366,   366,   368,   367,   369,   369,
     370,   370,   370,   371,   373,   372,   374,   374,   375,   375,
     375,   375,   375,   375,   375,   375,   375,   375,   377,   376,
     378,   378,   379,   379,   379,   379,   379,   379,   379,   379,
     379,   379,   379,   379,   379,   379,   379,   379,   380,   381,
     382,   383,   384,   385,   386,   387,   388,   389,   389,   391,
     390,   392,   392,   393,   393,   394,   395,   396,   397,   399,
     398,   400,   400,   401,   401,   401,   402,   403,   405,   404,
     406,   406,   407,   407,   407,   408,   409,   410,   411,   411,
     412,   412,   413,   415,   414,   416,   416,   417,   417,   417,
     418,   419,   420,   421,   421,   422,   422,   422,   422,   422,
     422,   422,   422,   422,   422,   422,   422,   422,   422,   422,
     422,   422,   422,   422,   422,   422,   422,   422,   422,   422,
     422,   422,   422,   422,   422,   422,   422,   422,   422,   422,
     422,   422,   422,   422,   422,   423,   424,   425,   426,   427,
     428,   429,   430,   431,   432,   433,   434,   435,   436,   437,
     438,   439,   440,   441,   442,   443,   444,   445,   446,   447,
     448,   449,   450,   451,   452,   453,   454,   455,   456,   457,
     458,   459,   460,   461,   462,   463,   463,   464,   464,   464,
     464,   464,   464,   464,   465,   466,   467,   468,   469,   470,
     471,   472,   472,   473,   473,   473,   473,   473,   473,   473,
     473,   473,   473,   473,   473,   473,   473,   473,   473,   473,
     473,   473,   474,   475,   476,   477,   478,   479,   480,   481,
     482,   483,   484,   485,   486,   487,   488,   489,   490,   491,
     492,   493,   493,   494,   494,   494,   494,   494,   494,   494,
     494,   494,   495,   496,   497,   498,   499,   500,   501,   502
};

/* YYR2[RULE-NUM] -- Number of symbols on the right-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr2[] =
{
       0,     2,     0,     2,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     2,     2,
       1,     1,     1,     1,     1,     1,     1,     1,     2,     2,
       2,     1,     1,     1,     1,     1,     1,     1,     1,     2,
       2,     2,     1,     1,     1,     1,     1,     1,     1,     1,
       4,     4,     1,     0,     2,     3,     1,     1,     1,     5,
       2,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     2,     4,     4,     4,     4,     4,
       4,     4,     4,     4,     4,     4,     4,     5,     2,     1,
       1,     1,     1,     2,     4,     4,     4,     0,     6,     2,
       1,     1,     1,     2,     4,     4,     0,     6,     2,     1,
       1,     1,     1,     1,     2,     4,     4,     4,     4,     5,
       2,     1,     1,     1,     2,     4,     0,     6,     2,     1,
       1,     1,     1,     2,     4,     4,     4,     0,     5,     1,
       1,     1,     1,     1,     1,     1,     1,     0,     6,     2,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     2,     4,     4,     4,     4,     4,     4,     4,     4,
       4,     0,     5,     3,     1,     3,     1,     3,     1,     3,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     3,
       1,     1,     1,     1,     1,     1,     3,     3,     1,     1,
       1,     3,     3,     0,     6,     2,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     2,     4,
       4,     4,     4,     4,     4,     4,     4,     4,     4,     4,
       0,     6,     0,     5,     3,     1,     1,     1,     1,     1,
       2,     1,     1,     1,     1,     1,     2,     0,     5,     3,
       1,     1,     3,     4,     4,     0,     6,     2,     1,     1,
       1,     1,     1,     1,     1,     2,     4,     4,     4,     4,
       0,     5,     3,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     4,     0,     6,     2,     1,     1,     1,
       1,     2,     4,     4,     4,     5,     2,     1,     1,     1,
       4,     0,     6,     2,     1,     1,     1,     1,     2,     4,
       4,     0,     5,     3,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     0,     6,     2,     1,
       1,     1,     2,     4,     0,     5,     3,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     0,     6,
       2,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     2,     4,     4,
       4,     4,     4,     4,     4,     4,     4,     4,     4,     0,
       5,     3,     1,     1,     1,     4,     4,     4,     4,     0,
       6,     2,     1,     1,     1,     1,     4,     4,     0,     6,
       2,     1,     1,     1,     1,     4,     4,     5,     2,     1,
       1,     1,     4,     0,     6,     2,     1,     1,     1,     1,
       4,     4,     5,     2,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     4,     4,     4,     4,     4,
       4,     4,     4,     4,     4,     4,     4,     4,     4,     4,
       4,     4,     4,     4,     4,     4,     4,     4,     4,     4,
       4,     4,     4,     4,     4,     4,     4,     4,     4,     4,
       4,     4,     4,     4,     5,     2,     1,     1,     1,     1,
       1,     1,     1,     1,     4,     4,     4,     4,     4,     4,
       5,     2,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     4,     4,     4,     4,     4,     4,     4,     4,
       4,     4,     4,     4,     4,     4,     4,     4,     4,     4,
       5,     2,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     4,     4,     4,     4,     4,     4,     4,     4
};


enum { YYENOMEM = -2 };

#define yyerrok         (yyerrstatus = 0)
#define yyclearin       (yychar = YYEMPTY)

#define YYACCEPT        goto yyacceptlab
#define YYABORT         goto yyabortlab
#define YYERROR         goto yyerrorlab
#define YYNOMEM         goto yyexhaustedlab


#define YYRECOVERING()  (!!yyerrstatus)

#define YYBACKUP(Token, Value)                                    \
  do                                                              \
    if (yychar == YYEMPTY)                                        \
      {                                                           \
        yychar = (Token);                                         \
        yylval = (Value);                                         \
        YYPOPSTACK (yylen);                                       \
        yystate = *yyssp;                                         \
        goto yybackup;                                            \
      }                                                           \
    else                                                          \
      {                                                           \
        yyerror (YY_("syntax error: cannot back up")); \
        YYERROR;                                                  \
      }                                                           \
  while (0)

/* Backward compatibility with an undocumented macro.
   Use YYerror or YYUNDEF. */
#define YYERRCODE YYUNDEF


/* Enable debugging if requested.  */
#if YYDEBUG

# ifndef YYFPRINTF
#  include <stdio.h> /* INFRINGES ON USER NAME SPACE */
#  define YYFPRINTF fprintf
# endif

# define YYDPRINTF(Args)                        \
do {                                            \
  if (yydebug)                                  \
    YYFPRINTF Args;                             \
} while (0)




# define YY_SYMBOL_PRINT(Title, Kind, Value, Location)                    \
do {                                                                      \
  if (yydebug)                                                            \
    {                                                                     \
      YYFPRINTF (stderr, "%s ", Title);                                   \
      yy_symbol_print (stderr,                                            \
                  Kind, Value); \
      YYFPRINTF (stderr, "\n");                                           \
    }                                                                     \
} while (0)


/*-----------------------------------.
| Print this symbol's value on YYO.  |
`-----------------------------------*/

static void
yy_symbol_value_print (FILE *yyo,
                       yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep)
{
  FILE *yyoutput = yyo;
  YY_USE (yyoutput);
  if (!yyvaluep)
    return;
  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  YY_USE (yykind);
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}


/*---------------------------.
| Print this symbol on YYO.  |
`---------------------------*/

static void
yy_symbol_print (FILE *yyo,
                 yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep)
{
  YYFPRINTF (yyo, "%s %s (",
             yykind < YYNTOKENS ? "token" : "nterm", yysymbol_name (yykind));

  yy_symbol_value_print (yyo, yykind, yyvaluep);
  YYFPRINTF (yyo, ")");
}

/*------------------------------------------------------------------.
| yy_stack_print -- Print the state stack from its BOTTOM up to its |
| TOP (included).                                                   |
`------------------------------------------------------------------*/

static void
yy_stack_print (yy_state_t *yybottom, yy_state_t *yytop)
{
  YYFPRINTF (stderr, "Stack now");
  for (; yybottom <= yytop; yybottom++)
    {
      int yybot = *yybottom;
      YYFPRINTF (stderr, " %d", yybot);
    }
  YYFPRINTF (stderr, "\n");
}

# define YY_STACK_PRINT(Bottom, Top)                            \
do {                                                            \
  if (yydebug)                                                  \
    yy_stack_print ((Bottom), (Top));                           \
} while (0)


/*------------------------------------------------.
| Report that the YYRULE is going to be reduced.  |
`------------------------------------------------*/

static void
yy_reduce_print (yy_state_t *yyssp, YYSTYPE *yyvsp,
                 int yyrule)
{
  int yylno = yyrline[yyrule];
  int yynrhs = yyr2[yyrule];
  int yyi;
  YYFPRINTF (stderr, "Reducing stack by rule %d (line %d):\n",
             yyrule - 1, yylno);
  /* The symbols being reduced.  */
  for (yyi = 0; yyi < yynrhs; yyi++)
    {
      YYFPRINTF (stderr, "   $%d = ", yyi + 1);
      yy_symbol_print (stderr,
                       YY_ACCESSING_SYMBOL (+yyssp[yyi + 1 - yynrhs]),
                       &yyvsp[(yyi + 1) - (yynrhs)]);
      YYFPRINTF (stderr, "\n");
    }
}

# define YY_REDUCE_PRINT(Rule)          \
do {                                    \
  if (yydebug)                          \
    yy_reduce_print (yyssp, yyvsp, Rule); \
} while (0)

/* Nonzero means print parse trace.  It is left uninitialized so that
   multiple parsers can coexist.  */
int yydebug;
#else /* !YYDEBUG */
# define YYDPRINTF(Args) ((void) 0)
# define YY_SYMBOL_PRINT(Title, Kind, Value, Location)
# define YY_STACK_PRINT(Bottom, Top)
# define YY_REDUCE_PRINT(Rule)
#endif /* !YYDEBUG */


/* YYINITDEPTH -- initial size of the parser's stacks.  */
#ifndef YYINITDEPTH
# define YYINITDEPTH 200
#endif

/* YYMAXDEPTH -- maximum size the stacks can grow to (effective only
   if the built-in stack extension method is used).

   Do not make this value too large; the results are undefined if
   YYSTACK_ALLOC_MAXIMUM < YYSTACK_BYTES (YYMAXDEPTH)
   evaluated with infinite-precision integer arithmetic.  */

#ifndef YYMAXDEPTH
# define YYMAXDEPTH 10000
#endif


/* Context of a parse error.  */
typedef struct
{
  yy_state_t *yyssp;
  yysymbol_kind_t yytoken;
} yypcontext_t;

/* Put in YYARG at most YYARGN of the expected tokens given the
   current YYCTX, and return the number of tokens stored in YYARG.  If
   YYARG is null, return the number of expected tokens (guaranteed to
   be less than YYNTOKENS).  Return YYENOMEM on memory exhaustion.
   Return 0 if there are more than YYARGN expected tokens, yet fill
   YYARG up to YYARGN. */
static int
yypcontext_expected_tokens (const yypcontext_t *yyctx,
                            yysymbol_kind_t yyarg[], int yyargn)
{
  /* Actual size of YYARG. */
  int yycount = 0;
  int yyn = yypact[+*yyctx->yyssp];
  if (!yypact_value_is_default (yyn))
    {
      /* Start YYX at -YYN if negative to avoid negative indexes in
         YYCHECK.  In other words, skip the first -YYN actions for
         this state because they are default actions.  */
      int yyxbegin = yyn < 0 ? -yyn : 0;
      /* Stay within bounds of both yycheck and yytname.  */
      int yychecklim = YYLAST - yyn + 1;
      int yyxend = yychecklim < YYNTOKENS ? yychecklim : YYNTOKENS;
      int yyx;
      for (yyx = yyxbegin; yyx < yyxend; ++yyx)
        if (yycheck[yyx + yyn] == yyx && yyx != YYSYMBOL_YYerror
            && !yytable_value_is_error (yytable[yyx + yyn]))
          {
            if (!yyarg)
              ++yycount;
            else if (yycount == yyargn)
              return 0;
            else
              yyarg[yycount++] = YY_CAST (yysymbol_kind_t, yyx);
          }
    }
  if (yyarg && yycount == 0 && 0 < yyargn)
    yyarg[0] = YYSYMBOL_YYEMPTY;
  return yycount;
}




#ifndef yystrlen
# if defined __GLIBC__ && defined _STRING_H
#  define yystrlen(S) (YY_CAST (YYPTRDIFF_T, strlen (S)))
# else
/* Return the length of YYSTR.  */
static YYPTRDIFF_T
yystrlen (const char *yystr)
{
  YYPTRDIFF_T yylen;
  for (yylen = 0; yystr[yylen]; yylen++)
    continue;
  return yylen;
}
# endif
#endif

#ifndef yystpcpy
# if defined __GLIBC__ && defined _STRING_H && defined _GNU_SOURCE
#  define yystpcpy stpcpy
# else
/* Copy YYSRC to YYDEST, returning the address of the terminating '\0' in
   YYDEST.  */
static char *
yystpcpy (char *yydest, const char *yysrc)
{
  char *yyd = yydest;
  const char *yys = yysrc;

  while ((*yyd++ = *yys++) != '\0')
    continue;

  return yyd - 1;
}
# endif
#endif

#ifndef yytnamerr
/* Copy to YYRES the contents of YYSTR after stripping away unnecessary
   quotes and backslashes, so that it's suitable for yyerror.  The
   heuristic is that double-quoting is unnecessary unless the string
   contains an apostrophe, a comma, or backslash (other than
   backslash-backslash).  YYSTR is taken from yytname.  If YYRES is
   null, do not copy; instead, return the length of what the result
   would have been.  */
static YYPTRDIFF_T
yytnamerr (char *yyres, const char *yystr)
{
  if (*yystr == '"')
    {
      YYPTRDIFF_T yyn = 0;
      char const *yyp = yystr;
      for (;;)
        switch (*++yyp)
          {
          case '\'':
          case ',':
            goto do_not_strip_quotes;

          case '\\':
            if (*++yyp != '\\')
              goto do_not_strip_quotes;
            else
              goto append;

          append:
          default:
            if (yyres)
              yyres[yyn] = *yyp;
            yyn++;
            break;

          case '"':
            if (yyres)
              yyres[yyn] = '\0';
            return yyn;
          }
    do_not_strip_quotes: ;
    }

  if (yyres)
    return yystpcpy (yyres, yystr) - yyres;
  else
    return yystrlen (yystr);
}
#endif


static int
yy_syntax_error_arguments (const yypcontext_t *yyctx,
                           yysymbol_kind_t yyarg[], int yyargn)
{
  /* Actual size of YYARG. */
  int yycount = 0;
  /* There are many possibilities here to consider:
     - If this state is a consistent state with a default action, then
       the only way this function was invoked is if the default action
       is an error action.  In that case, don't check for expected
       tokens because there are none.
     - The only way there can be no lookahead present (in yychar) is if
       this state is a consistent state with a default action.  Thus,
       detecting the absence of a lookahead is sufficient to determine
       that there is no unexpected or expected token to report.  In that
       case, just report a simple "syntax error".
     - Don't assume there isn't a lookahead just because this state is a
       consistent state with a default action.  There might have been a
       previous inconsistent state, consistent state with a non-default
       action, or user semantic action that manipulated yychar.
     - Of course, the expected token list depends on states to have
       correct lookahead information, and it depends on the parser not
       to perform extra reductions after fetching a lookahead from the
       scanner and before detecting a syntax error.  Thus, state merging
       (from LALR or IELR) and default reductions corrupt the expected
       token list.  However, the list is correct for canonical LR with
       one exception: it will still contain any token that will not be
       accepted due to an error action in a later state.
  */
  if (yyctx->yytoken != YYSYMBOL_YYEMPTY)
    {
      int yyn;
      if (yyarg)
        yyarg[yycount] = yyctx->yytoken;
      ++yycount;
      yyn = yypcontext_expected_tokens (yyctx,
                                        yyarg ? yyarg + 1 : yyarg, yyargn - 1);
      if (yyn == YYENOMEM)
        return YYENOMEM;
      else
        yycount += yyn;
    }
  return yycount;
}

/* Copy into *YYMSG, which is of size *YYMSG_ALLOC, an error message
   about the unexpected token YYTOKEN for the state stack whose top is
   YYSSP.

   Return 0 if *YYMSG was successfully written.  Return -1 if *YYMSG is
   not large enough to hold the message.  In that case, also set
   *YYMSG_ALLOC to the required number of bytes.  Return YYENOMEM if the
   required number of bytes is too large to store.  */
static int
yysyntax_error (YYPTRDIFF_T *yymsg_alloc, char **yymsg,
                const yypcontext_t *yyctx)
{
  enum { YYARGS_MAX = 5 };
  /* Internationalized format string. */
  const char *yyformat = YY_NULLPTR;
  /* Arguments of yyformat: reported tokens (one for the "unexpected",
     one per "expected"). */
  yysymbol_kind_t yyarg[YYARGS_MAX];
  /* Cumulated lengths of YYARG.  */
  YYPTRDIFF_T yysize = 0;

  /* Actual size of YYARG. */
  int yycount = yy_syntax_error_arguments (yyctx, yyarg, YYARGS_MAX);
  if (yycount == YYENOMEM)
    return YYENOMEM;

  switch (yycount)
    {
#define YYCASE_(N, S)                       \
      case N:                               \
        yyformat = S;                       \
        break
    default: /* Avoid compiler warnings. */
      YYCASE_(0, YY_("syntax error"));
      YYCASE_(1, YY_("syntax error, unexpected %s"));
      YYCASE_(2, YY_("syntax error, unexpected %s, expecting %s"));
      YYCASE_(3, YY_("syntax error, unexpected %s, expecting %s or %s"));
      YYCASE_(4, YY_("syntax error, unexpected %s, expecting %s or %s or %s"));
      YYCASE_(5, YY_("syntax error, unexpected %s, expecting %s or %s or %s or %s"));
#undef YYCASE_
    }

  /* Compute error message size.  Don't count the "%s"s, but reserve
     room for the terminator.  */
  yysize = yystrlen (yyformat) - 2 * yycount + 1;
  {
    int yyi;
    for (yyi = 0; yyi < yycount; ++yyi)
      {
        YYPTRDIFF_T yysize1
          = yysize + yytnamerr (YY_NULLPTR, yytname[yyarg[yyi]]);
        if (yysize <= yysize1 && yysize1 <= YYSTACK_ALLOC_MAXIMUM)
          yysize = yysize1;
        else
          return YYENOMEM;
      }
  }

  if (*yymsg_alloc < yysize)
    {
      *yymsg_alloc = 2 * yysize;
      if (! (yysize <= *yymsg_alloc
             && *yymsg_alloc <= YYSTACK_ALLOC_MAXIMUM))
        *yymsg_alloc = YYSTACK_ALLOC_MAXIMUM;
      return -1;
    }

  /* Avoid sprintf, as that infringes on the user's name space.
     Don't have undefined behavior even if the translation
     produced a string with the wrong number of "%s"s.  */
  {
    char *yyp = *yymsg;
    int yyi = 0;
    while ((*yyp = *yyformat) != '\0')
      if (*yyp == '%' && yyformat[1] == 's' && yyi < yycount)
        {
          yyp += yytnamerr (yyp, yytname[yyarg[yyi++]]);
          yyformat += 2;
        }
      else
        {
          ++yyp;
          ++yyformat;
        }
  }
  return 0;
}


/*-----------------------------------------------.
| Release the memory associated to this symbol.  |
`-----------------------------------------------*/

static void
yydestruct (const char *yymsg,
            yysymbol_kind_t yykind, YYSTYPE *yyvaluep)
{
  YY_USE (yyvaluep);
  if (!yymsg)
    yymsg = "Deleting";
  YY_SYMBOL_PRINT (yymsg, yykind, yyvaluep, yylocationp);

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  switch (yykind)
    {
    case YYSYMBOL_DECIMAL: /* DECIMAL  */
#line 456 "conf_parser.y"
            { io_free(((*yyvaluep).string)); }
#line 2751 "conf_parser.c"
        break;

    case YYSYMBOL_module_string: /* module_string  */
#line 456 "conf_parser.y"
            { io_free(((*yyvaluep).string)); }
#line 2757 "conf_parser.c"
        break;

      default:
        break;
    }
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}


/* Lookahead token kind.  */
int yychar;

/* The semantic value of the lookahead symbol.  */
YYSTYPE yylval;
/* Number of syntax errors so far.  */
int yynerrs;




/*----------.
| yyparse.  |
`----------*/

int
yyparse (void)
{
    yy_state_fast_t yystate = 0;
    /* Number of tokens to shift before error messages enabled.  */
    int yyerrstatus = 0;

    /* Refer to the stacks through separate pointers, to allow yyoverflow
       to reallocate them elsewhere.  */

    /* Their size.  */
    YYPTRDIFF_T yystacksize = YYINITDEPTH;

    /* The state stack: array, bottom, top.  */
    yy_state_t yyssa[YYINITDEPTH];
    yy_state_t *yyss = yyssa;
    yy_state_t *yyssp = yyss;

    /* The semantic value stack: array, bottom, top.  */
    YYSTYPE yyvsa[YYINITDEPTH];
    YYSTYPE *yyvs = yyvsa;
    YYSTYPE *yyvsp = yyvs;

  int yyn;
  /* The return value of yyparse.  */
  int yyresult;
  /* Lookahead symbol kind.  */
  yysymbol_kind_t yytoken = YYSYMBOL_YYEMPTY;
  /* The variables used to return semantic value and location from the
     action routines.  */
  YYSTYPE yyval;

  /* Buffer for error messages, and its allocated size.  */
  char yymsgbuf[128];
  char *yymsg = yymsgbuf;
  YYPTRDIFF_T yymsg_alloc = sizeof yymsgbuf;

#define YYPOPSTACK(N)   (yyvsp -= (N), yyssp -= (N))

  /* The number of symbols on the RHS of the reduced rule.
     Keep to zero when no symbol should be popped.  */
  int yylen = 0;

  YYDPRINTF ((stderr, "Starting parse\n"));

  yychar = YYEMPTY; /* Cause a token to be read.  */

  goto yysetstate;


/*------------------------------------------------------------.
| yynewstate -- push a new state, which is found in yystate.  |
`------------------------------------------------------------*/
yynewstate:
  /* In all cases, when you get here, the value and location stacks
     have just been pushed.  So pushing a state here evens the stacks.  */
  yyssp++;


/*--------------------------------------------------------------------.
| yysetstate -- set current state (the top of the stack) to yystate.  |
`--------------------------------------------------------------------*/
yysetstate:
  YYDPRINTF ((stderr, "Entering state %d\n", yystate));
  YY_ASSERT (0 <= yystate && yystate < YYNSTATES);
  YY_IGNORE_USELESS_CAST_BEGIN
  *yyssp = YY_CAST (yy_state_t, yystate);
  YY_IGNORE_USELESS_CAST_END
  YY_STACK_PRINT (yyss, yyssp);

  if (yyss + yystacksize - 1 <= yyssp)
#if !defined yyoverflow && !defined YYSTACK_RELOCATE
    YYNOMEM;
#else
    {
      /* Get the current used size of the three stacks, in elements.  */
      YYPTRDIFF_T yysize = yyssp - yyss + 1;

# if defined yyoverflow
      {
        /* Give user a chance to reallocate the stack.  Use copies of
           these so that the &'s don't force the real ones into
           memory.  */
        yy_state_t *yyss1 = yyss;
        YYSTYPE *yyvs1 = yyvs;

        /* Each stack pointer address is followed by the size of the
           data in use in that stack, in bytes.  This used to be a
           conditional around just the two extra args, but that might
           be undefined if yyoverflow is a macro.  */
        yyoverflow (YY_("memory exhausted"),
                    &yyss1, yysize * YYSIZEOF (*yyssp),
                    &yyvs1, yysize * YYSIZEOF (*yyvsp),
                    &yystacksize);
        yyss = yyss1;
        yyvs = yyvs1;
      }
# else /* defined YYSTACK_RELOCATE */
      /* Extend the stack our own way.  */
      if (YYMAXDEPTH <= yystacksize)
        YYNOMEM;
      yystacksize *= 2;
      if (YYMAXDEPTH < yystacksize)
        yystacksize = YYMAXDEPTH;

      {
        yy_state_t *yyss1 = yyss;
        union yyalloc *yyptr =
          YY_CAST (union yyalloc *,
                   YYSTACK_ALLOC (YY_CAST (YYSIZE_T, YYSTACK_BYTES (yystacksize))));
        if (! yyptr)
          YYNOMEM;
        YYSTACK_RELOCATE (yyss_alloc, yyss);
        YYSTACK_RELOCATE (yyvs_alloc, yyvs);
#  undef YYSTACK_RELOCATE
        if (yyss1 != yyssa)
          YYSTACK_FREE (yyss1);
      }
# endif

      yyssp = yyss + yysize - 1;
      yyvsp = yyvs + yysize - 1;

      YY_IGNORE_USELESS_CAST_BEGIN
      YYDPRINTF ((stderr, "Stack size increased to %ld\n",
                  YY_CAST (long, yystacksize)));
      YY_IGNORE_USELESS_CAST_END

      if (yyss + yystacksize - 1 <= yyssp)
        YYABORT;
    }
#endif /* !defined yyoverflow && !defined YYSTACK_RELOCATE */


  if (yystate == YYFINAL)
    YYACCEPT;

  goto yybackup;


/*-----------.
| yybackup.  |
`-----------*/
yybackup:
  /* Do appropriate processing given the current state.  Read a
     lookahead token if we need one and don't already have one.  */

  /* First try to decide what to do without reference to lookahead token.  */
  yyn = yypact[yystate];
  if (yypact_value_is_default (yyn))
    goto yydefault;

  /* Not known => get a lookahead token if don't already have one.  */

  /* YYCHAR is either empty, or end-of-input, or a valid lookahead.  */
  if (yychar == YYEMPTY)
    {
      YYDPRINTF ((stderr, "Reading a token\n"));
      yychar = yylex ();
    }

  if (yychar <= YYEOF)
    {
      yychar = YYEOF;
      yytoken = YYSYMBOL_YYEOF;
      YYDPRINTF ((stderr, "Now at end of input.\n"));
    }
  else if (yychar == YYerror)
    {
      /* The scanner already issued an error message, process directly
         to error recovery.  But do not keep the error token as
         lookahead, it is too special and may lead us to an endless
         loop in error recovery. */
      yychar = YYUNDEF;
      yytoken = YYSYMBOL_YYerror;
      goto yyerrlab1;
    }
  else
    {
      yytoken = YYTRANSLATE (yychar);
      YY_SYMBOL_PRINT ("Next token is", yytoken, &yylval, &yylloc);
    }

  /* If the proper action on seeing token YYTOKEN is to reduce or to
     detect an error, take that action.  */
  yyn += yytoken;
  if (yyn < 0 || YYLAST < yyn || yycheck[yyn] != yytoken)
    goto yydefault;
  yyn = yytable[yyn];
  if (yyn <= 0)
    {
      if (yytable_value_is_error (yyn))
        goto yyerrlab;
      yyn = -yyn;
      goto yyreduce;
    }

  /* Count tokens shifted since error; after three, turn off error
     status.  */
  if (yyerrstatus)
    yyerrstatus--;

  /* Shift the lookahead token.  */
  YY_SYMBOL_PRINT ("Shifting", yytoken, &yylval, &yylloc);
  yystate = yyn;
  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END

  /* Discard the shifted token.  */
  yychar = YYEMPTY;
  goto yynewstate;


/*-----------------------------------------------------------.
| yydefault -- do the default action for the current state.  |
`-----------------------------------------------------------*/
yydefault:
  yyn = yydefact[yystate];
  if (yyn == 0)
    goto yyerrlab;
  goto yyreduce;


/*-----------------------------.
| yyreduce -- do a reduction.  |
`-----------------------------*/
yyreduce:
  /* yyn is the number of a rule to reduce with.  */
  yylen = yyr2[yyn];

  /* If YYLEN is nonzero, implement the default value of the action:
     '$$ = $1'.

     Otherwise, the following line sets YYVAL to garbage.
     This behavior is undocumented and Bison
     users should not rely upon it.  Assigning to YYVAL
     unconditionally makes the parser a bit smaller, and it avoids a
     GCC warning that YYVAL may be used uninitialized.  */
  yyval = yyvsp[1-yylen];


  YY_REDUCE_PRINT (yyn);
  switch (yyn)
    {
  case 30: /* unsigned_number: NUMBER  */
#line 493 "conf_parser.y"
{
  if ((yyvsp[0].uintmax_number) > UINT_MAX)
  {
    yyerror("Integer literal out of range");
    YYERROR;
  }

  (yyval.unsigned_number) = (unsigned int)(yyvsp[0].uintmax_number);
}
#line 3038 "conf_parser.c"
    break;

  case 31: /* uint32_number: NUMBER  */
#line 504 "conf_parser.y"
{
  if ((yyvsp[0].uintmax_number) > UINT32_MAX)
  {
    yyerror("Integer literal out of range");
    YYERROR;
  }

  (yyval.uint32_number) = (uint32_t)(yyvsp[0].uintmax_number);
}
#line 3052 "conf_parser.c"
    break;

  case 32: /* size_number: NUMBER  */
#line 515 "conf_parser.y"
{
  if ((yyvsp[0].uintmax_number) > SIZE_MAX)
  {
    yyerror("Integer literal out of range");
    YYERROR;
  }

  (yyval.size_number) = (size_t)(yyvsp[0].uintmax_number);
}
#line 3066 "conf_parser.c"
    break;

  case 33: /* unsigned_timespec: uintmax_timespec  */
#line 526 "conf_parser.y"
{
  if ((yyvsp[0].uintmax_number) > UINT_MAX)
  {
    yyerror("Duration out of range");
    YYERROR;
  }

  (yyval.unsigned_number) = (unsigned int)(yyvsp[0].uintmax_number);
}
#line 3080 "conf_parser.c"
    break;

  case 34: /* uint32_timespec: uintmax_timespec  */
#line 537 "conf_parser.y"
{
  if ((yyvsp[0].uintmax_number) > UINT32_MAX)
  {
    yyerror("Duration out of range");
    YYERROR;
  }

  (yyval.uint32_number) = (uint32_t)(yyvsp[0].uintmax_number);
}
#line 3094 "conf_parser.c"
    break;

  case 35: /* uintmax_timespec: NUMBER  */
#line 548 "conf_parser.y"
{
  if ((yyvsp[0].uintmax_number) != 0)
  {
    yyerror("Nonzero durations require a unit");
    YYERROR;
  }

  (yyval.uintmax_number) = 0;
}
#line 3108 "conf_parser.c"
    break;

  case 38: /* time_components: time_components time_component  */
#line 559 "conf_parser.y"
{
  if (!_conf_parser_quantity_add((yyvsp[-1].uintmax_number), (yyvsp[0].uintmax_number), 1U, &(yyval.uintmax_number)))
  {
    yyerror("Duration out of range");
    YYERROR;
  }
}
#line 3120 "conf_parser.c"
    break;

  case 39: /* time_component: NUMBER time_unit  */
#line 568 "conf_parser.y"
{
  if (!_conf_parser_quantity_add(0, (yyvsp[-1].uintmax_number), (yyvsp[0].uintmax_number), &(yyval.uintmax_number)))
  {
    yyerror("Duration out of range");
    YYERROR;
  }
}
#line 3132 "conf_parser.c"
    break;

  case 40: /* time_component: DECIMAL time_unit  */
#line 575 "conf_parser.y"
{
  const enum conf_quantity_status status = _conf_parser_quantity_from_decimal((yyvsp[-1].string), (yyvsp[0].uintmax_number), &(yyval.uintmax_number));
  io_free((yyvsp[-1].string));

  if (status != CONF_QUANTITY_OK)
  {
    yyerror(status == CONF_QUANTITY_INEXACT ? "Duration component must resolve to whole seconds" : "Duration out of range");
    YYERROR;
  }
}
#line 3147 "conf_parser.c"
    break;

  case 41: /* time_unit: SECONDS  */
#line 586 "conf_parser.y"
                   { (yyval.uintmax_number) = UINTMAX_C(1); }
#line 3153 "conf_parser.c"
    break;

  case 42: /* time_unit: MINUTES  */
#line 587 "conf_parser.y"
                   { (yyval.uintmax_number) = UINTMAX_C(60); }
#line 3159 "conf_parser.c"
    break;

  case 43: /* time_unit: HOURS  */
#line 588 "conf_parser.y"
                   { (yyval.uintmax_number) = UINTMAX_C(60) * 60U; }
#line 3165 "conf_parser.c"
    break;

  case 44: /* time_unit: DAYS  */
#line 589 "conf_parser.y"
                   { (yyval.uintmax_number) = UINTMAX_C(60) * 60U * 24U; }
#line 3171 "conf_parser.c"
    break;

  case 45: /* time_unit: WEEKS  */
#line 590 "conf_parser.y"
                   { (yyval.uintmax_number) = UINTMAX_C(60) * 60U * 24U * 7U; }
#line 3177 "conf_parser.c"
    break;

  case 46: /* unsigned_sizespec: NUMBER  */
#line 594 "conf_parser.y"
{
  if ((yyvsp[0].uintmax_number) != 0)
  {
    yyerror("Nonzero sizes require a unit");
    YYERROR;
  }

  (yyval.unsigned_number) = 0;
}
#line 3191 "conf_parser.c"
    break;

  case 47: /* unsigned_sizespec: size_components  */
#line 603 "conf_parser.y"
{
  if ((yyvsp[0].uintmax_number) > UINT_MAX)
  {
    yyerror("Size out of range");
    YYERROR;
  }

  (yyval.unsigned_number) = (unsigned int)(yyvsp[0].uintmax_number);
}
#line 3205 "conf_parser.c"
    break;

  case 49: /* size_components: size_components size_component  */
#line 614 "conf_parser.y"
{
  if (!_conf_parser_quantity_add((yyvsp[-1].uintmax_number), (yyvsp[0].uintmax_number), 1U, &(yyval.uintmax_number)))
  {
    yyerror("Size out of range");
    YYERROR;
  }
}
#line 3217 "conf_parser.c"
    break;

  case 50: /* size_component: NUMBER size_unit  */
#line 623 "conf_parser.y"
{
  if (!_conf_parser_quantity_add(0, (yyvsp[-1].uintmax_number), (yyvsp[0].uintmax_number), &(yyval.uintmax_number)))
  {
    yyerror("Size out of range");
    YYERROR;
  }
}
#line 3229 "conf_parser.c"
    break;

  case 51: /* size_component: DECIMAL size_unit  */
#line 630 "conf_parser.y"
{
  const enum conf_quantity_status status = _conf_parser_quantity_from_decimal((yyvsp[-1].string), (yyvsp[0].uintmax_number), &(yyval.uintmax_number));
  io_free((yyvsp[-1].string));

  if (status != CONF_QUANTITY_OK)
  {
    yyerror(status == CONF_QUANTITY_INEXACT ? "Size component must resolve to whole bytes" : "Size out of range");
    YYERROR;
  }
}
#line 3244 "conf_parser.c"
    break;

  case 52: /* size_unit: BYTES  */
#line 641 "conf_parser.y"
                   { (yyval.uintmax_number) = UINTMAX_C(1); }
#line 3250 "conf_parser.c"
    break;

  case 53: /* size_unit: KBYTES  */
#line 642 "conf_parser.y"
                   { (yyval.uintmax_number) = UINTMAX_C(1000); }
#line 3256 "conf_parser.c"
    break;

  case 54: /* size_unit: KIBYTES  */
#line 643 "conf_parser.y"
                   { (yyval.uintmax_number) = UINTMAX_C(1024); }
#line 3262 "conf_parser.c"
    break;

  case 55: /* size_unit: MBYTES  */
#line 644 "conf_parser.y"
                   { (yyval.uintmax_number) = UINTMAX_C(1000) * 1000U; }
#line 3268 "conf_parser.c"
    break;

  case 56: /* size_unit: MIBYTES  */
#line 645 "conf_parser.y"
                   { (yyval.uintmax_number) = UINTMAX_C(1024) * 1024U; }
#line 3274 "conf_parser.c"
    break;

  case 57: /* size_unit: GBYTES  */
#line 646 "conf_parser.y"
                   { (yyval.uintmax_number) = UINTMAX_C(1000) * 1000U * 1000U; }
#line 3280 "conf_parser.c"
    break;

  case 58: /* size_unit: GIBYTES  */
#line 647 "conf_parser.y"
                   { (yyval.uintmax_number) = UINTMAX_C(1024) * 1024U * 1024U; }
#line 3286 "conf_parser.c"
    break;

  case 59: /* port_number: NUMBER  */
#line 651 "conf_parser.y"
{
  if ((yyvsp[0].uintmax_number) > UINT16_MAX)
  {
    yyerror("Port out of range");
    YYERROR;
  }

  (yyval.unsigned_number) = (unsigned int)(yyvsp[0].uintmax_number);
}
#line 3300 "conf_parser.c"
    break;

  case 60: /* module_base_path_entry: MODULE_BASE_PATH '=' module_string ';'  */
#line 666 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    struct module_error_info error;
    if (module_config_set_base_path(conf_parser_ctx.module_config, (yyvsp[-1].string), &error) != MODULE_SUCCESS)
      conf_report_module_error(error.message);
  }
  io_free((yyvsp[-1].string));
}
#line 3314 "conf_parser.c"
    break;

  case 61: /* loadmodule_entry: LOADMODULE module_string module_attributes ';'  */
#line 681 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    struct module_error_info error;
    if (module_config_add(conf_parser_ctx.module_config, (yyvsp[-2].string), (module_flags_t)(yyvsp[-1].unsigned_number), &error) != MODULE_SUCCESS)
      conf_report_module_error(error.message);
  }
  io_free((yyvsp[-2].string));
}
#line 3328 "conf_parser.c"
    break;

  case 62: /* module_string: QSTRING  */
#line 693 "conf_parser.y"
{
  (yyval.string) = io_strdup((yyvsp[0].string));
}
#line 3336 "conf_parser.c"
    break;

  case 63: /* module_attributes: %empty  */
#line 698 "conf_parser.y"
{
  (yyval.unsigned_number) = 0;
}
#line 3344 "conf_parser.c"
    break;

  case 64: /* module_attributes: ':' module_attributes_items  */
#line 701 "conf_parser.y"
{
  (yyval.unsigned_number) = (yyvsp[0].unsigned_number);
}
#line 3352 "conf_parser.c"
    break;

  case 65: /* module_attributes_items: module_attributes_items ',' module_attributes_item  */
#line 706 "conf_parser.y"
{
  (yyval.unsigned_number) = (yyvsp[-2].unsigned_number) | (yyvsp[0].unsigned_number);
}
#line 3360 "conf_parser.c"
    break;

  case 66: /* module_attributes_items: module_attributes_item  */
#line 709 "conf_parser.y"
{
  (yyval.unsigned_number) = (yyvsp[0].unsigned_number);
}
#line 3368 "conf_parser.c"
    break;

  case 67: /* module_attributes_item: RESIDENT  */
#line 714 "conf_parser.y"
{
  (yyval.unsigned_number) = MODULE_FLAG_NO_DEACTIVATE;
}
#line 3376 "conf_parser.c"
    break;

  case 68: /* module_attributes_item: REQUIRED  */
#line 717 "conf_parser.y"
{
  (yyval.unsigned_number) = MODULE_FLAG_NO_REMOVE;
}
#line 3384 "conf_parser.c"
    break;

  case 85: /* serverinfo_tls_certificate_file: TLS_CERTIFICATE_FILE '=' QSTRING ';'  */
#line 744 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    io_free(ConfigServerInfo.tls_certificate_file);
    ConfigServerInfo.tls_certificate_file = io_strdup(yylval.string);
  }
}
#line 3396 "conf_parser.c"
    break;

  case 86: /* serverinfo_tls_private_key_file: TLS_PRIVATE_KEY_FILE '=' QSTRING ';'  */
#line 753 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    io_free(ConfigServerInfo.tls_private_key_file);
    ConfigServerInfo.tls_private_key_file = io_strdup(yylval.string);
  }
}
#line 3408 "conf_parser.c"
    break;

  case 87: /* serverinfo_name: NAME '=' QSTRING ';'  */
#line 762 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2 || ConfigServerInfo.name)
    break;

  if (!server_is_valid_name((yyvsp[-1].string)))
  {
    conf_report_error("Invalid serverinfo::name");
    YYABORT;
  }

  ConfigServerInfo.name = io_strdup((yyvsp[-1].string));
}
#line 3425 "conf_parser.c"
    break;

  case 88: /* serverinfo_sid: IRCD_SID '=' QSTRING ';'  */
#line 776 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2 || ConfigServerInfo.sid)
    break;

  if (!client_id_is_valid_sid((yyvsp[-1].string)))
  {
    conf_report_error("Invalid serverinfo::sid");
    YYABORT;
  }

  ConfigServerInfo.sid = io_strdup((yyvsp[-1].string));
}
#line 3442 "conf_parser.c"
    break;

  case 89: /* serverinfo_description: DESCRIPTION '=' QSTRING ';'  */
#line 790 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    io_free(ConfigServerInfo.description);
    ConfigServerInfo.description = io_strdup(yylval.string);
    strlcpy(me.info, ConfigServerInfo.description, sizeof(me.info));
  }
}
#line 3455 "conf_parser.c"
    break;

  case 90: /* serverinfo_network_name: NETWORK_NAME '=' QSTRING ';'  */
#line 800 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    char *p = strchr(yylval.string, ' ');

    if (p)
      *p = '\0';

    io_free(ConfigServerInfo.network_name);
    ConfigServerInfo.network_name = io_strdup(yylval.string);
  }
}
#line 3472 "conf_parser.c"
    break;

  case 91: /* serverinfo_network_description: NETWORK_DESCRIPTION '=' QSTRING ';'  */
#line 814 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  io_free(ConfigServerInfo.network_description);
  ConfigServerInfo.network_description = io_strdup(yylval.string);
}
#line 3484 "conf_parser.c"
    break;

  case 92: /* serverinfo_autoconnect: AUTOCONNECT '=' TBOOL ';'  */
#line 823 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    ConfigServerInfo.autoconnect = (yyvsp[-1].boolean);
}
#line 3493 "conf_parser.c"
    break;

  case 93: /* serverinfo_max_clients: MAX_CLIENTS '=' uint32_number ';'  */
#line 829 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  const uint32_t limit = ircd_get_max_clients_limit();
  if ((yyvsp[-1].uint32_number) == 0)
  {
    conf_report_warning("max_clients too low, setting to 1");
    ConfigServerInfo.max_clients = 1;
  }
  else if ((yyvsp[-1].uint32_number) > limit)
  {
    char buf[IRCD_BUFSIZE];

    snprintf(buf, sizeof(buf), "max_clients too high, setting to %" PRIu32, limit);
    conf_report_warning(buf);

    ConfigServerInfo.max_clients = limit;
  }
  else
    ConfigServerInfo.max_clients = (yyvsp[-1].uint32_number);
}
#line 3520 "conf_parser.c"
    break;

  case 94: /* serverinfo_max_nick_length: MAX_NICK_LENGTH '=' size_number ';'  */
#line 853 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  if ((yyvsp[-1].size_number) < 9)
  {
    conf_report_warning("max_nick_length too low, setting to 9");
    ConfigServerInfo.max_nick_length = 9;
  }
  else if ((yyvsp[-1].size_number) > NICKLEN)
  {
    char buf[IRCD_BUFSIZE];

    snprintf(buf, sizeof(buf), "max_nick_length too high, setting to %d", NICKLEN);
    conf_report_warning(buf);

    ConfigServerInfo.max_nick_length = NICKLEN;
  }
  else
    ConfigServerInfo.max_nick_length = (yyvsp[-1].size_number);
}
#line 3546 "conf_parser.c"
    break;

  case 95: /* serverinfo_motd_file: MOTD_FILE '=' QSTRING ';'  */
#line 876 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    io_free(ConfigServerInfo.motd_file);
    ConfigServerInfo.motd_file = io_strdup(yylval.string);
  }
}
#line 3558 "conf_parser.c"
    break;

  case 96: /* serverinfo_hub: HUB '=' TBOOL ';'  */
#line 885 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    ConfigServerInfo.hub = (yyvsp[-1].boolean);
}
#line 3567 "conf_parser.c"
    break;

  case 104: /* admin_name: NAME '=' QSTRING ';'  */
#line 903 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  io_free(ConfigAdminInfo.name);
  ConfigAdminInfo.name = io_strdup(yylval.string);
}
#line 3579 "conf_parser.c"
    break;

  case 105: /* admin_email: EMAIL '=' QSTRING ';'  */
#line 912 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  io_free(ConfigAdminInfo.email);
  ConfigAdminInfo.email = io_strdup(yylval.string);
}
#line 3591 "conf_parser.c"
    break;

  case 106: /* admin_description: DESCRIPTION '=' QSTRING ';'  */
#line 921 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  io_free(ConfigAdminInfo.description);
  ConfigAdminInfo.description = io_strdup(yylval.string);
}
#line 3603 "conf_parser.c"
    break;

  case 107: /* $@1: %empty  */
#line 934 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    conf_parser_reset();
}
#line 3612 "conf_parser.c"
    break;

  case 108: /* motd_entry: MOTD $@1 '{' motd_items '}' ';'  */
#line 938 "conf_parser.y"
{
  list_node_t *node;

  if (conf_parser_ctx.pass != 2)
    break;

  if (!block_state.file.buf[0])
    break;

  LIST_FOREACH(node, block_state.mask.list.head)
    motd_add(node->data, block_state.file.buf);
}
#line 3629 "conf_parser.c"
    break;

  case 114: /* motd_mask: MASK '=' QSTRING ';'  */
#line 955 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    list_add(io_strdup(yylval.string), list_make_node(), &block_state.mask.list);
}
#line 3638 "conf_parser.c"
    break;

  case 115: /* motd_file: T_FILE '=' QSTRING ';'  */
#line 961 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.file.buf, yylval.string, sizeof(block_state.file.buf));
}
#line 3647 "conf_parser.c"
    break;

  case 116: /* $@2: %empty  */
#line 971 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    conf_parser_reset();
}
#line 3656 "conf_parser.c"
    break;

  case 117: /* pseudo_entry: T_PSEUDO $@2 '{' pseudo_items '}' ';'  */
#line 975 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  const struct pseudo_spec spec =
  {
    .name = block_state.name.buf,
    .target = block_state.target.buf,
    .prepend = block_state.prepend.buf,
    .command = block_state.command.buf,
  };

  char message[IRCD_BUFSIZE];
  switch (pseudo_register(&spec))
  {
    case PSEUDO_CONFIG_SUCCESS:
    case PSEUDO_CONFIG_INCOMPLETE:
      break;
    case PSEUDO_CONFIG_INVALID_COMMAND:
      snprintf(message, sizeof(message), "Invalid pseudo::command: %s", spec.command);
      conf_report_error(message);
      break;
    case PSEUDO_CONFIG_INVALID_TARGET:
      conf_report_error("Invalid pseudo::target");
      break;
    case PSEUDO_CONFIG_INVALID_TEXT:
      conf_report_error("Pseudo name and prepend text cannot contain line breaks");
      break;
    case PSEUDO_CONFIG_ALREADY_REGISTERED:
      snprintf(message, sizeof(message), "Pseudo command %s is already registered", spec.command);
      conf_report_error(message);
      break;
  }
}
#line 3695 "conf_parser.c"
    break;

  case 125: /* pseudo_command: T_COMMAND '=' QSTRING ';'  */
#line 1014 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.command.buf, yylval.string, sizeof(block_state.command.buf));
}
#line 3704 "conf_parser.c"
    break;

  case 126: /* pseudo_name: NAME '=' QSTRING ';'  */
#line 1020 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.name.buf, yylval.string, sizeof(block_state.name.buf));
}
#line 3713 "conf_parser.c"
    break;

  case 127: /* pseudo_prepend: T_PREPEND '=' QSTRING ';'  */
#line 1026 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.prepend.buf, yylval.string, sizeof(block_state.prepend.buf));
}
#line 3722 "conf_parser.c"
    break;

  case 128: /* pseudo_target: T_TARGET '=' QSTRING ';'  */
#line 1032 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    if (strlen(yylval.string) >= sizeof(block_state.target.buf))
      conf_report_error("Invalid pseudo::target");
    else
      strlcpy(block_state.target.buf, yylval.string, sizeof(block_state.target.buf));
  }
}
#line 3736 "conf_parser.c"
    break;

  case 135: /* logging_use_logging: USE_LOGGING '=' TBOOL ';'  */
#line 1053 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    ConfigLog.use_logging = (yyvsp[-1].boolean);
    log_set_enabled(ConfigLog.use_logging);
  }
}
#line 3748 "conf_parser.c"
    break;

  case 136: /* $@3: %empty  */
#line 1062 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    conf_parser_reset();
}
#line 3757 "conf_parser.c"
    break;

  case 137: /* logging_file_entry: $@3 T_FILE '{' logging_file_items '}' ';'  */
#line 1066 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  if (block_state.type.value && block_state.file.buf[0])
    log_add(block_state.type.value, false, block_state.size.value,
            block_state.file.buf);
}
#line 3770 "conf_parser.c"
    break;

  case 144: /* logging_file_name: NAME '=' QSTRING ';'  */
#line 1082 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  strlcpy(block_state.file.buf, yylval.string, sizeof(block_state.file.buf));
}
#line 3781 "conf_parser.c"
    break;

  case 145: /* logging_file_size: T_SIZE '=' unsigned_sizespec ';'  */
#line 1090 "conf_parser.y"
{
  block_state.size.value = (yyvsp[-1].unsigned_number);
}
#line 3789 "conf_parser.c"
    break;

  case 146: /* logging_file_size: T_SIZE '=' T_UNLIMITED ';'  */
#line 1093 "conf_parser.y"
{
  block_state.size.value = 0;
}
#line 3797 "conf_parser.c"
    break;

  case 147: /* $@4: %empty  */
#line 1098 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.type.value = 0;
}
#line 3806 "conf_parser.c"
    break;

  case 149: /* logging_file_type_item: USER  */
#line 1104 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.type.value = LOG_TYPE_USER;
}
#line 3815 "conf_parser.c"
    break;

  case 150: /* logging_file_type_item: OPERATOR  */
#line 1108 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.type.value = LOG_TYPE_OPER;
}
#line 3824 "conf_parser.c"
    break;

  case 151: /* logging_file_type_item: XLINE  */
#line 1112 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.type.value = LOG_TYPE_XLINE;
}
#line 3833 "conf_parser.c"
    break;

  case 152: /* logging_file_type_item: RESV  */
#line 1116 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.type.value = LOG_TYPE_RESV;
}
#line 3842 "conf_parser.c"
    break;

  case 153: /* logging_file_type_item: T_DLINE  */
#line 1120 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.type.value = LOG_TYPE_DLINE;
}
#line 3851 "conf_parser.c"
    break;

  case 154: /* logging_file_type_item: KLINE  */
#line 1124 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.type.value = LOG_TYPE_KLINE;
}
#line 3860 "conf_parser.c"
    break;

  case 155: /* logging_file_type_item: KILL  */
#line 1128 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.type.value = LOG_TYPE_KILL;
}
#line 3869 "conf_parser.c"
    break;

  case 156: /* logging_file_type_item: T_DEBUG  */
#line 1132 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.type.value = LOG_TYPE_DEBUG;
}
#line 3878 "conf_parser.c"
    break;

  case 157: /* $@5: %empty  */
#line 1142 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  conf_parser_reset();
  block_state.oper_spec = oper_spec_defaults();
}
#line 3890 "conf_parser.c"
    break;

  case 158: /* oper_entry: OPERATOR $@5 '{' oper_items '}' ';'  */
#line 1149 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  struct oper_spec *const spec = &block_state.oper_spec;
  spec->name = block_state.name.buf;
  spec->password = block_state.rpass.buf;
  spec->tls_cert_fingerprint = block_state.cert.buf;
  spec->whois_text = block_state.whois.buf;
  spec->modes = block_state.modes.buf;
  spec->class_name = block_state.klass.buf;

  list_node_t *node;
  LIST_FOREACH(node, block_state.mask.list.head)
  {
    char *s = node->data;

    if (string_is_empty(s))
      continue;

    struct nuh_split nuh =
    {
      .nuhmask = s,
      .nickptr = NULL,
      .userptr = block_state.user.buf,
      .hostptr = block_state.host.buf,
      .nicksize = 0,
      .usersize = sizeof(block_state.user.buf),
      .hostsize = sizeof(block_state.host.buf)
    };

    nuh_split(&nuh);

    spec->user = block_state.user.buf;
    spec->host = block_state.host.buf;
    oper_add(spec);
  }
}
#line 3933 "conf_parser.c"
    break;

  case 172: /* oper_name: NAME '=' QSTRING ';'  */
#line 1202 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.name.buf, yylval.string, sizeof(block_state.name.buf));
}
#line 3942 "conf_parser.c"
    break;

  case 173: /* oper_user: USER '=' QSTRING ';'  */
#line 1208 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    list_add(io_strdup(yylval.string), list_make_node(), &block_state.mask.list);
}
#line 3951 "conf_parser.c"
    break;

  case 174: /* oper_password: PASSWORD '=' QSTRING ';'  */
#line 1214 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.rpass.buf, yylval.string, sizeof(block_state.rpass.buf));
}
#line 3960 "conf_parser.c"
    break;

  case 175: /* oper_whois: WHOIS '=' QSTRING ';'  */
#line 1220 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.whois.buf, yylval.string, sizeof(block_state.whois.buf));
}
#line 3969 "conf_parser.c"
    break;

  case 176: /* oper_encrypted: ENCRYPTED '=' TBOOL ';'  */
#line 1226 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  if ((yyvsp[-1].boolean))
    block_state.oper_spec.flags |= OPER_CONF_FLAG_ENCRYPTED_PASSWORD;
  else
    block_state.oper_spec.flags &= ~OPER_CONF_FLAG_ENCRYPTED_PASSWORD;
}
#line 3983 "conf_parser.c"
    break;

  case 177: /* oper_tls_certificate_fingerprint: TLS_CERTIFICATE_FINGERPRINT '=' QSTRING ';'  */
#line 1237 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.cert.buf, yylval.string, sizeof(block_state.cert.buf));
}
#line 3992 "conf_parser.c"
    break;

  case 178: /* oper_tls_connection_required: TLS_CONNECTION_REQUIRED '=' TBOOL ';'  */
#line 1243 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  if ((yyvsp[-1].boolean))
    block_state.oper_spec.flags |= OPER_CONF_FLAG_REQUIRE_TLS;
  else
    block_state.oper_spec.flags &= ~OPER_CONF_FLAG_REQUIRE_TLS;
}
#line 4006 "conf_parser.c"
    break;

  case 179: /* oper_class: CLASS '=' QSTRING ';'  */
#line 1254 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.klass.buf, yylval.string, sizeof(block_state.klass.buf));
}
#line 4015 "conf_parser.c"
    break;

  case 180: /* oper_umodes: T_UMODES '=' QSTRING ';'  */
#line 1260 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.modes.buf, yylval.string, sizeof(block_state.modes.buf));
}
#line 4024 "conf_parser.c"
    break;

  case 181: /* $@6: %empty  */
#line 1266 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.oper_spec.oper_privs = 0;
}
#line 4033 "conf_parser.c"
    break;

  case 185: /* oper_flags_item: KILL ':' REMOTE  */
#line 1273 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.oper_spec.oper_privs |= OPER_FLAG_KILL_REMOTE;
}
#line 4042 "conf_parser.c"
    break;

  case 186: /* oper_flags_item: KILL  */
#line 1277 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.oper_spec.oper_privs |= OPER_FLAG_KILL;
}
#line 4051 "conf_parser.c"
    break;

  case 187: /* oper_flags_item: CONNECT ':' REMOTE  */
#line 1281 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.oper_spec.oper_privs |= OPER_FLAG_CONNECT_REMOTE;
}
#line 4060 "conf_parser.c"
    break;

  case 188: /* oper_flags_item: CONNECT  */
#line 1285 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.oper_spec.oper_privs |= OPER_FLAG_CONNECT;
}
#line 4069 "conf_parser.c"
    break;

  case 189: /* oper_flags_item: SQUIT ':' REMOTE  */
#line 1289 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.oper_spec.oper_privs |= OPER_FLAG_SQUIT_REMOTE;
}
#line 4078 "conf_parser.c"
    break;

  case 190: /* oper_flags_item: SQUIT  */
#line 1293 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.oper_spec.oper_privs |= OPER_FLAG_SQUIT;
}
#line 4087 "conf_parser.c"
    break;

  case 191: /* oper_flags_item: KLINE  */
#line 1297 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.oper_spec.oper_privs |= OPER_FLAG_KLINE;
}
#line 4096 "conf_parser.c"
    break;

  case 192: /* oper_flags_item: UNKLINE  */
#line 1301 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.oper_spec.oper_privs |= OPER_FLAG_UNKLINE;
}
#line 4105 "conf_parser.c"
    break;

  case 193: /* oper_flags_item: T_DLINE  */
#line 1305 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.oper_spec.oper_privs |= OPER_FLAG_DLINE;
}
#line 4114 "conf_parser.c"
    break;

  case 194: /* oper_flags_item: T_UNDLINE  */
#line 1309 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.oper_spec.oper_privs |= OPER_FLAG_UNDLINE;
}
#line 4123 "conf_parser.c"
    break;

  case 195: /* oper_flags_item: XLINE  */
#line 1313 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.oper_spec.oper_privs |= OPER_FLAG_XLINE;
}
#line 4132 "conf_parser.c"
    break;

  case 196: /* oper_flags_item: T_UNXLINE  */
#line 1317 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.oper_spec.oper_privs |= OPER_FLAG_UNXLINE;
}
#line 4141 "conf_parser.c"
    break;

  case 197: /* oper_flags_item: DIE  */
#line 1321 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.oper_spec.oper_privs |= OPER_FLAG_DIE;
}
#line 4150 "conf_parser.c"
    break;

  case 198: /* oper_flags_item: T_RESTART  */
#line 1325 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.oper_spec.oper_privs |= OPER_FLAG_RESTART;
}
#line 4159 "conf_parser.c"
    break;

  case 199: /* oper_flags_item: REHASH ':' REMOTE  */
#line 1329 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.oper_spec.oper_privs |= OPER_FLAG_REHASH_REMOTE;
}
#line 4168 "conf_parser.c"
    break;

  case 200: /* oper_flags_item: REHASH  */
#line 1333 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.oper_spec.oper_privs |= OPER_FLAG_REHASH;
}
#line 4177 "conf_parser.c"
    break;

  case 201: /* oper_flags_item: ADMIN  */
#line 1337 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.oper_spec.oper_privs |= OPER_FLAG_ADMIN;
}
#line 4186 "conf_parser.c"
    break;

  case 202: /* oper_flags_item: T_GLOBOPS  */
#line 1341 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.oper_spec.oper_privs |= OPER_FLAG_GLOBOPS;
}
#line 4195 "conf_parser.c"
    break;

  case 203: /* oper_flags_item: T_LOCOPS  */
#line 1345 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.oper_spec.oper_privs |= OPER_FLAG_LOCOPS;
}
#line 4204 "conf_parser.c"
    break;

  case 204: /* oper_flags_item: REMOTEBAN  */
#line 1349 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.oper_spec.oper_privs |= OPER_FLAG_REMOTEBAN;
}
#line 4213 "conf_parser.c"
    break;

  case 205: /* oper_flags_item: MODULE  */
#line 1353 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.oper_spec.oper_privs |= OPER_FLAG_MODULE;
}
#line 4222 "conf_parser.c"
    break;

  case 206: /* oper_flags_item: NICK ':' RESV  */
#line 1357 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.oper_spec.oper_privs |= OPER_FLAG_NICK_RESV;
}
#line 4231 "conf_parser.c"
    break;

  case 207: /* oper_flags_item: JOIN ':' RESV  */
#line 1361 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.oper_spec.oper_privs |= OPER_FLAG_JOIN_RESV;
}
#line 4240 "conf_parser.c"
    break;

  case 208: /* oper_flags_item: RESV  */
#line 1365 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.oper_spec.oper_privs |= OPER_FLAG_RESV;
}
#line 4249 "conf_parser.c"
    break;

  case 209: /* oper_flags_item: T_UNRESV  */
#line 1369 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.oper_spec.oper_privs |= OPER_FLAG_UNRESV;
}
#line 4258 "conf_parser.c"
    break;

  case 210: /* oper_flags_item: CLOSE  */
#line 1373 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.oper_spec.oper_privs |= OPER_FLAG_CLOSE;
}
#line 4267 "conf_parser.c"
    break;

  case 211: /* oper_flags_item: MESSAGE ':' MASS  */
#line 1377 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.oper_spec.oper_privs |= OPER_FLAG_MESSAGE_MASS;
}
#line 4276 "conf_parser.c"
    break;

  case 212: /* oper_flags_item: BYPASS ':' INPUT_FLOOD  */
#line 1381 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.oper_spec.oper_privs |= OPER_FLAG_BYPASS_INPUT_FLOOD;
}
#line 4285 "conf_parser.c"
    break;

  case 213: /* $@7: %empty  */
#line 1391 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 1)
    break;

  conf_parser_reset();

  block_state.class_spec = class_spec_defaults();
}
#line 4298 "conf_parser.c"
    break;

  case 214: /* class_entry: CLASS $@7 '{' class_items '}' ';'  */
#line 1399 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 1)
    break;

  block_state.class_spec.name = block_state.klass.buf;
  class_configure(&block_state.class_spec);
}
#line 4310 "conf_parser.c"
    break;

  case 229: /* class_name: NAME '=' QSTRING ';'  */
#line 1422 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    strlcpy(block_state.klass.buf, yylval.string, sizeof(block_state.klass.buf));
}
#line 4319 "conf_parser.c"
    break;

  case 230: /* class_ping_time: PING_TIME '=' unsigned_timespec ';'  */
#line 1428 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    block_state.class_spec.ping_freq = (yyvsp[-1].unsigned_number);
}
#line 4328 "conf_parser.c"
    break;

  case 231: /* class_number_per_ip_local: NUMBER_PER_IP_LOCAL '=' unsigned_number ';'  */
#line 1434 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    block_state.class_spec.max_perip_local = (yyvsp[-1].unsigned_number);
}
#line 4337 "conf_parser.c"
    break;

  case 232: /* class_number_per_ip_global: NUMBER_PER_IP_GLOBAL '=' unsigned_number ';'  */
#line 1440 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    block_state.class_spec.max_perip_global = (yyvsp[-1].unsigned_number);
}
#line 4346 "conf_parser.c"
    break;

  case 233: /* class_max_channels: MAX_CHANNELS '=' unsigned_number ';'  */
#line 1446 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    block_state.class_spec.max_channels = (yyvsp[-1].unsigned_number);
}
#line 4355 "conf_parser.c"
    break;

  case 234: /* class_max_number: MAX_NUMBER '=' unsigned_number ';'  */
#line 1452 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    block_state.class_spec.max_total = (yyvsp[-1].unsigned_number);
}
#line 4364 "conf_parser.c"
    break;

  case 235: /* class_sendq: SENDQ '=' unsigned_sizespec ';'  */
#line 1458 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    block_state.class_spec.max_sendq = (yyvsp[-1].unsigned_number);
}
#line 4373 "conf_parser.c"
    break;

  case 236: /* class_recvq: T_RECVQ '=' unsigned_sizespec ';'  */
#line 1464 "conf_parser.y"
{
  /* Keep the last accepted value when the directive is repeated. */
  if (conf_parser_ctx.pass == 1)
    if ((yyvsp[-1].unsigned_number) >= CLIENT_FLOOD_MIN)
      block_state.class_spec.max_recvq = (yyvsp[-1].unsigned_number);
}
#line 4384 "conf_parser.c"
    break;

  case 237: /* class_cidr_bitlen_ipv4: CIDR_BITLEN_IPV4 '=' unsigned_number ';'  */
#line 1472 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    block_state.class_spec.cidr_bitlen_ipv4 = (yyvsp[-1].unsigned_number);
}
#line 4393 "conf_parser.c"
    break;

  case 238: /* class_cidr_bitlen_ipv6: CIDR_BITLEN_IPV6 '=' unsigned_number ';'  */
#line 1478 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    block_state.class_spec.cidr_bitlen_ipv6 = (yyvsp[-1].unsigned_number);
}
#line 4402 "conf_parser.c"
    break;

  case 239: /* class_number_per_cidr: NUMBER_PER_CIDR '=' unsigned_number ';'  */
#line 1484 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    block_state.class_spec.number_per_cidr = (yyvsp[-1].unsigned_number);
}
#line 4411 "conf_parser.c"
    break;

  case 240: /* $@8: %empty  */
#line 1493 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    conf_parser_reset();
}
#line 4420 "conf_parser.c"
    break;

  case 242: /* $@9: %empty  */
#line 1499 "conf_parser.y"
{
  block_state.flags.value = 0;
}
#line 4428 "conf_parser.c"
    break;

  case 246: /* listen_flags_item: T_TLS  */
#line 1505 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= LISTENER_TLS;
}
#line 4437 "conf_parser.c"
    break;

  case 247: /* listen_flags_item: T_SERVER  */
#line 1509 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
   block_state.flags.value |= LISTENER_SERVER;
}
#line 4446 "conf_parser.c"
    break;

  case 248: /* listen_flags_item: CLIENT  */
#line 1513 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
   block_state.flags.value |= LISTENER_CLIENT;
}
#line 4455 "conf_parser.c"
    break;

  case 249: /* listen_flags_item: DEFER  */
#line 1517 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
   block_state.flags.value |= LISTENER_DEFER;
}
#line 4464 "conf_parser.c"
    break;

  case 257: /* $@10: %empty  */
#line 1525 "conf_parser.y"
                                 { conf_parser_reset(); }
#line 4470 "conf_parser.c"
    break;

  case 261: /* port_item: port_number  */
#line 1530 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    _conf_parser_add_listeners((uint16_t)(yyvsp[0].unsigned_number), (uint16_t)(yyvsp[0].unsigned_number), block_state.addr.buf, block_state.flags.value);
}
#line 4479 "conf_parser.c"
    break;

  case 262: /* port_item: port_number TWODOTS port_number  */
#line 1534 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    _conf_parser_add_listeners((uint16_t)(yyvsp[-2].unsigned_number), (uint16_t)(yyvsp[0].unsigned_number), block_state.addr.buf, block_state.flags.value);
}
#line 4488 "conf_parser.c"
    break;

  case 263: /* listen_address: IP '=' QSTRING ';'  */
#line 1540 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.addr.buf, yylval.string, sizeof(block_state.addr.buf));
}
#line 4497 "conf_parser.c"
    break;

  case 264: /* listen_host: HOST '=' QSTRING ';'  */
#line 1546 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.addr.buf, yylval.string, sizeof(block_state.addr.buf));
}
#line 4506 "conf_parser.c"
    break;

  case 265: /* $@11: %empty  */
#line 1556 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    conf_parser_reset();
}
#line 4515 "conf_parser.c"
    break;

  case 266: /* auth_entry: IRCD_AUTH $@11 '{' auth_items '}' ';'  */
#line 1560 "conf_parser.y"
{
  struct conf_auth *auth = NULL;
  list_node_t *node;

  if (conf_parser_ctx.pass != 2)
    break;

  LIST_FOREACH(node, block_state.mask.list.head)
  {
    char *const mask = node->data;

    if (string_is_empty(mask))
      continue;

    struct nuh_split nuh =
    {
      .nuhmask = mask,
      .nickptr = NULL,
      .userptr = block_state.user.buf,
      .hostptr = block_state.host.buf,
      .nicksize = 0,
      .usersize = sizeof(block_state.user.buf),
      .hostsize = sizeof(block_state.host.buf)
    };

    nuh_split(&nuh);

    if (auth)
    {
      if (!conf_auth_add_rule(auth, block_state.user.buf, block_state.host.buf))
        conf_report_error("Unable to add auth rule");

      continue;
    }

    const struct conf_auth_spec spec =
    {
      .user = block_state.user.buf,
      .host = block_state.host.buf,
      .password = block_state.rpass.buf,
      .spoof = block_state.name.buf,
      .class_name = block_state.klass.buf,
      .flags = block_state.flags.value
    };

    auth = conf_auth_add(&spec);
    if (auth == NULL)
      conf_report_error("Unable to add auth block");
  }
}
#line 4570 "conf_parser.c"
    break;

  case 276: /* auth_user: USER '=' QSTRING ';'  */
#line 1621 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    list_add(io_strdup(yylval.string), list_make_node(), &block_state.mask.list);
}
#line 4579 "conf_parser.c"
    break;

  case 277: /* auth_passwd: PASSWORD '=' QSTRING ';'  */
#line 1627 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.rpass.buf, yylval.string, sizeof(block_state.rpass.buf));
}
#line 4588 "conf_parser.c"
    break;

  case 278: /* auth_class: CLASS '=' QSTRING ';'  */
#line 1633 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.klass.buf, yylval.string, sizeof(block_state.klass.buf));
}
#line 4597 "conf_parser.c"
    break;

  case 279: /* auth_encrypted: ENCRYPTED '=' TBOOL ';'  */
#line 1639 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    if ((yyvsp[-1].boolean))
      block_state.flags.value |= CONF_AUTH_FLAG_ENCRYPTED_PASSWORD;
    else
      block_state.flags.value &= ~CONF_AUTH_FLAG_ENCRYPTED_PASSWORD;
  }
}
#line 4611 "conf_parser.c"
    break;

  case 280: /* $@12: %empty  */
#line 1650 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value &= CONF_AUTH_FLAG_ENCRYPTED_PASSWORD;
}
#line 4620 "conf_parser.c"
    break;

  case 284: /* auth_flags_item: EXCEED_LIMIT  */
#line 1658 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CONF_AUTH_FLAG_EXEMPT_LIMITS;
}
#line 4629 "conf_parser.c"
    break;

  case 285: /* auth_flags_item: KLINE_EXEMPT  */
#line 1662 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CONF_AUTH_FLAG_EXEMPT_KLINE;
}
#line 4638 "conf_parser.c"
    break;

  case 286: /* auth_flags_item: XLINE_EXEMPT  */
#line 1666 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CONF_AUTH_FLAG_EXEMPT_XLINE;
}
#line 4647 "conf_parser.c"
    break;

  case 287: /* auth_flags_item: NEED_IDENT  */
#line 1670 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CONF_AUTH_FLAG_REQUIRE_IDENT;
}
#line 4656 "conf_parser.c"
    break;

  case 288: /* auth_flags_item: CAN_FLOOD  */
#line 1674 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CONF_AUTH_FLAG_CAN_FLOOD;
}
#line 4665 "conf_parser.c"
    break;

  case 289: /* auth_flags_item: NO_TILDE  */
#line 1678 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CONF_AUTH_FLAG_NO_TILDE;
}
#line 4674 "conf_parser.c"
    break;

  case 290: /* auth_flags_item: RESV_EXEMPT  */
#line 1682 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CONF_AUTH_FLAG_EXEMPT_RESV;
}
#line 4683 "conf_parser.c"
    break;

  case 291: /* auth_flags_item: T_WEBIRC  */
#line 1686 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CONF_AUTH_FLAG_WEBIRC;
}
#line 4692 "conf_parser.c"
    break;

  case 292: /* auth_flags_item: NEED_PASSWORD  */
#line 1690 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CONF_AUTH_FLAG_REJECT_PASSWORD_MISMATCH;
}
#line 4701 "conf_parser.c"
    break;

  case 293: /* auth_spoof: SPOOF '=' QSTRING ';'  */
#line 1696 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  if (hostname_is_valid(yylval.string))
    strlcpy(block_state.name.buf, yylval.string, sizeof(block_state.name.buf));
  else
    conf_report_warning("Invalid auth::spoof; ignoring value");
}
#line 4715 "conf_parser.c"
    break;

  case 294: /* $@13: %empty  */
#line 1710 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  conf_parser_reset();
  strlcpy(block_state.rpass.buf, IRCD_DEFAULT_REASON, sizeof(block_state.rpass.buf));
}
#line 4727 "conf_parser.c"
    break;

  case 295: /* resv_entry: RESV $@13 '{' resv_items '}' ';'  */
#line 1717 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  const struct conf_resv_spec spec =
  {
    .mask = block_state.name.buf,
    .reason = block_state.rpass.buf,
    .exemptions = &block_state.mask.list,
    .origin = CONF_RESV_ORIGIN_CONFIG
  };
  if (conf_resv_add(&spec) == NULL)
    conf_report_error("Unable to add reservation");
}
#line 4746 "conf_parser.c"
    break;

  case 302: /* resv_mask: MASK '=' QSTRING ';'  */
#line 1736 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.name.buf, yylval.string, sizeof(block_state.name.buf));
}
#line 4755 "conf_parser.c"
    break;

  case 303: /* resv_reason: REASON '=' QSTRING ';'  */
#line 1742 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.rpass.buf, yylval.string, sizeof(block_state.rpass.buf));
}
#line 4764 "conf_parser.c"
    break;

  case 304: /* resv_exempt: EXEMPT '=' QSTRING ';'  */
#line 1748 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    list_add(io_strdup(yylval.string), list_make_node(), &block_state.mask.list);
}
#line 4773 "conf_parser.c"
    break;

  case 310: /* service_name: NAME '=' QSTRING ';'  */
#line 1763 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  service_add(yylval.string);
}
#line 4784 "conf_parser.c"
    break;

  case 311: /* $@14: %empty  */
#line 1775 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  conf_parser_reset();

  block_state.shared_spec = shared_spec_defaults();
}
#line 4797 "conf_parser.c"
    break;

  case 312: /* shared_entry: T_SHARED $@14 '{' shared_items '}' ';'  */
#line 1783 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  if (!shared_add(&block_state.shared_spec))
    conf_report_error("Invalid shared block");
}
#line 4809 "conf_parser.c"
    break;

  case 319: /* shared_name: NAME '=' QSTRING ';'  */
#line 1795 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    strlcpy(block_state.name.buf, yylval.string, sizeof(block_state.name.buf));
    block_state.shared_spec.server = block_state.name.buf;
  }
}
#line 4821 "conf_parser.c"
    break;

  case 320: /* shared_user: USER '=' QSTRING ';'  */
#line 1804 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    struct nuh_split nuh =
    {
      .nuhmask = yylval.string,
      .nickptr = NULL,
      .userptr = block_state.user.buf,
      .hostptr = block_state.host.buf,
      .nicksize = 0,
      .usersize = sizeof(block_state.user.buf),
      .hostsize = sizeof(block_state.host.buf)
    };

    nuh_split(&nuh);
    block_state.shared_spec.user = block_state.user.buf;
    block_state.shared_spec.host = block_state.host.buf;
  }
}
#line 4845 "conf_parser.c"
    break;

  case 321: /* $@15: %empty  */
#line 1825 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.shared_spec.type = 0;
}
#line 4854 "conf_parser.c"
    break;

  case 325: /* shared_type_item: KLINE  */
#line 1832 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.shared_spec.type |= SHARED_KLINE;
}
#line 4863 "conf_parser.c"
    break;

  case 326: /* shared_type_item: UNKLINE  */
#line 1836 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.shared_spec.type |= SHARED_UNKLINE;
}
#line 4872 "conf_parser.c"
    break;

  case 327: /* shared_type_item: T_DLINE  */
#line 1840 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.shared_spec.type |= SHARED_DLINE;
}
#line 4881 "conf_parser.c"
    break;

  case 328: /* shared_type_item: T_UNDLINE  */
#line 1844 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.shared_spec.type |= SHARED_UNDLINE;
}
#line 4890 "conf_parser.c"
    break;

  case 329: /* shared_type_item: XLINE  */
#line 1848 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.shared_spec.type |= SHARED_XLINE;
}
#line 4899 "conf_parser.c"
    break;

  case 330: /* shared_type_item: T_UNXLINE  */
#line 1852 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.shared_spec.type |= SHARED_UNXLINE;
}
#line 4908 "conf_parser.c"
    break;

  case 331: /* shared_type_item: REHASH  */
#line 1856 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.shared_spec.type |= SHARED_REHASH;
}
#line 4917 "conf_parser.c"
    break;

  case 332: /* shared_type_item: RESV  */
#line 1860 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.shared_spec.type |= SHARED_RESV;
}
#line 4926 "conf_parser.c"
    break;

  case 333: /* shared_type_item: T_UNRESV  */
#line 1864 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.shared_spec.type |= SHARED_UNRESV;
}
#line 4935 "conf_parser.c"
    break;

  case 334: /* shared_type_item: T_LOCOPS  */
#line 1868 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.shared_spec.type |= SHARED_LOCOPS;
}
#line 4944 "conf_parser.c"
    break;

  case 335: /* shared_type_item: T_ALL  */
#line 1872 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.shared_spec.type = SHARED_ALL;
}
#line 4953 "conf_parser.c"
    break;

  case 336: /* $@16: %empty  */
#line 1882 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  conf_parser_reset();

  block_state.cluster_spec = cluster_spec_defaults();
}
#line 4966 "conf_parser.c"
    break;

  case 337: /* cluster_entry: T_CLUSTER $@16 '{' cluster_items '}' ';'  */
#line 1890 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  if (!cluster_add(&block_state.cluster_spec))
    conf_report_error("Invalid cluster block");
}
#line 4978 "conf_parser.c"
    break;

  case 343: /* cluster_name: NAME '=' QSTRING ';'  */
#line 1902 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    strlcpy(block_state.name.buf, yylval.string, sizeof(block_state.name.buf));
    block_state.cluster_spec.server = block_state.name.buf;
  }
}
#line 4990 "conf_parser.c"
    break;

  case 344: /* $@17: %empty  */
#line 1911 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.cluster_spec.type = 0;
}
#line 4999 "conf_parser.c"
    break;

  case 348: /* cluster_type_item: KLINE  */
#line 1918 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.cluster_spec.type |= CLUSTER_KLINE;
}
#line 5008 "conf_parser.c"
    break;

  case 349: /* cluster_type_item: UNKLINE  */
#line 1922 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.cluster_spec.type |= CLUSTER_UNKLINE;
}
#line 5017 "conf_parser.c"
    break;

  case 350: /* cluster_type_item: T_DLINE  */
#line 1926 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.cluster_spec.type |= CLUSTER_DLINE;
}
#line 5026 "conf_parser.c"
    break;

  case 351: /* cluster_type_item: T_UNDLINE  */
#line 1930 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.cluster_spec.type |= CLUSTER_UNDLINE;
}
#line 5035 "conf_parser.c"
    break;

  case 352: /* cluster_type_item: XLINE  */
#line 1934 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.cluster_spec.type |= CLUSTER_XLINE;
}
#line 5044 "conf_parser.c"
    break;

  case 353: /* cluster_type_item: T_UNXLINE  */
#line 1938 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.cluster_spec.type |= CLUSTER_UNXLINE;
}
#line 5053 "conf_parser.c"
    break;

  case 354: /* cluster_type_item: RESV  */
#line 1942 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.cluster_spec.type |= CLUSTER_RESV;
}
#line 5062 "conf_parser.c"
    break;

  case 355: /* cluster_type_item: T_UNRESV  */
#line 1946 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.cluster_spec.type |= CLUSTER_UNRESV;
}
#line 5071 "conf_parser.c"
    break;

  case 356: /* cluster_type_item: T_LOCOPS  */
#line 1950 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.cluster_spec.type |= CLUSTER_LOCOPS;
}
#line 5080 "conf_parser.c"
    break;

  case 357: /* cluster_type_item: T_ALL  */
#line 1954 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.cluster_spec.type = CLUSTER_ALL;
}
#line 5089 "conf_parser.c"
    break;

  case 358: /* $@18: %empty  */
#line 1964 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  conf_parser_reset();
  block_state.connect_spec = connect_spec_defaults();
}
#line 5101 "conf_parser.c"
    break;

  case 359: /* connect_entry: CONNECT $@18 '{' connect_items '}' ';'  */
#line 1971 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  struct connect_spec *const spec = &block_state.connect_spec;
  spec->name = block_state.name.buf;
  spec->host = block_state.host.buf;
  spec->accept_password = block_state.connect_accept_password;
  spec->send_password = block_state.connect_send_password;
  spec->tls_cert_fingerprint = block_state.cert.buf;
  spec->bind_address = block_state.bind.buf;
  spec->class_name = block_state.klass.buf;
  spec->hub_masks = &block_state.hub.list;
  spec->leaf_masks = &block_state.leaf.list;

  const connect_config_result_t result = connect_add(spec);
  switch (result)
  {
    case CONNECT_CONFIG_SUCCESS:
    case CONNECT_CONFIG_INCOMPLETE:
      break;
    case CONNECT_CONFIG_INVALID_NAME:
    case CONNECT_CONFIG_INVALID_HOST:
      conf_report_warning(connect_config_result_to_string(result));
      break;
    case CONNECT_CONFIG_PASSWORD_LEADING_COLON:
    case CONNECT_CONFIG_PASSWORD_SPACE:
    case CONNECT_CONFIG_PASSWORD_LINE_BREAK:
    case CONNECT_CONFIG_PASSWORD_TOO_LONG:
    case CONNECT_CONFIG_INVALID_ADDRESS_FAMILY:
    case CONNECT_CONFIG_INVALID_TIMEOUT:
    case CONNECT_CONFIG_INVALID_BIND_ADDRESS:
    case CONNECT_CONFIG_BIND_FAMILY_MISMATCH:
    case CONNECT_CONFIG_INVALID_FLAGS:
    case CONNECT_CONFIG_INVALID_MASK:
      conf_report_error(connect_config_result_to_string(result));
      break;
  }
}
#line 5145 "conf_parser.c"
    break;

  case 378: /* connect_name: NAME '=' QSTRING ';'  */
#line 2030 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.name.buf, yylval.string, sizeof(block_state.name.buf));
}
#line 5154 "conf_parser.c"
    break;

  case 379: /* connect_host: HOST '=' QSTRING ';'  */
#line 2036 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.host.buf, yylval.string, sizeof(block_state.host.buf));
}
#line 5163 "conf_parser.c"
    break;

  case 380: /* connect_timeout: TIMEOUT '=' uint32_timespec ';'  */
#line 2042 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.connect_spec.timeout = (yyvsp[-1].uint32_number);
}
#line 5172 "conf_parser.c"
    break;

  case 381: /* connect_retry_delay: RETRY_DELAY '=' uintmax_timespec ';'  */
#line 2048 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.connect_spec.retry_delay_sec = (yyvsp[-1].uintmax_number);
}
#line 5181 "conf_parser.c"
    break;

  case 382: /* connect_bind: T_BIND '=' QSTRING ';'  */
#line 2054 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.bind.buf, yylval.string, sizeof(block_state.bind.buf));
}
#line 5190 "conf_parser.c"
    break;

  case 383: /* connect_send_password: SEND_PASSWORD '=' QSTRING ';'  */
#line 2060 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  _conf_parser_set_connect_password(&block_state.connect_send_password, yylval.string);
}
#line 5201 "conf_parser.c"
    break;

  case 384: /* connect_accept_password: ACCEPT_PASSWORD '=' QSTRING ';'  */
#line 2068 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  _conf_parser_set_connect_password(&block_state.connect_accept_password, yylval.string);
}
#line 5212 "conf_parser.c"
    break;

  case 385: /* connect_tls_certificate_fingerprint: TLS_CERTIFICATE_FINGERPRINT '=' QSTRING ';'  */
#line 2076 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.cert.buf, yylval.string, sizeof(block_state.cert.buf));
}
#line 5221 "conf_parser.c"
    break;

  case 386: /* connect_port: PORT '=' port_number ';'  */
#line 2082 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.connect_spec.port = (uint16_t)(yyvsp[-1].unsigned_number);
}
#line 5230 "conf_parser.c"
    break;

  case 387: /* connect_aftype: AFTYPE '=' T_IPV4 ';'  */
#line 2088 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.connect_spec.address_family = AF_INET;
}
#line 5239 "conf_parser.c"
    break;

  case 388: /* connect_aftype: AFTYPE '=' T_IPV6 ';'  */
#line 2092 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.connect_spec.address_family = AF_INET6;
}
#line 5248 "conf_parser.c"
    break;

  case 389: /* $@19: %empty  */
#line 2098 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.connect_spec.flags &= CONNECT_FLAG_ENCRYPTED_PASSWORD;
}
#line 5257 "conf_parser.c"
    break;

  case 393: /* connect_flags_item: AUTOCONN  */
#line 2105 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.connect_spec.flags |= CONNECT_FLAG_ALLOW_AUTO_CONN;
}
#line 5266 "conf_parser.c"
    break;

  case 394: /* connect_flags_item: T_TLS  */
#line 2109 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.connect_spec.flags |= CONNECT_FLAG_USE_TLS;
}
#line 5275 "conf_parser.c"
    break;

  case 395: /* connect_encrypted: ENCRYPTED '=' TBOOL ';'  */
#line 2115 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    if ((yyvsp[-1].boolean))
      block_state.connect_spec.flags |= CONNECT_FLAG_ENCRYPTED_PASSWORD;
    else
      block_state.connect_spec.flags &= ~CONNECT_FLAG_ENCRYPTED_PASSWORD;
  }
}
#line 5289 "conf_parser.c"
    break;

  case 396: /* connect_hub_mask: HUB_MASK '=' QSTRING ';'  */
#line 2126 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    list_add(io_strdup(yylval.string), list_make_node(), &block_state.hub.list);
}
#line 5298 "conf_parser.c"
    break;

  case 397: /* connect_leaf_mask: LEAF_MASK '=' QSTRING ';'  */
#line 2132 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    list_add(io_strdup(yylval.string), list_make_node(), &block_state.leaf.list);
}
#line 5307 "conf_parser.c"
    break;

  case 398: /* connect_class: CLASS '=' QSTRING ';'  */
#line 2138 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.klass.buf, yylval.string, sizeof(block_state.klass.buf));
}
#line 5316 "conf_parser.c"
    break;

  case 399: /* $@20: %empty  */
#line 2148 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    conf_parser_reset();
}
#line 5325 "conf_parser.c"
    break;

  case 400: /* kill_entry: KILL $@20 '{' kill_items '}' ';'  */
#line 2152 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  if (!block_state.user.buf[0] ||
      !block_state.host.buf[0])
    break;

  const struct conf_kill_spec spec =
  {
    .user = block_state.user.buf,
    .host = block_state.host.buf,
    .reason = block_state.rpass.buf[0] ? block_state.rpass.buf : IRCD_DEFAULT_REASON,
    .origin = CONF_KILL_ORIGIN_CONFIG
  };

  if (conf_kill_add(&spec) == NULL)
    conf_report_error("Unable to add K-line");
}
#line 5349 "conf_parser.c"
    break;

  case 406: /* kill_user: USER '=' QSTRING ';'  */
#line 2176 "conf_parser.y"
{

  if (conf_parser_ctx.pass == 2)
  {
    struct nuh_split nuh =
    {
      .nuhmask = yylval.string,
      .nickptr = NULL,
      .userptr = block_state.user.buf,
      .hostptr = block_state.host.buf,
      .nicksize = 0,
      .usersize = sizeof(block_state.user.buf),
      .hostsize = sizeof(block_state.host.buf)
    };

    nuh_split(&nuh);
  }
}
#line 5372 "conf_parser.c"
    break;

  case 407: /* kill_reason: REASON '=' QSTRING ';'  */
#line 2196 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.rpass.buf, yylval.string, sizeof(block_state.rpass.buf));
}
#line 5381 "conf_parser.c"
    break;

  case 408: /* $@21: %empty  */
#line 2206 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    conf_parser_reset();
}
#line 5390 "conf_parser.c"
    break;

  case 409: /* deny_entry: DENY $@21 '{' deny_items '}' ';'  */
#line 2210 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  if (!block_state.addr.buf[0])
    break;

  const struct conf_deny_spec spec =
  {
    .prefix = block_state.addr.buf,
    .reason = block_state.rpass.buf[0] ? block_state.rpass.buf : IRCD_DEFAULT_REASON,
    .origin = CONF_DENY_ORIGIN_CONFIG
  };

  if (conf_deny_add(&spec) == NULL)
    conf_report_error("Unable to add D-line");
}
#line 5412 "conf_parser.c"
    break;

  case 415: /* deny_ip: IP '=' QSTRING ';'  */
#line 2232 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.addr.buf, yylval.string, sizeof(block_state.addr.buf));
}
#line 5421 "conf_parser.c"
    break;

  case 416: /* deny_reason: REASON '=' QSTRING ';'  */
#line 2238 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.rpass.buf, yylval.string, sizeof(block_state.rpass.buf));
}
#line 5430 "conf_parser.c"
    break;

  case 422: /* exempt_ip: IP '=' QSTRING ';'  */
#line 2253 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  if (conf_exempt_add(yylval.string) == NULL)
    conf_report_error("Unable to add D-line exemption");
}
#line 5442 "conf_parser.c"
    break;

  case 423: /* $@22: %empty  */
#line 2266 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    conf_parser_reset();
}
#line 5451 "conf_parser.c"
    break;

  case 424: /* gecos_entry: GECOS $@22 '{' gecos_items '}' ';'  */
#line 2270 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  const struct conf_gecos_spec spec =
  {
    .mask = block_state.name.buf,
    .reason = block_state.rpass.buf[0] ? block_state.rpass.buf : IRCD_DEFAULT_REASON,
    .origin = CONF_GECOS_ORIGIN_CONFIG
  };
  if (conf_gecos_add(&spec) == NULL)
    conf_report_error("Unable to add X-line");
}
#line 5469 "conf_parser.c"
    break;

  case 430: /* gecos_name: NAME '=' QSTRING ';'  */
#line 2288 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.name.buf, yylval.string, sizeof(block_state.name.buf));
}
#line 5478 "conf_parser.c"
    break;

  case 431: /* gecos_reason: REASON '=' QSTRING ';'  */
#line 2294 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.rpass.buf, yylval.string, sizeof(block_state.rpass.buf));
}
#line 5487 "conf_parser.c"
    break;

  case 475: /* general_away_count: AWAY_COUNT '=' unsigned_number ';'  */
#line 2349 "conf_parser.y"
{
  ConfigGeneral.away_count = (yyvsp[-1].unsigned_number);
}
#line 5495 "conf_parser.c"
    break;

  case 476: /* general_away_time: AWAY_TIME '=' uintmax_timespec ';'  */
#line 2354 "conf_parser.y"
{
  ConfigGeneral.away_time = (yyvsp[-1].uintmax_number);
}
#line 5503 "conf_parser.c"
    break;

  case 477: /* general_max_monitor: MAX_MONITOR '=' unsigned_number ';'  */
#line 2359 "conf_parser.y"
{
  ConfigGeneral.max_monitor = (yyvsp[-1].unsigned_number);
}
#line 5511 "conf_parser.c"
    break;

  case 478: /* general_whowas_history_length: WHOWAS_HISTORY_LENGTH '=' unsigned_number ';'  */
#line 2364 "conf_parser.y"
{
  ConfigGeneral.whowas_history_length = (yyvsp[-1].unsigned_number);
}
#line 5519 "conf_parser.c"
    break;

  case 479: /* general_dline_min_cidr: DLINE_MIN_CIDR '=' unsigned_number ';'  */
#line 2369 "conf_parser.y"
{
  ConfigGeneral.dline_min_cidr = (yyvsp[-1].unsigned_number);
}
#line 5527 "conf_parser.c"
    break;

  case 480: /* general_dline_min_cidr6: DLINE_MIN_CIDR6 '=' unsigned_number ';'  */
#line 2374 "conf_parser.y"
{
  ConfigGeneral.dline_min_cidr6 = (yyvsp[-1].unsigned_number);
}
#line 5535 "conf_parser.c"
    break;

  case 481: /* general_kline_min_cidr: KLINE_MIN_CIDR '=' unsigned_number ';'  */
#line 2379 "conf_parser.y"
{
  ConfigGeneral.kline_min_cidr = (yyvsp[-1].unsigned_number);
}
#line 5543 "conf_parser.c"
    break;

  case 482: /* general_kline_min_cidr6: KLINE_MIN_CIDR6 '=' unsigned_number ';'  */
#line 2384 "conf_parser.y"
{
  ConfigGeneral.kline_min_cidr6 = (yyvsp[-1].unsigned_number);
}
#line 5551 "conf_parser.c"
    break;

  case 483: /* general_kill_chase_time_limit: KILL_CHASE_TIME_LIMIT '=' uintmax_timespec ';'  */
#line 2389 "conf_parser.y"
{
  ConfigGeneral.kill_chase_time_limit = (yyvsp[-1].uintmax_number);
}
#line 5559 "conf_parser.c"
    break;

  case 484: /* general_max_nick_time: MAX_NICK_TIME '=' uintmax_timespec ';'  */
#line 2394 "conf_parser.y"
{
  ConfigGeneral.max_nick_time = (yyvsp[-1].uintmax_number);
}
#line 5567 "conf_parser.c"
    break;

  case 485: /* general_max_nick_changes: MAX_NICK_CHANGES '=' unsigned_number ';'  */
#line 2399 "conf_parser.y"
{
  ConfigGeneral.max_nick_changes = (yyvsp[-1].unsigned_number);
}
#line 5575 "conf_parser.c"
    break;

  case 486: /* general_max_accept: MAX_ACCEPT '=' unsigned_number ';'  */
#line 2404 "conf_parser.y"
{
  ConfigGeneral.max_accept = (yyvsp[-1].unsigned_number);
}
#line 5583 "conf_parser.c"
    break;

  case 487: /* general_max_away_length: MAX_AWAY_LENGTH '=' size_number ';'  */
#line 2409 "conf_parser.y"
{
  if ((yyvsp[-1].size_number) < 1 || (yyvsp[-1].size_number) > AWAYLEN)
    ConfigGeneral.max_away_length = AWAYLEN;
  else
    ConfigGeneral.max_away_length = (yyvsp[-1].size_number);
}
#line 5594 "conf_parser.c"
    break;

  case 488: /* general_anti_spam_exit_message_time: ANTI_SPAM_EXIT_MESSAGE_TIME '=' uintmax_timespec ';'  */
#line 2417 "conf_parser.y"
{
  ConfigGeneral.anti_spam_exit_message_time = (yyvsp[-1].uintmax_number);
}
#line 5602 "conf_parser.c"
    break;

  case 489: /* general_ts_warn_delta: TS_WARN_DELTA '=' uintmax_timespec ';'  */
#line 2422 "conf_parser.y"
{
  ConfigGeneral.ts_warn_delta = (yyvsp[-1].uintmax_number);
}
#line 5610 "conf_parser.c"
    break;

  case 490: /* general_ts_max_delta: TS_MAX_DELTA '=' uintmax_timespec ';'  */
#line 2427 "conf_parser.y"
{
  ConfigGeneral.ts_max_delta = (yyvsp[-1].uintmax_number);
}
#line 5618 "conf_parser.c"
    break;

  case 491: /* general_invisible_on_connect: INVISIBLE_ON_CONNECT '=' TBOOL ';'  */
#line 2432 "conf_parser.y"
{
  ConfigGeneral.invisible_on_connect = (yyvsp[-1].boolean);
}
#line 5626 "conf_parser.c"
    break;

  case 492: /* general_warn_no_connect_block: WARN_NO_CONNECT_BLOCK '=' TBOOL ';'  */
#line 2437 "conf_parser.y"
{
  ConfigGeneral.warn_no_connect_block = (yyvsp[-1].boolean);
}
#line 5634 "conf_parser.c"
    break;

  case 493: /* general_stats_e_disabled: STATS_E_DISABLED '=' TBOOL ';'  */
#line 2442 "conf_parser.y"
{
  ConfigGeneral.stats_e_disabled = (yyvsp[-1].boolean);
}
#line 5642 "conf_parser.c"
    break;

  case 494: /* general_stats_u_oper_only: STATS_U_OPER_ONLY '=' TBOOL ';'  */
#line 2447 "conf_parser.y"
{
  ConfigGeneral.stats_u_oper_only = (yyvsp[-1].boolean);
}
#line 5650 "conf_parser.c"
    break;

  case 495: /* general_pace_wait: PACE_WAIT '=' uintmax_timespec ';'  */
#line 2452 "conf_parser.y"
{
  ConfigGeneral.pace_wait = (yyvsp[-1].uintmax_number);
}
#line 5658 "conf_parser.c"
    break;

  case 496: /* general_caller_id_wait: CALLER_ID_WAIT '=' uintmax_timespec ';'  */
#line 2457 "conf_parser.y"
{
  ConfigGeneral.caller_id_wait = (yyvsp[-1].uintmax_number);
}
#line 5666 "conf_parser.c"
    break;

  case 497: /* general_opers_bypass_callerid: OPERS_BYPASS_CALLERID '=' TBOOL ';'  */
#line 2462 "conf_parser.y"
{
  ConfigGeneral.opers_bypass_callerid = (yyvsp[-1].boolean);
}
#line 5674 "conf_parser.c"
    break;

  case 498: /* general_pace_wait_simple: PACE_WAIT_SIMPLE '=' uintmax_timespec ';'  */
#line 2467 "conf_parser.y"
{
  ConfigGeneral.pace_wait_simple = (yyvsp[-1].uintmax_number);
}
#line 5682 "conf_parser.c"
    break;

  case 499: /* general_short_motd: SHORT_MOTD '=' TBOOL ';'  */
#line 2472 "conf_parser.y"
{
  ConfigGeneral.short_motd = (yyvsp[-1].boolean);
}
#line 5690 "conf_parser.c"
    break;

  case 500: /* general_specials_in_ident: SPECIALS_IN_IDENT '=' unsigned_number ';'  */
#line 2477 "conf_parser.y"
{
  ConfigGeneral.specials_in_ident = (yyvsp[-1].unsigned_number);
}
#line 5698 "conf_parser.c"
    break;

  case 501: /* general_max_targets: MAX_TARGETS '=' size_number ';'  */
#line 2482 "conf_parser.y"
{
  ConfigGeneral.max_targets = (yyvsp[-1].size_number);
}
#line 5706 "conf_parser.c"
    break;

  case 502: /* general_ping_cookie: PING_COOKIE '=' TBOOL ';'  */
#line 2487 "conf_parser.y"
{
  ConfigGeneral.ping_cookie = (yyvsp[-1].boolean);
}
#line 5714 "conf_parser.c"
    break;

  case 503: /* general_disable_ident: DISABLE_IDENT '=' TBOOL ';'  */
#line 2492 "conf_parser.y"
{
  ConfigGeneral.disable_ident = (yyvsp[-1].boolean);
}
#line 5722 "conf_parser.c"
    break;

  case 504: /* general_disable_dns: DISABLE_DNS '=' TBOOL ';'  */
#line 2497 "conf_parser.y"
{
  ConfigGeneral.disable_dns = (yyvsp[-1].boolean);
}
#line 5730 "conf_parser.c"
    break;

  case 505: /* general_throttle_count: THROTTLE_COUNT '=' unsigned_number ';'  */
#line 2502 "conf_parser.y"
{
  ConfigGeneral.throttle_count = (yyvsp[-1].unsigned_number);
}
#line 5738 "conf_parser.c"
    break;

  case 506: /* general_throttle_time: THROTTLE_TIME '=' uintmax_timespec ';'  */
#line 2507 "conf_parser.y"
{
  ConfigGeneral.throttle_time = (yyvsp[-1].uintmax_number);
}
#line 5746 "conf_parser.c"
    break;

  case 507: /* general_oper_umodes: OPER_UMODES '=' QSTRING ';'  */
#line 2512 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  io_free(ConfigGeneral.oper_umodes);
  ConfigGeneral.oper_umodes = io_strdup(yylval.string);
}
#line 5758 "conf_parser.c"
    break;

  case 508: /* general_min_nonwildcard: MIN_NONWILDCARD '=' unsigned_number ';'  */
#line 2521 "conf_parser.y"
{
  ConfigGeneral.min_nonwildcard = (yyvsp[-1].unsigned_number);
}
#line 5766 "conf_parser.c"
    break;

  case 509: /* general_min_nonwildcard_simple: MIN_NONWILDCARD_SIMPLE '=' unsigned_number ';'  */
#line 2526 "conf_parser.y"
{
  ConfigGeneral.min_nonwildcard_simple = (yyvsp[-1].unsigned_number);
}
#line 5774 "conf_parser.c"
    break;

  case 510: /* general_message_flood_count: MESSAGE_FLOOD_COUNT '=' uint32_number ';'  */
#line 2531 "conf_parser.y"
{
  ConfigGeneral.message_flood_count = (yyvsp[-1].uint32_number);
}
#line 5782 "conf_parser.c"
    break;

  case 511: /* general_message_flood_time: MESSAGE_FLOOD_TIME '=' uint32_timespec ';'  */
#line 2536 "conf_parser.y"
{
  ConfigGeneral.message_flood_time = (yyvsp[-1].uint32_number);
}
#line 5790 "conf_parser.c"
    break;

  case 512: /* general_registration_timeout: REGISTRATION_TIMEOUT '=' uint32_timespec ';'  */
#line 2541 "conf_parser.y"
{
  ConfigGeneral.registration_timeout = (yyvsp[-1].uint32_number);
}
#line 5798 "conf_parser.c"
    break;

  case 513: /* general_sasl_service: SASL_SERVICE '=' QSTRING ';'  */
#line 2546 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  io_free(ConfigGeneral.sasl_service);
  ConfigGeneral.sasl_service = NULL;

  if (string_is_empty((yyvsp[-1].string)))
    break;

  if (!server_is_valid_name((yyvsp[-1].string)))
  {
    conf_report_error("Invalid general::sasl_service");
    YYABORT;
  }

  ConfigGeneral.sasl_service = io_strdup((yyvsp[-1].string));
}
#line 5821 "conf_parser.c"
    break;

  case 524: /* cloak_enabled: ENABLED '=' TBOOL ';'  */
#line 2581 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  ConfigCloak.enabled = (yyvsp[-1].boolean);
  if (ConfigCloak.enabled)
    cloak_set_enabled();
  else
    cloak_set_disabled();
}
#line 5836 "conf_parser.c"
    break;

  case 525: /* cloak_cidr_len_ipv4: CIDR_LEN_IPV4 '=' unsigned_number ';'  */
#line 2593 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  ConfigCloak.cidr_len_ipv4 = cloak_set_cidr_len_ipv4((yyvsp[-1].unsigned_number));
}
#line 5847 "conf_parser.c"
    break;

  case 526: /* cloak_cidr_len_ipv6: CIDR_LEN_IPV6 '=' unsigned_number ';'  */
#line 2601 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  ConfigCloak.cidr_len_ipv6 = cloak_set_cidr_len_ipv6((yyvsp[-1].unsigned_number));
}
#line 5858 "conf_parser.c"
    break;

  case 527: /* cloak_num_bits: NUM_BITS '=' size_number ';'  */
#line 2609 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  ConfigCloak.num_bits = cloak_set_num_bits((yyvsp[-1].size_number));
}
#line 5869 "conf_parser.c"
    break;

  case 528: /* cloak_secret: SECRET '=' QSTRING ';'  */
#line 2617 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  io_free(ConfigCloak.secret);
  ConfigCloak.secret = io_strdup((yyvsp[-1].string));
  cloak_set_secret((yyvsp[-1].string));
}
#line 5882 "conf_parser.c"
    break;

  case 529: /* cloak_suffix: SUFFIX '=' QSTRING ';'  */
#line 2627 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  io_free(ConfigCloak.suffix);
  ConfigCloak.suffix = io_strdup((yyvsp[-1].string));
  cloak_set_suffix((yyvsp[-1].string));
}
#line 5895 "conf_parser.c"
    break;

  case 552: /* channel_disable_fake_channels: DISABLE_FAKE_CHANNELS '=' TBOOL ';'  */
#line 2664 "conf_parser.y"
{
  ConfigChannel.disable_fake_channels = (yyvsp[-1].boolean);
}
#line 5903 "conf_parser.c"
    break;

  case 553: /* channel_invite_client_count: INVITE_CLIENT_COUNT '=' unsigned_number ';'  */
#line 2669 "conf_parser.y"
{
  ConfigChannel.invite_client_count = (yyvsp[-1].unsigned_number);
}
#line 5911 "conf_parser.c"
    break;

  case 554: /* channel_invite_client_time: INVITE_CLIENT_TIME '=' uintmax_timespec ';'  */
#line 2674 "conf_parser.y"
{
  ConfigChannel.invite_client_time = (yyvsp[-1].uintmax_number);
}
#line 5919 "conf_parser.c"
    break;

  case 555: /* channel_invite_delay_channel: INVITE_DELAY_CHANNEL '=' uintmax_timespec ';'  */
#line 2679 "conf_parser.y"
{
  ConfigChannel.invite_delay_channel = (yyvsp[-1].uintmax_number);
}
#line 5927 "conf_parser.c"
    break;

  case 556: /* channel_invite_expire_time: INVITE_EXPIRE_TIME '=' uintmax_timespec ';'  */
#line 2684 "conf_parser.y"
{
  ConfigChannel.invite_expire_time = (yyvsp[-1].uintmax_number);
}
#line 5935 "conf_parser.c"
    break;

  case 557: /* channel_knock_client_count: KNOCK_CLIENT_COUNT '=' unsigned_number ';'  */
#line 2689 "conf_parser.y"
{
  ConfigChannel.knock_client_count = (yyvsp[-1].unsigned_number);
}
#line 5943 "conf_parser.c"
    break;

  case 558: /* channel_knock_client_time: KNOCK_CLIENT_TIME '=' uintmax_timespec ';'  */
#line 2694 "conf_parser.y"
{
  ConfigChannel.knock_client_time = (yyvsp[-1].uintmax_number);
}
#line 5951 "conf_parser.c"
    break;

  case 559: /* channel_knock_delay_channel: KNOCK_DELAY_CHANNEL '=' uintmax_timespec ';'  */
#line 2699 "conf_parser.y"
{
  ConfigChannel.knock_delay_channel = (yyvsp[-1].uintmax_number);
}
#line 5959 "conf_parser.c"
    break;

  case 560: /* channel_max_channels: MAX_CHANNELS '=' unsigned_number ';'  */
#line 2704 "conf_parser.y"
{
  ConfigChannel.max_channels = (yyvsp[-1].unsigned_number);
}
#line 5967 "conf_parser.c"
    break;

  case 561: /* channel_max_invites: MAX_INVITES '=' unsigned_number ';'  */
#line 2709 "conf_parser.y"
{
  ConfigChannel.max_invites = (yyvsp[-1].unsigned_number);
}
#line 5975 "conf_parser.c"
    break;

  case 562: /* channel_max_bans: MAX_BANS '=' unsigned_number ';'  */
#line 2714 "conf_parser.y"
{
  ConfigChannel.max_bans = (yyvsp[-1].unsigned_number);
}
#line 5983 "conf_parser.c"
    break;

  case 563: /* channel_max_bans_large: MAX_BANS_LARGE '=' unsigned_number ';'  */
#line 2719 "conf_parser.y"
{
  ConfigChannel.max_bans_large = (yyvsp[-1].unsigned_number);
}
#line 5991 "conf_parser.c"
    break;

  case 564: /* channel_max_kick_length: MAX_KICK_LENGTH '=' size_number ';'  */
#line 2724 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  if ((yyvsp[-1].size_number) < 1 || (yyvsp[-1].size_number) > KICKLEN)
  {
    char buf[IRCD_BUFSIZE];

    snprintf(buf, sizeof(buf), "max_kick_length out of range, setting to %d", KICKLEN);
    conf_report_warning(buf);

    ConfigChannel.max_kick_length = KICKLEN;
  }
  else
    ConfigChannel.max_kick_length = (yyvsp[-1].size_number);
}
#line 6012 "conf_parser.c"
    break;

  case 565: /* channel_max_topic_length: MAX_TOPIC_LENGTH '=' size_number ';'  */
#line 2742 "conf_parser.y"
{
  if ((yyvsp[-1].size_number) < 1 || (yyvsp[-1].size_number) > TOPICLEN)
    ConfigChannel.max_topic_length = TOPICLEN;
  else
    ConfigChannel.max_topic_length = (yyvsp[-1].size_number);
}
#line 6023 "conf_parser.c"
    break;

  case 566: /* channel_join_flood_count: JOIN_FLOOD_COUNT '=' uint32_number ';'  */
#line 2750 "conf_parser.y"
{
  ConfigChannel.join_flood_count = (yyvsp[-1].uint32_number);
}
#line 6031 "conf_parser.c"
    break;

  case 567: /* channel_join_flood_time: JOIN_FLOOD_TIME '=' uint32_timespec ';'  */
#line 2755 "conf_parser.y"
{
  ConfigChannel.join_flood_time = (yyvsp[-1].uint32_number);
}
#line 6039 "conf_parser.c"
    break;

  case 568: /* channel_join_part_spam_count: JOIN_PART_SPAM_COUNT '=' uint32_number ';'  */
#line 2760 "conf_parser.y"
{
  ConfigChannel.join_part_spam_count = (yyvsp[-1].uint32_number);
}
#line 6047 "conf_parser.c"
    break;

  case 569: /* channel_join_part_spam_time: JOIN_PART_SPAM_TIME '=' uint32_timespec ';'  */
#line 2765 "conf_parser.y"
{
  ConfigChannel.join_part_spam_time = (yyvsp[-1].uint32_number);
}
#line 6055 "conf_parser.c"
    break;

  case 582: /* serverhide_flatten_links: FLATTEN_LINKS '=' TBOOL ';'  */
#line 2786 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    ConfigServerHide.flatten_links = (yyvsp[-1].boolean);
}
#line 6064 "conf_parser.c"
    break;

  case 583: /* serverhide_flatten_links_delay: FLATTEN_LINKS_DELAY '=' uint32_timespec ';'  */
#line 2792 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    ConfigServerHide.flatten_links_delay = (yyvsp[-1].uint32_number);
}
#line 6073 "conf_parser.c"
    break;

  case 584: /* serverhide_flatten_links_file: FLATTEN_LINKS_FILE '=' QSTRING ';'  */
#line 2798 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    io_free(ConfigServerHide.flatten_links_file);
    ConfigServerHide.flatten_links_file = io_strdup(yylval.string);
  }
}
#line 6085 "conf_parser.c"
    break;

  case 585: /* serverhide_disable_remote_commands: DISABLE_REMOTE_COMMANDS '=' TBOOL ';'  */
#line 2807 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    ConfigServerHide.disable_remote_commands = (yyvsp[-1].boolean);
}
#line 6094 "conf_parser.c"
    break;

  case 586: /* serverhide_hide_servers: HIDE_SERVERS '=' TBOOL ';'  */
#line 2813 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    ConfigServerHide.hide_servers = (yyvsp[-1].boolean);
}
#line 6103 "conf_parser.c"
    break;

  case 587: /* serverhide_hide_services: HIDE_SERVICES '=' TBOOL ';'  */
#line 2819 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    ConfigServerHide.hide_services = (yyvsp[-1].boolean);
}
#line 6112 "conf_parser.c"
    break;

  case 588: /* serverhide_hidden_name: HIDDEN_NAME '=' QSTRING ';'  */
#line 2825 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    io_free(ConfigServerHide.hidden_name);
    ConfigServerHide.hidden_name = io_strdup(yylval.string);
  }
}
#line 6124 "conf_parser.c"
    break;

  case 589: /* serverhide_hidden: HIDDEN '=' TBOOL ';'  */
#line 2834 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    ConfigServerHide.hidden = (yyvsp[-1].boolean);
}
#line 6133 "conf_parser.c"
    break;


#line 6137 "conf_parser.c"

      default: break;
    }
  /* User semantic actions sometimes alter yychar, and that requires
     that yytoken be updated with the new translation.  We take the
     approach of translating immediately before every use of yytoken.
     One alternative is translating here after every semantic action,
     but that translation would be missed if the semantic action invokes
     YYABORT, YYACCEPT, or YYERROR immediately after altering yychar or
     if it invokes YYBACKUP.  In the case of YYABORT or YYACCEPT, an
     incorrect destructor might then be invoked immediately.  In the
     case of YYERROR or YYBACKUP, subsequent parser actions might lead
     to an incorrect destructor call or verbose syntax error message
     before the lookahead is translated.  */
  YY_SYMBOL_PRINT ("-> $$ =", YY_CAST (yysymbol_kind_t, yyr1[yyn]), &yyval, &yyloc);

  YYPOPSTACK (yylen);
  yylen = 0;

  *++yyvsp = yyval;

  /* Now 'shift' the result of the reduction.  Determine what state
     that goes to, based on the state we popped back to and the rule
     number reduced by.  */
  {
    const int yylhs = yyr1[yyn] - YYNTOKENS;
    const int yyi = yypgoto[yylhs] + *yyssp;
    yystate = (0 <= yyi && yyi <= YYLAST && yycheck[yyi] == *yyssp
               ? yytable[yyi]
               : yydefgoto[yylhs]);
  }

  goto yynewstate;


/*--------------------------------------.
| yyerrlab -- here on detecting error.  |
`--------------------------------------*/
yyerrlab:
  /* Make sure we have latest lookahead translation.  See comments at
     user semantic actions for why this is necessary.  */
  yytoken = yychar == YYEMPTY ? YYSYMBOL_YYEMPTY : YYTRANSLATE (yychar);
  /* If not already recovering from an error, report this error.  */
  if (!yyerrstatus)
    {
      ++yynerrs;
      {
        yypcontext_t yyctx
          = {yyssp, yytoken};
        char const *yymsgp = YY_("syntax error");
        int yysyntax_error_status;
        yysyntax_error_status = yysyntax_error (&yymsg_alloc, &yymsg, &yyctx);
        if (yysyntax_error_status == 0)
          yymsgp = yymsg;
        else if (yysyntax_error_status == -1)
          {
            if (yymsg != yymsgbuf)
              YYSTACK_FREE (yymsg);
            yymsg = YY_CAST (char *,
                             YYSTACK_ALLOC (YY_CAST (YYSIZE_T, yymsg_alloc)));
            if (yymsg)
              {
                yysyntax_error_status
                  = yysyntax_error (&yymsg_alloc, &yymsg, &yyctx);
                yymsgp = yymsg;
              }
            else
              {
                yymsg = yymsgbuf;
                yymsg_alloc = sizeof yymsgbuf;
                yysyntax_error_status = YYENOMEM;
              }
          }
        yyerror (yymsgp);
        if (yysyntax_error_status == YYENOMEM)
          YYNOMEM;
      }
    }

  if (yyerrstatus == 3)
    {
      /* If just tried and failed to reuse lookahead token after an
         error, discard it.  */

      if (yychar <= YYEOF)
        {
          /* Return failure if at end of input.  */
          if (yychar == YYEOF)
            YYABORT;
        }
      else
        {
          yydestruct ("Error: discarding",
                      yytoken, &yylval);
          yychar = YYEMPTY;
        }
    }

  /* Else will try to reuse lookahead token after shifting the error
     token.  */
  goto yyerrlab1;


/*---------------------------------------------------.
| yyerrorlab -- error raised explicitly by YYERROR.  |
`---------------------------------------------------*/
yyerrorlab:
  /* Pacify compilers when the user code never invokes YYERROR and the
     label yyerrorlab therefore never appears in user code.  */
  if (0)
    YYERROR;
  ++yynerrs;

  /* Do not reclaim the symbols of the rule whose action triggered
     this YYERROR.  */
  YYPOPSTACK (yylen);
  yylen = 0;
  YY_STACK_PRINT (yyss, yyssp);
  yystate = *yyssp;
  goto yyerrlab1;


/*-------------------------------------------------------------.
| yyerrlab1 -- common code for both syntax error and YYERROR.  |
`-------------------------------------------------------------*/
yyerrlab1:
  yyerrstatus = 3;      /* Each real token shifted decrements this.  */

  /* Pop stack until we find a state that shifts the error token.  */
  for (;;)
    {
      yyn = yypact[yystate];
      if (!yypact_value_is_default (yyn))
        {
          yyn += YYSYMBOL_YYerror;
          if (0 <= yyn && yyn <= YYLAST && yycheck[yyn] == YYSYMBOL_YYerror)
            {
              yyn = yytable[yyn];
              if (0 < yyn)
                break;
            }
        }

      /* Pop the current state because it cannot handle the error token.  */
      if (yyssp == yyss)
        YYABORT;


      yydestruct ("Error: popping",
                  YY_ACCESSING_SYMBOL (yystate), yyvsp);
      YYPOPSTACK (1);
      yystate = *yyssp;
      YY_STACK_PRINT (yyss, yyssp);
    }

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END


  /* Shift the error token.  */
  YY_SYMBOL_PRINT ("Shifting", YY_ACCESSING_SYMBOL (yyn), yyvsp, yylsp);

  yystate = yyn;
  goto yynewstate;


/*-------------------------------------.
| yyacceptlab -- YYACCEPT comes here.  |
`-------------------------------------*/
yyacceptlab:
  yyresult = 0;
  goto yyreturnlab;


/*-----------------------------------.
| yyabortlab -- YYABORT comes here.  |
`-----------------------------------*/
yyabortlab:
  yyresult = 1;
  goto yyreturnlab;


/*-----------------------------------------------------------.
| yyexhaustedlab -- YYNOMEM (memory exhaustion) comes here.  |
`-----------------------------------------------------------*/
yyexhaustedlab:
  yyerror (YY_("memory exhausted"));
  yyresult = 2;
  goto yyreturnlab;


/*----------------------------------------------------------.
| yyreturnlab -- parsing is finished, clean up and return.  |
`----------------------------------------------------------*/
yyreturnlab:
  if (yychar != YYEMPTY)
    {
      /* Make sure we have latest lookahead translation.  See comments at
         user semantic actions for why this is necessary.  */
      yytoken = YYTRANSLATE (yychar);
      yydestruct ("Cleanup: discarding lookahead",
                  yytoken, &yylval);
    }
  /* Do not reclaim the symbols of the rule whose action triggered
     this YYABORT or YYACCEPT.  */
  YYPOPSTACK (yylen);
  YY_STACK_PRINT (yyss, yyssp);
  while (yyssp != yyss)
    {
      yydestruct ("Cleanup: popping",
                  YY_ACCESSING_SYMBOL (+*yyssp), yyvsp);
      YYPOPSTACK (1);
    }
#ifndef yyoverflow
  if (yyss != yyssa)
    YYSTACK_FREE (yyss);
#endif
  if (yymsg != yymsgbuf)
    YYSTACK_FREE (yymsg);
  return yyresult;
}

