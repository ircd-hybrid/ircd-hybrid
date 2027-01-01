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
    nick,
    user,
    host,
    addr,
    bind,
    file,
    cert,
    rpass,
    spass,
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
    type,
    port,
    timeout,
    aftype,
    ping_freq,
    max_perip_local,
    max_perip_global,
    max_total,
    max_sendq,
    max_recvq,
    max_channels,
    cidr_bitlen_ipv4,
    cidr_bitlen_ipv6,
    number_per_cidr;

  struct
  {
    uintmax_t value;
  } retry_delay_sec;
} block_state;

static void
reset_block_state(void)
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


#line 277 "conf_parser.c"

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
  YYSYMBOL_AWAY_COUNT = 8,                 /* AWAY_COUNT  */
  YYSYMBOL_AWAY_TIME = 9,                  /* AWAY_TIME  */
  YYSYMBOL_BYPASS = 10,                    /* BYPASS  */
  YYSYMBOL_BYTES = 11,                     /* BYTES  */
  YYSYMBOL_KBYTES = 12,                    /* KBYTES  */
  YYSYMBOL_KIBYTES = 13,                   /* KIBYTES  */
  YYSYMBOL_MBYTES = 14,                    /* MBYTES  */
  YYSYMBOL_MIBYTES = 15,                   /* MIBYTES  */
  YYSYMBOL_GBYTES = 16,                    /* GBYTES  */
  YYSYMBOL_GIBYTES = 17,                   /* GIBYTES  */
  YYSYMBOL_CALLER_ID_WAIT = 18,            /* CALLER_ID_WAIT  */
  YYSYMBOL_CAN_FLOOD = 19,                 /* CAN_FLOOD  */
  YYSYMBOL_CHANNEL = 20,                   /* CHANNEL  */
  YYSYMBOL_CIDR_BITLEN_IPV4 = 21,          /* CIDR_BITLEN_IPV4  */
  YYSYMBOL_CIDR_BITLEN_IPV6 = 22,          /* CIDR_BITLEN_IPV6  */
  YYSYMBOL_CIDR_LEN_IPV4 = 23,             /* CIDR_LEN_IPV4  */
  YYSYMBOL_CIDR_LEN_IPV6 = 24,             /* CIDR_LEN_IPV6  */
  YYSYMBOL_CLASS = 25,                     /* CLASS  */
  YYSYMBOL_CLIENT = 26,                    /* CLIENT  */
  YYSYMBOL_CLOAK = 27,                     /* CLOAK  */
  YYSYMBOL_CLOSE = 28,                     /* CLOSE  */
  YYSYMBOL_CONNECT = 29,                   /* CONNECT  */
  YYSYMBOL_DEFAULT_FLOODCOUNT = 30,        /* DEFAULT_FLOODCOUNT  */
  YYSYMBOL_DEFAULT_FLOODTIME = 31,         /* DEFAULT_FLOODTIME  */
  YYSYMBOL_DEFAULT_JOIN_FLOOD_COUNT = 32,  /* DEFAULT_JOIN_FLOOD_COUNT  */
  YYSYMBOL_DEFAULT_JOIN_FLOOD_TIME = 33,   /* DEFAULT_JOIN_FLOOD_TIME  */
  YYSYMBOL_DEFAULT_MAX_CLIENTS = 34,       /* DEFAULT_MAX_CLIENTS  */
  YYSYMBOL_DEFER = 35,                     /* DEFER  */
  YYSYMBOL_DENY = 36,                      /* DENY  */
  YYSYMBOL_DESCRIPTION = 37,               /* DESCRIPTION  */
  YYSYMBOL_DIE = 38,                       /* DIE  */
  YYSYMBOL_DISABLE_DNS = 39,               /* DISABLE_DNS  */
  YYSYMBOL_DISABLE_IDENT = 40,             /* DISABLE_IDENT  */
  YYSYMBOL_DISABLE_FAKE_CHANNELS = 41,     /* DISABLE_FAKE_CHANNELS  */
  YYSYMBOL_DISABLE_REMOTE_COMMANDS = 42,   /* DISABLE_REMOTE_COMMANDS  */
  YYSYMBOL_DLINE_MIN_CIDR = 43,            /* DLINE_MIN_CIDR  */
  YYSYMBOL_DLINE_MIN_CIDR6 = 44,           /* DLINE_MIN_CIDR6  */
  YYSYMBOL_EMAIL = 45,                     /* EMAIL  */
  YYSYMBOL_ENABLED = 46,                   /* ENABLED  */
  YYSYMBOL_ENCRYPTED = 47,                 /* ENCRYPTED  */
  YYSYMBOL_EXCEED_LIMIT = 48,              /* EXCEED_LIMIT  */
  YYSYMBOL_EXEMPT = 49,                    /* EXEMPT  */
  YYSYMBOL_FLATTEN_LINKS = 50,             /* FLATTEN_LINKS  */
  YYSYMBOL_FLATTEN_LINKS_DELAY = 51,       /* FLATTEN_LINKS_DELAY  */
  YYSYMBOL_FLATTEN_LINKS_FILE = 52,        /* FLATTEN_LINKS_FILE  */
  YYSYMBOL_GECOS = 53,                     /* GECOS  */
  YYSYMBOL_GENERAL = 54,                   /* GENERAL  */
  YYSYMBOL_HIDDEN = 55,                    /* HIDDEN  */
  YYSYMBOL_HIDDEN_NAME = 56,               /* HIDDEN_NAME  */
  YYSYMBOL_HIDE_SERVERS = 57,              /* HIDE_SERVERS  */
  YYSYMBOL_HIDE_SERVICES = 58,             /* HIDE_SERVICES  */
  YYSYMBOL_HOST = 59,                      /* HOST  */
  YYSYMBOL_HUB = 60,                       /* HUB  */
  YYSYMBOL_HUB_MASK = 61,                  /* HUB_MASK  */
  YYSYMBOL_INPUT_FLOOD = 62,               /* INPUT_FLOOD  */
  YYSYMBOL_INVISIBLE_ON_CONNECT = 63,      /* INVISIBLE_ON_CONNECT  */
  YYSYMBOL_INVITE_CLIENT_COUNT = 64,       /* INVITE_CLIENT_COUNT  */
  YYSYMBOL_INVITE_CLIENT_TIME = 65,        /* INVITE_CLIENT_TIME  */
  YYSYMBOL_INVITE_DELAY_CHANNEL = 66,      /* INVITE_DELAY_CHANNEL  */
  YYSYMBOL_INVITE_EXPIRE_TIME = 67,        /* INVITE_EXPIRE_TIME  */
  YYSYMBOL_IP = 68,                        /* IP  */
  YYSYMBOL_IRCD_AUTH = 69,                 /* IRCD_AUTH  */
  YYSYMBOL_IRCD_FLAGS = 70,                /* IRCD_FLAGS  */
  YYSYMBOL_IRCD_SID = 71,                  /* IRCD_SID  */
  YYSYMBOL_JOIN = 72,                      /* JOIN  */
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
  YYSYMBOL_MAX_INVITES = 92,               /* MAX_INVITES  */
  YYSYMBOL_MAX_KICK_LENGTH = 93,           /* MAX_KICK_LENGTH  */
  YYSYMBOL_MAX_MONITOR = 94,               /* MAX_MONITOR  */
  YYSYMBOL_MAX_NICK_CHANGES = 95,          /* MAX_NICK_CHANGES  */
  YYSYMBOL_MAX_NICK_LENGTH = 96,           /* MAX_NICK_LENGTH  */
  YYSYMBOL_MAX_NICK_TIME = 97,             /* MAX_NICK_TIME  */
  YYSYMBOL_MAX_NUMBER = 98,                /* MAX_NUMBER  */
  YYSYMBOL_MAX_TARGETS = 99,               /* MAX_TARGETS  */
  YYSYMBOL_MAX_TOPIC_LENGTH = 100,         /* MAX_TOPIC_LENGTH  */
  YYSYMBOL_MESSAGE = 101,                  /* MESSAGE  */
  YYSYMBOL_MIN_NONWILDCARD = 102,          /* MIN_NONWILDCARD  */
  YYSYMBOL_MIN_NONWILDCARD_SIMPLE = 103,   /* MIN_NONWILDCARD_SIMPLE  */
  YYSYMBOL_MODULE = 104,                   /* MODULE  */
  YYSYMBOL_MODULE_BASE_PATH = 105,         /* MODULE_BASE_PATH  */
  YYSYMBOL_MOTD = 106,                     /* MOTD  */
  YYSYMBOL_MOTD_FILE = 107,                /* MOTD_FILE  */
  YYSYMBOL_NAME = 108,                     /* NAME  */
  YYSYMBOL_NEED_IDENT = 109,               /* NEED_IDENT  */
  YYSYMBOL_NEED_PASSWORD = 110,            /* NEED_PASSWORD  */
  YYSYMBOL_NETWORK_DESCRIPTION = 111,      /* NETWORK_DESCRIPTION  */
  YYSYMBOL_NETWORK_NAME = 112,             /* NETWORK_NAME  */
  YYSYMBOL_NICK = 113,                     /* NICK  */
  YYSYMBOL_NO_TILDE = 114,                 /* NO_TILDE  */
  YYSYMBOL_NUM_BITS = 115,                 /* NUM_BITS  */
  YYSYMBOL_NUMBER_PER_CIDR = 116,          /* NUMBER_PER_CIDR  */
  YYSYMBOL_NUMBER_PER_IP_GLOBAL = 117,     /* NUMBER_PER_IP_GLOBAL  */
  YYSYMBOL_NUMBER_PER_IP_LOCAL = 118,      /* NUMBER_PER_IP_LOCAL  */
  YYSYMBOL_OPER_UMODES = 119,              /* OPER_UMODES  */
  YYSYMBOL_OPERATOR = 120,                 /* OPERATOR  */
  YYSYMBOL_OPERS_BYPASS_CALLERID = 121,    /* OPERS_BYPASS_CALLERID  */
  YYSYMBOL_PACE_WAIT = 122,                /* PACE_WAIT  */
  YYSYMBOL_PACE_WAIT_SIMPLE = 123,         /* PACE_WAIT_SIMPLE  */
  YYSYMBOL_PASSWORD = 124,                 /* PASSWORD  */
  YYSYMBOL_PING_COOKIE = 125,              /* PING_COOKIE  */
  YYSYMBOL_PING_TIME = 126,                /* PING_TIME  */
  YYSYMBOL_PORT = 127,                     /* PORT  */
  YYSYMBOL_REASON = 128,                   /* REASON  */
  YYSYMBOL_REGISTRATION_TIMEOUT = 129,     /* REGISTRATION_TIMEOUT  */
  YYSYMBOL_REHASH = 130,                   /* REHASH  */
  YYSYMBOL_REMOTE = 131,                   /* REMOTE  */
  YYSYMBOL_REMOTEBAN = 132,                /* REMOTEBAN  */
  YYSYMBOL_REQUIRED = 133,                 /* REQUIRED  */
  YYSYMBOL_RESIDENT = 134,                 /* RESIDENT  */
  YYSYMBOL_RESV = 135,                     /* RESV  */
  YYSYMBOL_RESV_EXEMPT = 136,              /* RESV_EXEMPT  */
  YYSYMBOL_RETRY_DELAY = 137,              /* RETRY_DELAY  */
  YYSYMBOL_SASL_SERVICE = 138,             /* SASL_SERVICE  */
  YYSYMBOL_SECRET = 139,                   /* SECRET  */
  YYSYMBOL_SECONDS = 140,                  /* SECONDS  */
  YYSYMBOL_MINUTES = 141,                  /* MINUTES  */
  YYSYMBOL_HOURS = 142,                    /* HOURS  */
  YYSYMBOL_DAYS = 143,                     /* DAYS  */
  YYSYMBOL_WEEKS = 144,                    /* WEEKS  */
  YYSYMBOL_SEND_PASSWORD = 145,            /* SEND_PASSWORD  */
  YYSYMBOL_SENDQ = 146,                    /* SENDQ  */
  YYSYMBOL_SERVERHIDE = 147,               /* SERVERHIDE  */
  YYSYMBOL_SERVERINFO = 148,               /* SERVERINFO  */
  YYSYMBOL_SHORT_MOTD = 149,               /* SHORT_MOTD  */
  YYSYMBOL_SPECIALS_IN_IDENT = 150,        /* SPECIALS_IN_IDENT  */
  YYSYMBOL_SPOOF = 151,                    /* SPOOF  */
  YYSYMBOL_SQUIT = 152,                    /* SQUIT  */
  YYSYMBOL_STATS_E_DISABLED = 153,         /* STATS_E_DISABLED  */
  YYSYMBOL_STATS_U_OPER_ONLY = 154,        /* STATS_U_OPER_ONLY  */
  YYSYMBOL_SUFFIX = 155,                   /* SUFFIX  */
  YYSYMBOL_T_ALL = 156,                    /* T_ALL  */
  YYSYMBOL_T_BIND = 157,                   /* T_BIND  */
  YYSYMBOL_T_COMMAND = 158,                /* T_COMMAND  */
  YYSYMBOL_T_CLUSTER = 159,                /* T_CLUSTER  */
  YYSYMBOL_T_DEBUG = 160,                  /* T_DEBUG  */
  YYSYMBOL_T_DLINE = 161,                  /* T_DLINE  */
  YYSYMBOL_T_FILE = 162,                   /* T_FILE  */
  YYSYMBOL_T_GLOBOPS = 163,                /* T_GLOBOPS  */
  YYSYMBOL_T_IPV4 = 164,                   /* T_IPV4  */
  YYSYMBOL_T_IPV6 = 165,                   /* T_IPV6  */
  YYSYMBOL_T_LOCOPS = 166,                 /* T_LOCOPS  */
  YYSYMBOL_T_LOG = 167,                    /* T_LOG  */
  YYSYMBOL_T_PREPEND = 168,                /* T_PREPEND  */
  YYSYMBOL_T_PSEUDO = 169,                 /* T_PSEUDO  */
  YYSYMBOL_T_RECVQ = 170,                  /* T_RECVQ  */
  YYSYMBOL_T_RESTART = 171,                /* T_RESTART  */
  YYSYMBOL_T_SERVER = 172,                 /* T_SERVER  */
  YYSYMBOL_T_SERVICE = 173,                /* T_SERVICE  */
  YYSYMBOL_T_SET = 174,                    /* T_SET  */
  YYSYMBOL_T_SHARED = 175,                 /* T_SHARED  */
  YYSYMBOL_T_SIZE = 176,                   /* T_SIZE  */
  YYSYMBOL_T_TARGET = 177,                 /* T_TARGET  */
  YYSYMBOL_T_TLS = 178,                    /* T_TLS  */
  YYSYMBOL_T_UMODES = 179,                 /* T_UMODES  */
  YYSYMBOL_T_UNDLINE = 180,                /* T_UNDLINE  */
  YYSYMBOL_T_UNLIMITED = 181,              /* T_UNLIMITED  */
  YYSYMBOL_T_UNRESV = 182,                 /* T_UNRESV  */
  YYSYMBOL_T_UNXLINE = 183,                /* T_UNXLINE  */
  YYSYMBOL_T_WEBIRC = 184,                 /* T_WEBIRC  */
  YYSYMBOL_TBOOL = 185,                    /* TBOOL  */
  YYSYMBOL_THROTTLE_COUNT = 186,           /* THROTTLE_COUNT  */
  YYSYMBOL_THROTTLE_TIME = 187,            /* THROTTLE_TIME  */
  YYSYMBOL_TIMEOUT = 188,                  /* TIMEOUT  */
  YYSYMBOL_TLS_CERTIFICATE_FILE = 189,     /* TLS_CERTIFICATE_FILE  */
  YYSYMBOL_TLS_CERTIFICATE_FINGERPRINT = 190, /* TLS_CERTIFICATE_FINGERPRINT  */
  YYSYMBOL_TLS_PRIVATE_KEY_FILE = 191,     /* TLS_PRIVATE_KEY_FILE  */
  YYSYMBOL_TLS_CONNECTION_REQUIRED = 192,  /* TLS_CONNECTION_REQUIRED  */
  YYSYMBOL_TS_MAX_DELTA = 193,             /* TS_MAX_DELTA  */
  YYSYMBOL_TS_WARN_DELTA = 194,            /* TS_WARN_DELTA  */
  YYSYMBOL_TWODOTS = 195,                  /* TWODOTS  */
  YYSYMBOL_TYPE = 196,                     /* TYPE  */
  YYSYMBOL_UNKLINE = 197,                  /* UNKLINE  */
  YYSYMBOL_USE_LOGGING = 198,              /* USE_LOGGING  */
  YYSYMBOL_USER = 199,                     /* USER  */
  YYSYMBOL_WARN_NO_CONNECT_BLOCK = 200,    /* WARN_NO_CONNECT_BLOCK  */
  YYSYMBOL_WHOIS = 201,                    /* WHOIS  */
  YYSYMBOL_WHOWAS_HISTORY_LENGTH = 202,    /* WHOWAS_HISTORY_LENGTH  */
  YYSYMBOL_XLINE = 203,                    /* XLINE  */
  YYSYMBOL_XLINE_EXEMPT = 204,             /* XLINE_EXEMPT  */
  YYSYMBOL_QSTRING = 205,                  /* QSTRING  */
  YYSYMBOL_DECIMAL = 206,                  /* DECIMAL  */
  YYSYMBOL_NUMBER = 207,                   /* NUMBER  */
  YYSYMBOL_208_ = 208,                     /* ';'  */
  YYSYMBOL_209_ = 209,                     /* '}'  */
  YYSYMBOL_210_ = 210,                     /* '='  */
  YYSYMBOL_211_ = 211,                     /* ':'  */
  YYSYMBOL_212_ = 212,                     /* ','  */
  YYSYMBOL_213_ = 213,                     /* '{'  */
  YYSYMBOL_YYACCEPT = 214,                 /* $accept  */
  YYSYMBOL_conf = 215,                     /* conf  */
  YYSYMBOL_conf_item = 216,                /* conf_item  */
  YYSYMBOL_unsigned_number = 217,          /* unsigned_number  */
  YYSYMBOL_uint32_number = 218,            /* uint32_number  */
  YYSYMBOL_size_number = 219,              /* size_number  */
  YYSYMBOL_unsigned_timespec = 220,        /* unsigned_timespec  */
  YYSYMBOL_uint32_timespec = 221,          /* uint32_timespec  */
  YYSYMBOL_uintmax_timespec = 222,         /* uintmax_timespec  */
  YYSYMBOL_time_components = 223,          /* time_components  */
  YYSYMBOL_time_component = 224,           /* time_component  */
  YYSYMBOL_time_unit = 225,                /* time_unit  */
  YYSYMBOL_unsigned_sizespec = 226,        /* unsigned_sizespec  */
  YYSYMBOL_size_components = 227,          /* size_components  */
  YYSYMBOL_size_component = 228,           /* size_component  */
  YYSYMBOL_size_unit = 229,                /* size_unit  */
  YYSYMBOL_port_number = 230,              /* port_number  */
  YYSYMBOL_module_base_path_entry = 231,   /* module_base_path_entry  */
  YYSYMBOL_loadmodule_entry = 232,         /* loadmodule_entry  */
  YYSYMBOL_module_string = 233,            /* module_string  */
  YYSYMBOL_module_attributes = 234,        /* module_attributes  */
  YYSYMBOL_module_attributes_items = 235,  /* module_attributes_items  */
  YYSYMBOL_module_attributes_item = 236,   /* module_attributes_item  */
  YYSYMBOL_serverinfo_entry = 237,         /* serverinfo_entry  */
  YYSYMBOL_serverinfo_items = 238,         /* serverinfo_items  */
  YYSYMBOL_serverinfo_item = 239,          /* serverinfo_item  */
  YYSYMBOL_serverinfo_tls_certificate_file = 240, /* serverinfo_tls_certificate_file  */
  YYSYMBOL_serverinfo_tls_private_key_file = 241, /* serverinfo_tls_private_key_file  */
  YYSYMBOL_serverinfo_name = 242,          /* serverinfo_name  */
  YYSYMBOL_serverinfo_sid = 243,           /* serverinfo_sid  */
  YYSYMBOL_serverinfo_description = 244,   /* serverinfo_description  */
  YYSYMBOL_serverinfo_network_name = 245,  /* serverinfo_network_name  */
  YYSYMBOL_serverinfo_network_description = 246, /* serverinfo_network_description  */
  YYSYMBOL_serverinfo_default_max_clients = 247, /* serverinfo_default_max_clients  */
  YYSYMBOL_serverinfo_max_nick_length = 248, /* serverinfo_max_nick_length  */
  YYSYMBOL_serverinfo_motd_file = 249,     /* serverinfo_motd_file  */
  YYSYMBOL_serverinfo_hub = 250,           /* serverinfo_hub  */
  YYSYMBOL_admin_entry = 251,              /* admin_entry  */
  YYSYMBOL_admin_items = 252,              /* admin_items  */
  YYSYMBOL_admin_item = 253,               /* admin_item  */
  YYSYMBOL_admin_name = 254,               /* admin_name  */
  YYSYMBOL_admin_email = 255,              /* admin_email  */
  YYSYMBOL_admin_description = 256,        /* admin_description  */
  YYSYMBOL_motd_entry = 257,               /* motd_entry  */
  YYSYMBOL_258_1 = 258,                    /* $@1  */
  YYSYMBOL_motd_items = 259,               /* motd_items  */
  YYSYMBOL_motd_item = 260,                /* motd_item  */
  YYSYMBOL_motd_mask = 261,                /* motd_mask  */
  YYSYMBOL_motd_file = 262,                /* motd_file  */
  YYSYMBOL_pseudo_entry = 263,             /* pseudo_entry  */
  YYSYMBOL_264_2 = 264,                    /* $@2  */
  YYSYMBOL_pseudo_items = 265,             /* pseudo_items  */
  YYSYMBOL_pseudo_item = 266,              /* pseudo_item  */
  YYSYMBOL_pseudo_command = 267,           /* pseudo_command  */
  YYSYMBOL_pseudo_name = 268,              /* pseudo_name  */
  YYSYMBOL_pseudo_prepend = 269,           /* pseudo_prepend  */
  YYSYMBOL_pseudo_target = 270,            /* pseudo_target  */
  YYSYMBOL_logging_entry = 271,            /* logging_entry  */
  YYSYMBOL_logging_items = 272,            /* logging_items  */
  YYSYMBOL_logging_item = 273,             /* logging_item  */
  YYSYMBOL_logging_use_logging = 274,      /* logging_use_logging  */
  YYSYMBOL_logging_file_entry = 275,       /* logging_file_entry  */
  YYSYMBOL_276_3 = 276,                    /* $@3  */
  YYSYMBOL_logging_file_items = 277,       /* logging_file_items  */
  YYSYMBOL_logging_file_item = 278,        /* logging_file_item  */
  YYSYMBOL_logging_file_name = 279,        /* logging_file_name  */
  YYSYMBOL_logging_file_size = 280,        /* logging_file_size  */
  YYSYMBOL_logging_file_type = 281,        /* logging_file_type  */
  YYSYMBOL_282_4 = 282,                    /* $@4  */
  YYSYMBOL_logging_file_type_item = 283,   /* logging_file_type_item  */
  YYSYMBOL_oper_entry = 284,               /* oper_entry  */
  YYSYMBOL_285_5 = 285,                    /* $@5  */
  YYSYMBOL_oper_items = 286,               /* oper_items  */
  YYSYMBOL_oper_item = 287,                /* oper_item  */
  YYSYMBOL_oper_name = 288,                /* oper_name  */
  YYSYMBOL_oper_user = 289,                /* oper_user  */
  YYSYMBOL_oper_password = 290,            /* oper_password  */
  YYSYMBOL_oper_whois = 291,               /* oper_whois  */
  YYSYMBOL_oper_encrypted = 292,           /* oper_encrypted  */
  YYSYMBOL_oper_tls_certificate_fingerprint = 293, /* oper_tls_certificate_fingerprint  */
  YYSYMBOL_oper_tls_connection_required = 294, /* oper_tls_connection_required  */
  YYSYMBOL_oper_class = 295,               /* oper_class  */
  YYSYMBOL_oper_umodes = 296,              /* oper_umodes  */
  YYSYMBOL_oper_flags = 297,               /* oper_flags  */
  YYSYMBOL_298_6 = 298,                    /* $@6  */
  YYSYMBOL_oper_flags_items = 299,         /* oper_flags_items  */
  YYSYMBOL_oper_flags_item = 300,          /* oper_flags_item  */
  YYSYMBOL_class_entry = 301,              /* class_entry  */
  YYSYMBOL_302_7 = 302,                    /* $@7  */
  YYSYMBOL_class_items = 303,              /* class_items  */
  YYSYMBOL_class_item = 304,               /* class_item  */
  YYSYMBOL_class_name = 305,               /* class_name  */
  YYSYMBOL_class_ping_time = 306,          /* class_ping_time  */
  YYSYMBOL_class_number_per_ip_local = 307, /* class_number_per_ip_local  */
  YYSYMBOL_class_number_per_ip_global = 308, /* class_number_per_ip_global  */
  YYSYMBOL_class_max_channels = 309,       /* class_max_channels  */
  YYSYMBOL_class_max_number = 310,         /* class_max_number  */
  YYSYMBOL_class_sendq = 311,              /* class_sendq  */
  YYSYMBOL_class_recvq = 312,              /* class_recvq  */
  YYSYMBOL_class_cidr_bitlen_ipv4 = 313,   /* class_cidr_bitlen_ipv4  */
  YYSYMBOL_class_cidr_bitlen_ipv6 = 314,   /* class_cidr_bitlen_ipv6  */
  YYSYMBOL_class_number_per_cidr = 315,    /* class_number_per_cidr  */
  YYSYMBOL_listen_entry = 316,             /* listen_entry  */
  YYSYMBOL_317_8 = 317,                    /* $@8  */
  YYSYMBOL_listen_flags = 318,             /* listen_flags  */
  YYSYMBOL_319_9 = 319,                    /* $@9  */
  YYSYMBOL_listen_flags_items = 320,       /* listen_flags_items  */
  YYSYMBOL_listen_flags_item = 321,        /* listen_flags_item  */
  YYSYMBOL_listen_items = 322,             /* listen_items  */
  YYSYMBOL_listen_item = 323,              /* listen_item  */
  YYSYMBOL_listen_port = 324,              /* listen_port  */
  YYSYMBOL_325_10 = 325,                   /* $@10  */
  YYSYMBOL_port_items = 326,               /* port_items  */
  YYSYMBOL_port_item = 327,                /* port_item  */
  YYSYMBOL_listen_address = 328,           /* listen_address  */
  YYSYMBOL_listen_host = 329,              /* listen_host  */
  YYSYMBOL_auth_entry = 330,               /* auth_entry  */
  YYSYMBOL_331_11 = 331,                   /* $@11  */
  YYSYMBOL_auth_items = 332,               /* auth_items  */
  YYSYMBOL_auth_item = 333,                /* auth_item  */
  YYSYMBOL_auth_user = 334,                /* auth_user  */
  YYSYMBOL_auth_passwd = 335,              /* auth_passwd  */
  YYSYMBOL_auth_class = 336,               /* auth_class  */
  YYSYMBOL_auth_encrypted = 337,           /* auth_encrypted  */
  YYSYMBOL_auth_flags = 338,               /* auth_flags  */
  YYSYMBOL_339_12 = 339,                   /* $@12  */
  YYSYMBOL_auth_flags_items = 340,         /* auth_flags_items  */
  YYSYMBOL_auth_flags_item = 341,          /* auth_flags_item  */
  YYSYMBOL_auth_spoof = 342,               /* auth_spoof  */
  YYSYMBOL_resv_entry = 343,               /* resv_entry  */
  YYSYMBOL_344_13 = 344,                   /* $@13  */
  YYSYMBOL_resv_items = 345,               /* resv_items  */
  YYSYMBOL_resv_item = 346,                /* resv_item  */
  YYSYMBOL_resv_mask = 347,                /* resv_mask  */
  YYSYMBOL_resv_reason = 348,              /* resv_reason  */
  YYSYMBOL_resv_exempt = 349,              /* resv_exempt  */
  YYSYMBOL_service_entry = 350,            /* service_entry  */
  YYSYMBOL_service_items = 351,            /* service_items  */
  YYSYMBOL_service_item = 352,             /* service_item  */
  YYSYMBOL_service_name = 353,             /* service_name  */
  YYSYMBOL_shared_entry = 354,             /* shared_entry  */
  YYSYMBOL_355_14 = 355,                   /* $@14  */
  YYSYMBOL_shared_items = 356,             /* shared_items  */
  YYSYMBOL_shared_item = 357,              /* shared_item  */
  YYSYMBOL_shared_name = 358,              /* shared_name  */
  YYSYMBOL_shared_user = 359,              /* shared_user  */
  YYSYMBOL_shared_type = 360,              /* shared_type  */
  YYSYMBOL_361_15 = 361,                   /* $@15  */
  YYSYMBOL_shared_types = 362,             /* shared_types  */
  YYSYMBOL_shared_type_item = 363,         /* shared_type_item  */
  YYSYMBOL_cluster_entry = 364,            /* cluster_entry  */
  YYSYMBOL_365_16 = 365,                   /* $@16  */
  YYSYMBOL_cluster_items = 366,            /* cluster_items  */
  YYSYMBOL_cluster_item = 367,             /* cluster_item  */
  YYSYMBOL_cluster_name = 368,             /* cluster_name  */
  YYSYMBOL_cluster_type = 369,             /* cluster_type  */
  YYSYMBOL_370_17 = 370,                   /* $@17  */
  YYSYMBOL_cluster_types = 371,            /* cluster_types  */
  YYSYMBOL_cluster_type_item = 372,        /* cluster_type_item  */
  YYSYMBOL_connect_entry = 373,            /* connect_entry  */
  YYSYMBOL_374_18 = 374,                   /* $@18  */
  YYSYMBOL_connect_items = 375,            /* connect_items  */
  YYSYMBOL_connect_item = 376,             /* connect_item  */
  YYSYMBOL_connect_name = 377,             /* connect_name  */
  YYSYMBOL_connect_host = 378,             /* connect_host  */
  YYSYMBOL_connect_timeout = 379,          /* connect_timeout  */
  YYSYMBOL_connect_retry_delay = 380,      /* connect_retry_delay  */
  YYSYMBOL_connect_bind = 381,             /* connect_bind  */
  YYSYMBOL_connect_send_password = 382,    /* connect_send_password  */
  YYSYMBOL_connect_accept_password = 383,  /* connect_accept_password  */
  YYSYMBOL_connect_tls_certificate_fingerprint = 384, /* connect_tls_certificate_fingerprint  */
  YYSYMBOL_connect_port = 385,             /* connect_port  */
  YYSYMBOL_connect_aftype = 386,           /* connect_aftype  */
  YYSYMBOL_connect_flags = 387,            /* connect_flags  */
  YYSYMBOL_388_19 = 388,                   /* $@19  */
  YYSYMBOL_connect_flags_items = 389,      /* connect_flags_items  */
  YYSYMBOL_connect_flags_item = 390,       /* connect_flags_item  */
  YYSYMBOL_connect_encrypted = 391,        /* connect_encrypted  */
  YYSYMBOL_connect_hub_mask = 392,         /* connect_hub_mask  */
  YYSYMBOL_connect_leaf_mask = 393,        /* connect_leaf_mask  */
  YYSYMBOL_connect_class = 394,            /* connect_class  */
  YYSYMBOL_kill_entry = 395,               /* kill_entry  */
  YYSYMBOL_396_20 = 396,                   /* $@20  */
  YYSYMBOL_kill_items = 397,               /* kill_items  */
  YYSYMBOL_kill_item = 398,                /* kill_item  */
  YYSYMBOL_kill_user = 399,                /* kill_user  */
  YYSYMBOL_kill_reason = 400,              /* kill_reason  */
  YYSYMBOL_deny_entry = 401,               /* deny_entry  */
  YYSYMBOL_402_21 = 402,                   /* $@21  */
  YYSYMBOL_deny_items = 403,               /* deny_items  */
  YYSYMBOL_deny_item = 404,                /* deny_item  */
  YYSYMBOL_deny_ip = 405,                  /* deny_ip  */
  YYSYMBOL_deny_reason = 406,              /* deny_reason  */
  YYSYMBOL_exempt_entry = 407,             /* exempt_entry  */
  YYSYMBOL_exempt_items = 408,             /* exempt_items  */
  YYSYMBOL_exempt_item = 409,              /* exempt_item  */
  YYSYMBOL_exempt_ip = 410,                /* exempt_ip  */
  YYSYMBOL_gecos_entry = 411,              /* gecos_entry  */
  YYSYMBOL_412_22 = 412,                   /* $@22  */
  YYSYMBOL_gecos_items = 413,              /* gecos_items  */
  YYSYMBOL_gecos_item = 414,               /* gecos_item  */
  YYSYMBOL_gecos_name = 415,               /* gecos_name  */
  YYSYMBOL_gecos_reason = 416,             /* gecos_reason  */
  YYSYMBOL_general_entry = 417,            /* general_entry  */
  YYSYMBOL_general_items = 418,            /* general_items  */
  YYSYMBOL_general_item = 419,             /* general_item  */
  YYSYMBOL_general_away_count = 420,       /* general_away_count  */
  YYSYMBOL_general_away_time = 421,        /* general_away_time  */
  YYSYMBOL_general_max_monitor = 422,      /* general_max_monitor  */
  YYSYMBOL_general_whowas_history_length = 423, /* general_whowas_history_length  */
  YYSYMBOL_general_dline_min_cidr = 424,   /* general_dline_min_cidr  */
  YYSYMBOL_general_dline_min_cidr6 = 425,  /* general_dline_min_cidr6  */
  YYSYMBOL_general_kline_min_cidr = 426,   /* general_kline_min_cidr  */
  YYSYMBOL_general_kline_min_cidr6 = 427,  /* general_kline_min_cidr6  */
  YYSYMBOL_general_kill_chase_time_limit = 428, /* general_kill_chase_time_limit  */
  YYSYMBOL_general_max_nick_time = 429,    /* general_max_nick_time  */
  YYSYMBOL_general_max_nick_changes = 430, /* general_max_nick_changes  */
  YYSYMBOL_general_max_accept = 431,       /* general_max_accept  */
  YYSYMBOL_general_max_away_length = 432,  /* general_max_away_length  */
  YYSYMBOL_general_anti_spam_exit_message_time = 433, /* general_anti_spam_exit_message_time  */
  YYSYMBOL_general_ts_warn_delta = 434,    /* general_ts_warn_delta  */
  YYSYMBOL_general_ts_max_delta = 435,     /* general_ts_max_delta  */
  YYSYMBOL_general_invisible_on_connect = 436, /* general_invisible_on_connect  */
  YYSYMBOL_general_warn_no_connect_block = 437, /* general_warn_no_connect_block  */
  YYSYMBOL_general_stats_e_disabled = 438, /* general_stats_e_disabled  */
  YYSYMBOL_general_stats_u_oper_only = 439, /* general_stats_u_oper_only  */
  YYSYMBOL_general_pace_wait = 440,        /* general_pace_wait  */
  YYSYMBOL_general_caller_id_wait = 441,   /* general_caller_id_wait  */
  YYSYMBOL_general_opers_bypass_callerid = 442, /* general_opers_bypass_callerid  */
  YYSYMBOL_general_pace_wait_simple = 443, /* general_pace_wait_simple  */
  YYSYMBOL_general_short_motd = 444,       /* general_short_motd  */
  YYSYMBOL_general_specials_in_ident = 445, /* general_specials_in_ident  */
  YYSYMBOL_general_max_targets = 446,      /* general_max_targets  */
  YYSYMBOL_general_ping_cookie = 447,      /* general_ping_cookie  */
  YYSYMBOL_general_disable_ident = 448,    /* general_disable_ident  */
  YYSYMBOL_general_disable_dns = 449,      /* general_disable_dns  */
  YYSYMBOL_general_throttle_count = 450,   /* general_throttle_count  */
  YYSYMBOL_general_throttle_time = 451,    /* general_throttle_time  */
  YYSYMBOL_general_oper_umodes = 452,      /* general_oper_umodes  */
  YYSYMBOL_general_min_nonwildcard = 453,  /* general_min_nonwildcard  */
  YYSYMBOL_general_min_nonwildcard_simple = 454, /* general_min_nonwildcard_simple  */
  YYSYMBOL_general_default_floodcount = 455, /* general_default_floodcount  */
  YYSYMBOL_general_default_floodtime = 456, /* general_default_floodtime  */
  YYSYMBOL_general_registration_timeout = 457, /* general_registration_timeout  */
  YYSYMBOL_general_sasl_service = 458,     /* general_sasl_service  */
  YYSYMBOL_cloak_entry = 459,              /* cloak_entry  */
  YYSYMBOL_cloak_items = 460,              /* cloak_items  */
  YYSYMBOL_cloak_item = 461,               /* cloak_item  */
  YYSYMBOL_cloak_enabled = 462,            /* cloak_enabled  */
  YYSYMBOL_cloak_cidr_len_ipv4 = 463,      /* cloak_cidr_len_ipv4  */
  YYSYMBOL_cloak_cidr_len_ipv6 = 464,      /* cloak_cidr_len_ipv6  */
  YYSYMBOL_cloak_num_bits = 465,           /* cloak_num_bits  */
  YYSYMBOL_cloak_secret = 466,             /* cloak_secret  */
  YYSYMBOL_cloak_suffix = 467,             /* cloak_suffix  */
  YYSYMBOL_channel_entry = 468,            /* channel_entry  */
  YYSYMBOL_channel_items = 469,            /* channel_items  */
  YYSYMBOL_channel_item = 470,             /* channel_item  */
  YYSYMBOL_channel_disable_fake_channels = 471, /* channel_disable_fake_channels  */
  YYSYMBOL_channel_invite_client_count = 472, /* channel_invite_client_count  */
  YYSYMBOL_channel_invite_client_time = 473, /* channel_invite_client_time  */
  YYSYMBOL_channel_invite_delay_channel = 474, /* channel_invite_delay_channel  */
  YYSYMBOL_channel_invite_expire_time = 475, /* channel_invite_expire_time  */
  YYSYMBOL_channel_knock_client_count = 476, /* channel_knock_client_count  */
  YYSYMBOL_channel_knock_client_time = 477, /* channel_knock_client_time  */
  YYSYMBOL_channel_knock_delay_channel = 478, /* channel_knock_delay_channel  */
  YYSYMBOL_channel_max_channels = 479,     /* channel_max_channels  */
  YYSYMBOL_channel_max_invites = 480,      /* channel_max_invites  */
  YYSYMBOL_channel_max_bans = 481,         /* channel_max_bans  */
  YYSYMBOL_channel_max_bans_large = 482,   /* channel_max_bans_large  */
  YYSYMBOL_channel_max_kick_length = 483,  /* channel_max_kick_length  */
  YYSYMBOL_channel_max_topic_length = 484, /* channel_max_topic_length  */
  YYSYMBOL_channel_default_join_flood_count = 485, /* channel_default_join_flood_count  */
  YYSYMBOL_channel_default_join_flood_time = 486, /* channel_default_join_flood_time  */
  YYSYMBOL_serverhide_entry = 487,         /* serverhide_entry  */
  YYSYMBOL_serverhide_items = 488,         /* serverhide_items  */
  YYSYMBOL_serverhide_item = 489,          /* serverhide_item  */
  YYSYMBOL_serverhide_flatten_links = 490, /* serverhide_flatten_links  */
  YYSYMBOL_serverhide_flatten_links_delay = 491, /* serverhide_flatten_links_delay  */
  YYSYMBOL_serverhide_flatten_links_file = 492, /* serverhide_flatten_links_file  */
  YYSYMBOL_serverhide_disable_remote_commands = 493, /* serverhide_disable_remote_commands  */
  YYSYMBOL_serverhide_hide_servers = 494,  /* serverhide_hide_servers  */
  YYSYMBOL_serverhide_hide_services = 495, /* serverhide_hide_services  */
  YYSYMBOL_serverhide_hidden_name = 496,   /* serverhide_hidden_name  */
  YYSYMBOL_serverhide_hidden = 497         /* serverhide_hidden  */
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
#define YYLAST   1138

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  214
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  284
/* YYNRULES -- Number of rules.  */
#define YYNRULES  584
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  1190

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   462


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
       2,     2,     2,     2,   212,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,   211,   208,
       2,   210,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,   213,     2,   209,     2,     2,     2,     2,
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
     205,   206,   207
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,   439,   439,   440,   443,   444,   445,   446,   447,   448,
     449,   450,   451,   452,   453,   454,   455,   456,   457,   458,
     459,   460,   461,   462,   463,   464,   465,   466,   467,   468,
     472,   483,   494,   505,   516,   527,   536,   538,   538,   547,
     554,   566,   567,   568,   569,   570,   573,   582,   593,   593,
     602,   609,   621,   622,   623,   624,   625,   626,   627,   630,
     645,   660,   672,   678,   680,   685,   688,   693,   696,   705,
     707,   707,   708,   709,   710,   711,   712,   713,   714,   715,
     716,   717,   718,   719,   722,   731,   740,   754,   768,   778,
     792,   801,   825,   848,   857,   867,   869,   869,   870,   871,
     872,   873,   875,   884,   893,   907,   906,   924,   924,   925,
     925,   925,   927,   933,   944,   943,   978,   978,   979,   979,
     979,   979,   979,   981,   987,   993,   999,  1022,  1023,  1023,
    1025,  1025,  1026,  1028,  1038,  1038,  1051,  1052,  1054,  1054,
    1055,  1055,  1057,  1065,  1068,  1074,  1073,  1079,  1083,  1087,
    1091,  1095,  1099,  1103,  1107,  1118,  1117,  1179,  1179,  1180,
    1181,  1182,  1183,  1184,  1185,  1186,  1187,  1188,  1189,  1190,
    1192,  1198,  1204,  1210,  1216,  1227,  1233,  1244,  1250,  1257,
    1256,  1262,  1262,  1263,  1267,  1271,  1275,  1279,  1283,  1287,
    1291,  1295,  1299,  1303,  1307,  1311,  1315,  1319,  1323,  1327,
    1331,  1335,  1339,  1343,  1347,  1351,  1355,  1359,  1363,  1367,
    1371,  1375,  1386,  1385,  1428,  1428,  1429,  1430,  1431,  1432,
    1433,  1434,  1435,  1436,  1437,  1438,  1439,  1440,  1442,  1448,
    1454,  1460,  1466,  1472,  1478,  1484,  1491,  1497,  1503,  1513,
    1512,  1519,  1518,  1523,  1523,  1524,  1528,  1532,  1536,  1542,
    1542,  1543,  1543,  1543,  1543,  1543,  1545,  1545,  1547,  1547,
    1549,  1553,  1559,  1565,  1576,  1575,  1631,  1631,  1632,  1633,
    1634,  1635,  1636,  1637,  1638,  1640,  1646,  1652,  1658,  1670,
    1669,  1675,  1675,  1677,  1681,  1685,  1689,  1693,  1697,  1701,
    1705,  1709,  1715,  1730,  1729,  1752,  1752,  1753,  1753,  1753,
    1753,  1755,  1761,  1767,  1777,  1779,  1779,  1780,  1780,  1782,
    1799,  1798,  1821,  1821,  1822,  1822,  1822,  1822,  1824,  1830,
    1850,  1849,  1855,  1855,  1856,  1860,  1864,  1868,  1872,  1876,
    1880,  1884,  1888,  1892,  1896,  1907,  1906,  1925,  1925,  1926,
    1926,  1926,  1928,  1935,  1934,  1940,  1940,  1941,  1945,  1949,
    1953,  1957,  1961,  1965,  1969,  1973,  1977,  1988,  1987,  2043,
    2043,  2044,  2045,  2046,  2047,  2048,  2049,  2050,  2051,  2052,
    2053,  2054,  2055,  2056,  2057,  2058,  2059,  2061,  2067,  2073,
    2079,  2085,  2091,  2104,  2117,  2123,  2129,  2133,  2140,  2139,
    2144,  2144,  2145,  2149,  2155,  2166,  2172,  2178,  2189,  2188,
    2213,  2213,  2214,  2214,  2214,  2216,  2236,  2247,  2246,  2269,
    2269,  2270,  2270,  2270,  2272,  2278,  2288,  2290,  2290,  2291,
    2291,  2293,  2307,  2306,  2325,  2325,  2326,  2326,  2326,  2328,
    2334,  2344,  2346,  2346,  2347,  2348,  2349,  2350,  2351,  2352,
    2353,  2354,  2355,  2356,  2357,  2358,  2359,  2360,  2361,  2362,
    2363,  2364,  2365,  2366,  2367,  2368,  2369,  2370,  2371,  2372,
    2373,  2374,  2375,  2376,  2377,  2378,  2379,  2380,  2381,  2382,
    2383,  2384,  2385,  2386,  2389,  2394,  2399,  2404,  2409,  2414,
    2419,  2424,  2429,  2434,  2439,  2444,  2449,  2457,  2462,  2467,
    2472,  2477,  2482,  2487,  2492,  2497,  2502,  2507,  2512,  2517,
    2522,  2527,  2532,  2537,  2542,  2547,  2552,  2561,  2566,  2571,
    2576,  2581,  2586,  2610,  2612,  2612,  2613,  2614,  2615,  2616,
    2617,  2618,  2619,  2621,  2633,  2641,  2649,  2657,  2667,  2681,
    2683,  2683,  2684,  2685,  2686,  2687,  2688,  2689,  2690,  2691,
    2692,  2693,  2694,  2695,  2696,  2697,  2698,  2699,  2700,  2702,
    2707,  2712,  2717,  2722,  2727,  2732,  2737,  2742,  2747,  2752,
    2757,  2762,  2780,  2788,  2793,  2802,  2804,  2804,  2805,  2806,
    2807,  2808,  2809,  2810,  2811,  2812,  2813,  2815,  2821,  2827,
    2836,  2842,  2848,  2854,  2863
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
  "AWAY_COUNT", "AWAY_TIME", "BYPASS", "BYTES", "KBYTES", "KIBYTES",
  "MBYTES", "MIBYTES", "GBYTES", "GIBYTES", "CALLER_ID_WAIT", "CAN_FLOOD",
  "CHANNEL", "CIDR_BITLEN_IPV4", "CIDR_BITLEN_IPV6", "CIDR_LEN_IPV4",
  "CIDR_LEN_IPV6", "CLASS", "CLIENT", "CLOAK", "CLOSE", "CONNECT",
  "DEFAULT_FLOODCOUNT", "DEFAULT_FLOODTIME", "DEFAULT_JOIN_FLOOD_COUNT",
  "DEFAULT_JOIN_FLOOD_TIME", "DEFAULT_MAX_CLIENTS", "DEFER", "DENY",
  "DESCRIPTION", "DIE", "DISABLE_DNS", "DISABLE_IDENT",
  "DISABLE_FAKE_CHANNELS", "DISABLE_REMOTE_COMMANDS", "DLINE_MIN_CIDR",
  "DLINE_MIN_CIDR6", "EMAIL", "ENABLED", "ENCRYPTED", "EXCEED_LIMIT",
  "EXEMPT", "FLATTEN_LINKS", "FLATTEN_LINKS_DELAY", "FLATTEN_LINKS_FILE",
  "GECOS", "GENERAL", "HIDDEN", "HIDDEN_NAME", "HIDE_SERVERS",
  "HIDE_SERVICES", "HOST", "HUB", "HUB_MASK", "INPUT_FLOOD",
  "INVISIBLE_ON_CONNECT", "INVITE_CLIENT_COUNT", "INVITE_CLIENT_TIME",
  "INVITE_DELAY_CHANNEL", "INVITE_EXPIRE_TIME", "IP", "IRCD_AUTH",
  "IRCD_FLAGS", "IRCD_SID", "JOIN", "KILL", "KILL_CHASE_TIME_LIMIT",
  "KLINE", "KLINE_EXEMPT", "KLINE_MIN_CIDR", "KLINE_MIN_CIDR6",
  "KNOCK_CLIENT_COUNT", "KNOCK_CLIENT_TIME", "KNOCK_DELAY_CHANNEL",
  "LEAF_MASK", "LISTEN", "LOADMODULE", "MASK", "MASS", "MAX_ACCEPT",
  "MAX_AWAY_LENGTH", "MAX_BANS", "MAX_BANS_LARGE", "MAX_CHANNELS",
  "MAX_INVITES", "MAX_KICK_LENGTH", "MAX_MONITOR", "MAX_NICK_CHANGES",
  "MAX_NICK_LENGTH", "MAX_NICK_TIME", "MAX_NUMBER", "MAX_TARGETS",
  "MAX_TOPIC_LENGTH", "MESSAGE", "MIN_NONWILDCARD",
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
  "T_RESTART", "T_SERVER", "T_SERVICE", "T_SET", "T_SHARED", "T_SIZE",
  "T_TARGET", "T_TLS", "T_UMODES", "T_UNDLINE", "T_UNLIMITED", "T_UNRESV",
  "T_UNXLINE", "T_WEBIRC", "TBOOL", "THROTTLE_COUNT", "THROTTLE_TIME",
  "TIMEOUT", "TLS_CERTIFICATE_FILE", "TLS_CERTIFICATE_FINGERPRINT",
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
  "serverinfo_network_description", "serverinfo_default_max_clients",
  "serverinfo_max_nick_length", "serverinfo_motd_file", "serverinfo_hub",
  "admin_entry", "admin_items", "admin_item", "admin_name", "admin_email",
  "admin_description", "motd_entry", "$@1", "motd_items", "motd_item",
  "motd_mask", "motd_file", "pseudo_entry", "$@2", "pseudo_items",
  "pseudo_item", "pseudo_command", "pseudo_name", "pseudo_prepend",
  "pseudo_target", "logging_entry", "logging_items", "logging_item",
  "logging_use_logging", "logging_file_entry", "$@3", "logging_file_items",
  "logging_file_item", "logging_file_name", "logging_file_size",
  "logging_file_type", "$@4", "logging_file_type_item", "oper_entry",
  "$@5", "oper_items", "oper_item", "oper_name", "oper_user",
  "oper_password", "oper_whois", "oper_encrypted",
  "oper_tls_certificate_fingerprint", "oper_tls_connection_required",
  "oper_class", "oper_umodes", "oper_flags", "$@6", "oper_flags_items",
  "oper_flags_item", "class_entry", "$@7", "class_items", "class_item",
  "class_name", "class_ping_time", "class_number_per_ip_local",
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
  "general_default_floodcount", "general_default_floodtime",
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
  "channel_max_topic_length", "channel_default_join_flood_count",
  "channel_default_join_flood_time", "serverhide_entry",
  "serverhide_items", "serverhide_item", "serverhide_flatten_links",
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

#define YYPACT_NINF (-641)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-135)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
    -641,   628,  -641,  -185,  -187,  -175,  -641,  -155,  -641,  -641,
    -146,  -641,  -143,  -641,  -641,  -641,  -121,  -100,  -641,  -641,
    -641,   -91,   -81,  -641,   -73,  -641,   -54,  -641,  -641,  -641,
    -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,
    -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,
    -641,  -641,  -641,  -641,  -641,   294,   751,   -49,   396,   -47,
     -38,     9,   -31,   352,   -29,   -10,     4,  -641,    23,  -121,
      39,    42,    56,   754,   497,    68,    33,    77,    52,    79,
      31,    22,    65,    88,    48,  -641,  -641,  -641,  -641,  -641,
      91,   112,   118,   124,   125,   136,   137,   141,   145,   157,
     158,   162,   164,   166,   167,   170,     7,  -641,  -641,  -641,
    -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,
    -641,  -641,  -641,  -641,   612,  -641,   171,   175,   176,   177,
     178,   183,    32,  -641,  -641,  -641,  -641,  -641,  -641,  -641,
     517,   195,  -641,   193,    62,  -641,  -641,   196,  -641,   194,
     202,   206,   207,   208,   211,   213,   214,   215,   217,   218,
     221,   223,   224,   225,   226,   231,   233,   242,   243,   246,
     248,   249,   252,   253,   254,   255,   260,   262,   266,   269,
     270,   272,   273,   274,   277,   279,   281,   283,    51,  -641,
    -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,
    -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,
    -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,
    -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,   337,
      41,   340,   -69,   128,   182,    21,   324,   329,  -641,   284,
     285,   286,   287,   297,   298,   299,   300,   228,  -641,  -641,
    -641,  -641,  -641,  -641,  -641,  -641,  -641,   197,   307,   309,
     311,   317,   319,   320,   322,   323,   327,   330,   333,   154,
    -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,
    -641,  -641,   104,   203,   338,    17,  -641,  -641,  -641,   244,
     198,  -641,   339,   180,  -641,  -641,   100,  -641,   159,   342,
     345,   347,  -641,   349,  -104,   373,   349,  -104,  -104,  -104,
     349,  -104,  -104,   349,   349,   349,   349,   349,   349,   351,
    -641,   354,   353,   355,   356,   357,   359,   361,   363,   367,
     376,   378,   379,   156,  -641,  -641,  -641,  -641,  -641,  -641,
    -641,  -641,  -641,  -641,  -641,  -641,   349,   349,   375,   383,
     386,   391,   387,  -641,   389,   388,   392,   397,   400,   402,
     405,  -641,   407,   409,   414,   416,   417,   420,   421,   425,
     160,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,
    -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,   426,   428,
      24,  -641,  -641,  -641,   395,   431,  -641,  -641,   430,   435,
      34,  -641,  -641,  -641,  -104,   349,  -104,  -104,   434,  -104,
     461,   464,   349,   349,   465,  -104,   349,   349,   349,   383,
     349,   349,  -104,   383,   349,   349,   446,   471,  -104,  -104,
     473,  -104,   454,   475,   349,   476,   478,   349,  -104,  -104,
    -104,   480,   349,   459,  -641,   462,   463,   466,  -641,   469,
     470,   474,   143,  -641,  -641,  -641,  -641,  -641,  -641,  -641,
    -641,   477,   481,   120,  -641,  -641,  -641,   467,   482,   483,
    -641,   484,  -641,    67,  -641,  -641,  -641,  -641,  -641,  -641,
     460,  -641,  -641,  -641,   487,   488,   490,   192,  -641,  -641,
    -641,   494,   496,   498,  -641,   503,   504,   505,   506,   507,
     508,   509,    19,  -641,  -641,  -641,  -641,  -641,  -641,  -641,
    -641,  -641,  -641,  -641,   513,   512,   514,   521,    82,  -641,
    -641,  -641,  -641,   500,   511,  -104,   485,   542,   527,   550,
     551,   529,  -641,  -641,   434,   534,   556,   537,   383,   538,
     539,   540,   544,   545,   546,   552,  -641,   553,   554,  -641,
     148,  -641,  -641,  -641,  -641,   562,   558,  -641,   458,   559,
     560,   561,   563,   564,   150,  -641,  -641,  -641,  -641,  -641,
     548,   569,  -641,   572,   575,  -641,   576,    50,  -641,  -641,
    -641,  -641,   583,   585,   586,  -641,  -641,   590,  -112,  -112,
     591,  -641,   -98,  -641,   592,   594,   599,   600,   605,   606,
     611,   613,   614,   615,   616,   617,   618,   619,  -641,  -641,
     349,   349,   349,   349,   557,   349,   349,   349,  -104,   114,
     114,   620,  -641,   621,   625,   626,  -641,   627,   629,   630,
    -641,  -641,   631,    59,   634,   584,   640,   641,   610,   642,
     643,   645,  -104,   644,   648,  -104,   649,   647,  -641,   651,
     652,   650,  -641,   653,  -641,   654,   655,   656,  -641,   657,
     658,   659,   660,  -641,   661,   662,  -641,   663,   664,   665,
     666,   668,   669,   670,   671,   672,   673,   674,   675,   676,
     677,   678,   679,   680,   681,   682,   683,   684,   685,   686,
     687,   688,   689,   690,   691,   692,   693,   694,   695,   696,
    -641,  -641,   700,   721,   697,   703,   704,   705,   706,  -641,
     707,   708,   709,  -641,  -641,   710,   711,   701,   645,   712,
    -641,   -69,  -641,   713,   714,   715,  -641,  -641,   716,   737,
     717,   719,   720,   723,   724,   741,   725,   726,   727,  -641,
    -641,   728,   729,   731,   730,  -641,   732,   733,   734,   735,
     736,   738,   739,   740,  -641,   742,   743,   744,   745,   746,
     747,   748,   749,   750,   752,   753,  -641,  -641,   757,   722,
     755,  -641,   756,  -641,    10,  -641,   760,   761,   762,   763,
     764,  -641,   765,  -641,  -641,   766,   759,   769,   767,  -641,
    -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,
    -641,  -641,  -112,  -641,  -641,  -641,  -641,  -641,  -641,  -641,
    -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,   768,   770,
     771,   772,   773,   774,   775,   776,   777,   568,   568,   778,
     126,  -641,   779,  -641,  -641,  -641,  -641,  -641,  -641,  -641,
     780,   781,   782,   783,   784,   785,   786,    14,   787,   788,
    -641,   789,   790,   791,   792,   793,   794,  -641,   795,   796,
    -641,  -641,   797,   798,  -641,  -641,  -641,  -641,  -641,  -641,
    -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,
    -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,
    -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,
    -641,  -641,  -641,  -641,   799,   800,   390,   801,   802,   803,
    -641,   804,   805,  -641,   806,   807,   201,   573,   638,  -641,
    -641,  -641,   808,   809,  -641,   810,   811,   440,   812,   813,
     814,   815,   816,   817,   818,  -641,   819,   820,   821,  -641,
    -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,
    -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,   822,
     543,  -641,  -641,   823,   824,   825,  -641,    26,  -641,  -641,
    -641,  -641,   828,   829,   830,   831,  -641,  -641,   832,   486,
     833,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,
    -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,
    -641,   568,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,
    -641,  -641,  -641,  -171,  -641,  -641,  -641,  -641,  -641,  -641,
    -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,
    -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -165,  -641,
    -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,
    -641,  -158,  -641,   645,   645,   834,  -641,  -641,  -641,  -641,
    -641,   835,  -641,   836,  -641,   837,   838,  -641,   839,  -641,
     840,   841,  -641,  -641,   842,  -641,  -641,  -641,  -641,  -641,
    -641,  -641,  -641,  -641,  -641,  -133,  -641,  -641,  -641,  -641,
    -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,
    -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -132,  -641,
    -641,   827,  -145,   844,   847,  -641,  -641,  -641,  -641,  -641,
    -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,
    -641,  -641,    81,  -641,  -641,  -641,    14,  -641,   390,  -641,
     201,  -641,  -641,  -641,   875,   846,   898,   912,   853,   909,
     914,   925,  -641,   440,  -641,   543,   849,   850,   851,   325,
    -641,  -641,   486,  -641,  -641,  -641,  -641,  -641,  -641,  -641,
    -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,
    -641,  -641,  -641,  -641,  -641,  -641,  -641,   852,  -641,  -641
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int16 yydefact[] =
{
       2,     0,     1,     0,     0,     0,   212,     0,   357,   407,
       0,   422,     0,   264,   398,   239,     0,     0,   105,   155,
     293,     0,     0,   335,     0,   114,     0,   310,     3,     4,
       5,    14,     6,    26,    27,     7,     8,    11,    12,    13,
      16,    17,    18,    19,    20,    21,    22,    23,    25,    24,
      10,     9,    15,    28,    29,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,    62,    63,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,    97,    98,   100,    99,   548,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   531,   547,   534,
     535,   536,   537,   538,   539,   540,   541,   542,   532,   533,
     543,   544,   545,   546,     0,   522,     0,     0,     0,     0,
       0,     0,     0,   515,   516,   517,   518,   519,   520,   521,
       0,     0,   420,     0,     0,   418,   419,     0,   473,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   433,
     434,   435,   470,   439,   465,   466,   467,   468,   443,   436,
     437,   438,   452,   440,   441,   442,   444,   445,   469,   447,
     448,   454,   455,   449,   450,   446,   451,   462,   463,   464,
     460,   461,   453,   458,   459,   456,   457,   471,   472,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   576,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   567,   568,
     569,   570,   571,   572,   573,   575,   574,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
      71,    82,    80,    72,    81,    74,    75,    76,    77,    78,
      79,    73,     0,     0,     0,     0,   129,   130,   131,     0,
       0,   308,     0,     0,   306,   307,     0,   101,     0,     0,
       0,     0,    96,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     530,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   215,   216,   219,   221,   222,   223,
     224,   225,   226,   217,   218,   220,     0,     0,     0,     0,
       0,     0,     0,   514,     0,     0,     0,     0,     0,     0,
       0,   388,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   360,   361,   362,   363,   364,   365,   366,   367,   368,
     370,   369,   371,   375,   372,   373,   374,   413,     0,     0,
       0,   410,   411,   412,     0,     0,   417,   428,     0,     0,
       0,   425,   426,   427,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   432,     0,     0,     0,   279,     0,
       0,     0,     0,   267,   268,   269,   270,   273,   271,   272,
     404,     0,     0,     0,   401,   402,   403,     0,     0,     0,
     241,     0,   252,     0,   250,   251,   253,   254,    68,    67,
      64,    66,    61,    60,     0,     0,     0,     0,   108,   109,
     110,     0,     0,     0,   179,     0,     0,     0,     0,     0,
       0,     0,     0,   158,   159,   160,   161,   162,   165,   166,
     167,   164,   163,   168,     0,     0,     0,     0,     0,   296,
     297,   298,   299,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   566,    83,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,    70,     0,     0,   343,
       0,   338,   339,   340,   132,     0,     0,   128,     0,     0,
       0,     0,     0,     0,     0,   117,   118,   120,   119,   121,
       0,     0,   305,     0,     0,   320,     0,     0,   313,   314,
     315,   316,     0,     0,     0,    95,    30,     0,     0,    35,
       0,    33,    36,    37,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   529,   227,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   214,     0,     0,     0,    32,     0,     0,     0,
     513,   376,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   359,     0,
       0,     0,   409,     0,   416,     0,     0,     0,   424,     0,
       0,     0,     0,    31,     0,     0,    34,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     431,   274,     0,     0,     0,     0,     0,     0,     0,   266,
       0,     0,     0,   400,   255,     0,     0,     0,     0,     0,
     249,     0,   111,     0,     0,     0,   107,   169,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   157,
     300,     0,     0,     0,     0,   295,     0,     0,     0,     0,
       0,     0,     0,     0,   565,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,    69,   341,     0,     0,
       0,   337,     0,   127,     0,   122,     0,     0,     0,     0,
       0,   116,     0,   304,   317,     0,     0,     0,     0,   312,
     104,   103,   102,   563,    41,    42,    43,    44,    45,    40,
      39,   564,     0,    38,   549,   550,   551,   552,   553,   554,
     555,   556,   559,   560,   557,   558,   561,   562,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,    46,     0,
      47,    48,     0,   213,   524,   525,   523,   526,   527,   528,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
      59,     0,     0,     0,     0,     0,     0,   358,     0,     0,
     408,   421,     0,     0,   423,   487,   474,   475,   495,   509,
     510,   503,   502,   478,   479,   490,   482,   480,   481,   485,
     486,   476,   484,   483,   500,   507,   508,   506,   496,   494,
     497,   501,   511,   512,   498,   499,   492,   493,   504,   505,
     489,   488,   491,   477,     0,     0,     0,     0,     0,     0,
     265,     0,     0,   399,     0,     0,     0,   260,   256,   259,
     240,    65,     0,     0,   106,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   156,     0,     0,     0,   294,
     580,   577,   578,   579,   584,   583,   581,   582,    91,    88,
      94,    87,    92,    93,    86,    90,    89,    84,    85,     0,
       0,   336,   133,     0,     0,     0,   145,     0,   137,   138,
     140,   139,     0,     0,     0,     0,   115,   309,     0,     0,
       0,   311,   236,   237,   232,   233,   228,   238,   231,   230,
     229,    52,    53,    54,    55,    56,    57,    58,    51,    50,
     234,     0,    49,   235,   383,   386,   387,   397,   394,   378,
     395,   392,   393,     0,   391,   396,   377,   385,   380,   382,
     381,   379,   384,   414,   415,   429,   430,   277,   278,   287,
     283,   284,   286,   291,   288,   289,   290,   285,     0,   282,
     276,   292,   275,   406,   405,   263,   262,   247,   248,   246,
     245,     0,   244,     0,     0,     0,   112,   113,   177,   174,
     199,     0,   209,   186,   195,     0,   184,   189,     0,   204,
       0,   198,   202,   207,   188,   191,   200,   201,   196,   203,
     192,   208,   194,   190,   193,     0,   182,   170,   172,   178,
     175,   176,   171,   173,   303,   301,   302,   342,   347,   353,
     356,   349,   355,   350,   354,   352,   348,   351,     0,   346,
     141,     0,     0,     0,     0,   136,   124,   123,   125,   126,
     318,   324,   330,   331,   334,   326,   333,   327,   332,   329,
     325,   328,     0,   323,   319,   389,     0,   280,     0,   242,
       0,   261,   258,   257,     0,     0,     0,     0,     0,     0,
       0,     0,   180,     0,   344,     0,     0,     0,     0,     0,
     135,   321,     0,   390,   281,   243,   211,   185,   206,   183,
     210,   205,   197,   187,   181,   345,   142,   144,   143,   153,
     152,   148,   150,   154,   151,   147,   149,     0,   322,   146
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -641,  -641,  -641,  -301,   328,  -116,  -305,  -412,   350,  -641,
     271,   371,  -620,  -641,   115,   122,  -640,  -641,  -641,   901,
    -641,  -641,   341,  -641,  -641,   826,  -641,  -641,  -641,  -641,
    -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,   977,
    -641,  -641,  -641,  -641,  -641,  -641,   577,  -641,  -641,  -641,
    -641,  -641,   499,  -641,  -641,  -641,  -641,  -641,  -641,   843,
    -641,  -641,  -641,  -641,    98,  -641,  -641,  -641,  -641,  -641,
    -641,  -641,  -641,   565,  -641,  -641,  -641,  -641,  -641,  -641,
    -641,  -641,  -641,  -641,  -641,  -641,   -87,  -641,  -641,  -641,
     758,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,
    -641,  -641,  -641,  -641,  -641,  -641,  -641,   -72,  -641,   596,
    -641,  -641,  -641,    16,  -641,  -641,  -641,  -641,  -641,   622,
    -641,  -641,  -641,  -641,  -641,  -641,  -641,   -67,  -641,  -641,
    -641,  -641,   555,  -641,  -641,  -641,  -641,  -641,   845,  -641,
    -641,  -641,  -641,   495,  -641,  -641,  -641,  -641,  -641,   -86,
    -641,  -641,  -641,   525,  -641,  -641,  -641,  -641,   -78,  -641,
    -641,  -641,   718,  -641,  -641,  -641,  -641,  -641,  -641,  -641,
    -641,  -641,  -641,  -641,  -641,  -641,   -58,  -641,  -641,  -641,
    -641,  -641,  -641,  -641,   623,  -641,  -641,  -641,  -641,  -641,
     699,  -641,  -641,  -641,  -641,   935,  -641,  -641,  -641,  -641,
     698,  -641,  -641,  -641,  -641,   892,  -641,  -641,  -641,  -641,
    -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,
    -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,
    -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,
    -641,  -641,  -641,  -641,  -641,  -641,  -641,   949,  -641,  -641,
    -641,  -641,  -641,  -641,  -641,  -641,   976,  -641,  -641,  -641,
    -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,  -641,
    -641,  -641,  -641,  -641,  -641,   854,  -641,  -641,  -641,  -641,
    -641,  -641,  -641,  -641
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
       0,     1,    28,   587,   664,   627,   590,   665,   591,   592,
     593,   800,   829,   830,   831,   999,   917,    29,    30,    68,
     233,   480,   481,    31,   269,   270,   271,   272,   273,   274,
     275,   276,   277,   278,   279,   280,   281,    32,    84,    85,
      86,    87,    88,    33,    70,   487,   488,   489,   490,    34,
      77,   564,   565,   566,   567,   568,   569,    35,   285,   286,
     287,   288,   289,   967,   968,   969,   970,   971,  1113,  1187,
      36,    71,   502,   503,   504,   505,   506,   507,   508,   509,
     510,   511,   512,   513,   730,  1085,  1086,    37,    57,   333,
     334,   335,   336,   337,   338,   339,   340,   341,   342,   343,
     344,   345,    38,    66,   472,   717,  1051,  1052,   473,   474,
     475,  1055,   918,   919,   476,   477,    39,    64,   452,   453,
     454,   455,   456,   457,   458,   704,  1038,  1039,   459,    40,
      72,   518,   519,   520,   521,   522,    41,   293,   294,   295,
      42,    79,   577,   578,   579,   580,   581,   786,  1132,  1133,
      43,    75,   550,   551,   552,   553,   769,  1108,  1109,    44,
      59,   370,   371,   372,   373,   374,   375,   376,   377,   378,
     379,   380,   381,   382,   638,  1013,  1014,   383,   384,   385,
     386,    45,    65,   463,   464,   465,   466,    46,    60,   390,
     391,   392,   393,    47,   144,   145,   146,    48,    62,   400,
     401,   402,   403,    49,   188,   189,   190,   191,   192,   193,
     194,   195,   196,   197,   198,   199,   200,   201,   202,   203,
     204,   205,   206,   207,   208,   209,   210,   211,   212,   213,
     214,   215,   216,   217,   218,   219,   220,   221,   222,   223,
     224,   225,   226,   227,   228,    50,   132,   133,   134,   135,
     136,   137,   138,   139,    51,   106,   107,   108,   109,   110,
     111,   112,   113,   114,   115,   116,   117,   118,   119,   120,
     121,   122,   123,    52,   247,   248,   249,   250,   251,   252,
     253,   254,   255,   256
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
     832,   851,   596,   597,   598,   595,   600,   601,    89,   599,
     142,   963,   602,   603,   604,   605,   606,   607,   283,   688,
     491,  1011,   484,    53,    54,   387,    55,   963,   794,   795,
     796,   797,   798,   125,   283,   397,  1157,  1135,    56,    90,
      91,  1136,   460,  1137,   492,   623,   624,  1138,    92,    80,
    1139,   573,   148,   291,  1140,   126,   127,   149,    58,   150,
     151,   827,   828,   142,   478,   479,   493,    61,   467,   152,
      63,    93,    94,    95,    96,  1152,  1154,   143,   128,  1153,
    1155,   153,   154,   514,    67,    81,    97,    98,    99,   494,
     155,   156,   388,    82,   157,   158,   100,   101,   102,   103,
     104,   573,   588,   589,   660,   547,   485,   105,   588,   802,
      69,   669,   670,   748,   159,   673,   674,   675,   964,   677,
     678,   460,    73,   681,   682,   160,   468,   495,   161,   162,
     143,   515,    74,   691,   964,   469,   694,   470,   163,   164,
      76,   699,   398,   496,   445,   165,   166,   129,   167,   547,
     168,   559,   389,   169,   170,   257,    83,   321,   574,    78,
     292,   354,   399,   355,   124,   356,   140,   516,   446,   461,
     171,   130,   172,   173,   174,   141,   175,   322,   323,  -134,
     176,   291,   147,   486,   229,   357,   965,   131,   258,   177,
     447,   259,  1012,   484,   471,  -134,   387,   397,   497,   559,
     178,   179,   965,   230,   180,   181,   966,   358,   574,   498,
     517,   499,   548,   448,   260,   284,   319,   231,   500,   359,
     501,   360,   966,   841,   842,   261,   556,  1047,   738,   238,
     361,   284,   298,   651,   232,  1114,  1048,   182,   183,   297,
     462,   352,   362,   657,   184,   185,   575,   324,   461,   576,
     262,   186,   235,   187,   325,   236,   548,   301,   560,   788,
     443,   263,   264,   388,   326,   265,   266,   449,   363,   237,
     239,   395,   327,   328,   329,   299,   719,   485,   240,   241,
     242,   282,   330,   243,   244,   245,   246,   364,   292,  1161,
     290,   744,   296,  1162,   450,    80,   575,   365,   300,   576,
     549,   303,   331,   676,   398,   366,   560,   680,   561,   818,
     819,   820,   821,   826,   823,   824,   825,   367,   562,   462,
     827,   828,   304,   389,   399,   491,   332,   563,   305,   712,
     514,    81,   827,  1001,   306,   307,   482,   852,   445,    82,
     855,   467,   451,   267,   549,   268,   308,   309,   368,   492,
     369,   310,   708,   148,   486,   311,   561,   770,   149,   780,
     150,   151,   446,   545,   582,   621,   562,   312,   313,   647,
     152,   493,   314,  1049,   315,   563,   316,   317,   515,  1050,
     318,   346,   153,   154,   447,   347,   348,   349,   350,   571,
     483,   155,   156,   351,   494,   157,   158,   125,  1179,   468,
    1180,   725,    83,   394,   404,   533,   558,   448,   469,  1029,
     470,   554,   405,  1141,   516,   159,   406,   407,   408,   126,
     127,   409,   759,   410,   411,   412,   160,   413,   414,   161,
     162,   415,   495,   416,   417,   418,   419,   531,  1030,   163,
     164,   420,   128,   421,  1060,  1181,   165,   166,   496,   167,
    1061,   168,   422,   423,   169,   170,   424,   517,   425,   426,
    1182,   449,   427,   428,   429,   430,  1031,   471,  1062,  1063,
     431,   171,   432,   172,   173,   174,   433,   175,  1064,   434,
     435,   176,   436,   437,   438,  1183,  1184,   439,   450,   440,
     177,   441,  1158,   442,   523,   524,   525,   526,   257,  1032,
    1033,   178,   179,   497,  1034,   180,   181,   527,   528,   529,
     530,   129,  1065,  1066,   498,  1067,   499,   534,   354,   535,
     355,   536,   356,   500,  1185,   501,  1035,   537,  1186,   538,
     539,   258,   540,   541,   259,   130,   451,   542,   182,   183,
     543,  1068,   357,   544,  1069,   184,   185,   583,   555,   570,
     584,   131,   186,  1070,   187,   585,   586,   260,   594,   608,
     625,  1121,   609,   610,   358,   611,   612,   613,   261,   614,
    1071,   615,  1072,   616,  1036,  1073,   359,   617,   360,   991,
     992,   993,   994,   995,   996,   997,   618,   361,   619,   620,
     626,   628,  1074,   262,  1037,   630,   629,   631,   632,   362,
     653,  1075,   633,  1076,   263,   264,  1077,   634,   265,   266,
     635,  1078,   636,   321,  1079,   637,  1122,   639,  1098,   640,
    1080,  1123,  1081,  1082,   641,   363,   642,   643,     2,     3,
     644,   645,     4,   322,   323,   646,   649,  1083,   650,   654,
     655,   663,  1124,  1084,   364,   656,   667,  1125,     5,   668,
     671,   683,  1126,     6,   365,     7,   684,     8,   687,   689,
     690,   692,   366,   693,     9,   698,  1127,   700,  1128,  1129,
     701,   774,   721,   702,   367,   714,   703,    10,  1099,   705,
     706,    11,    12,  1130,   707,   746,   267,   710,   268,  1131,
     749,   711,   715,   716,   718,   722,   747,    13,   723,  1100,
     724,    14,   727,   324,  1101,   368,   728,   369,   729,  1102,
     325,    15,    16,   731,   732,   733,   734,   735,   736,   737,
     326,   740,   741,  1103,   742,  1104,  1105,   750,   327,   328,
     329,   743,   751,    17,    18,   752,   753,   754,   330,   756,
    1106,   757,   758,   760,   761,   762,  1107,   772,    19,   763,
     764,   765,    89,   782,   659,   238,   661,   662,   331,   666,
     766,   767,   822,    20,   768,   672,   773,   775,  1053,   844,
     776,   777,   679,   778,   779,    21,    22,   783,   685,   686,
     784,   666,   332,    90,    91,   785,   787,    23,   695,   696,
     697,   790,    92,   791,   792,    24,   239,    25,   793,   801,
     804,    26,   805,    27,   240,   241,   242,   806,   807,   243,
     244,   245,   246,   808,   809,    93,    94,    95,    96,   810,
     847,   811,   812,   813,   814,   815,   816,   817,   833,   834,
      97,    98,    99,   835,   836,   837,   840,   838,   839,   843,
     100,   101,   102,   103,   104,   845,   846,   848,   849,   853,
    1054,   105,   850,   854,   856,   857,   858,   859,   860,   862,
     863,   861,   755,   803,   864,   865,   866,   867,   868,   869,
     870,   871,   872,   873,   874,   666,   875,   876,   877,   878,
     879,   880,   881,   882,   883,   884,   885,   886,   887,   888,
     889,   890,   891,   892,   893,   894,   895,   896,   897,   898,
     899,   900,   901,   902,   903,   904,   905,   906,   907,   908,
     909,   916,   911,   912,   910,   914,   915,   913,   922,   923,
     920,   925,   926,   924,   928,   929,   932,   927,   930,   931,
     933,   934,   960,   936,   937,   935,   938,  1166,   939,  1170,
     940,   941,   942,   943,   944,  1002,   945,   946,   947,   998,
     948,   949,   950,   951,   952,   953,   954,   955,   956,   799,
     957,   958,   959,   961,   962,   972,   973,   974,   975,   979,
     234,   978,   976,   977,   980,   981,   982,  1167,   983,   984,
     985,   986,   987,   988,   989,   990,  1000,  1003,  1004,  1005,
    1006,  1007,  1008,  1009,  1010,  1015,  1016,  1017,  1018,  1019,
    1020,  1021,  1022,  1023,  1024,  1025,  1026,  1027,  1028,  1040,
    1041,  1042,  1043,  1044,  1045,  1046,  1056,  1057,  1058,  1059,
    1087,  1088,  1089,  1090,  1091,  1092,  1093,  1094,  1095,  1096,
    1097,  1110,  1156,  1168,  1111,  1112,  1116,  1117,  1118,  1119,
    1120,  1134,  1143,  1169,  1171,  1172,  1144,  1145,  1146,  1147,
    1148,  1149,  1150,  1151,  1159,  1160,  1173,  1176,  1177,  1178,
    1189,   302,   921,   781,   726,  1115,  1174,   739,  1165,   720,
    1142,  1164,   789,   745,   709,   771,  1188,  1175,  1163,   396,
     444,   353,   320,     0,     0,     0,   713,     0,   648,   652,
       0,   622,     0,     0,     0,   546,     0,     0,   658,     0,
       0,   532,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   557,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   572
};

static const yytype_int16 yycheck[] =
{
     620,   641,   307,   308,   309,   306,   311,   312,     1,   310,
       1,     1,   313,   314,   315,   316,   317,   318,     1,   431,
       1,     7,     1,   208,   209,     1,   213,     1,   140,   141,
     142,   143,   144,     1,     1,     1,   181,   208,   213,    32,
      33,   212,     1,   208,    25,   346,   347,   212,    41,     1,
     208,     1,     1,     1,   212,    23,    24,     6,   213,     8,
       9,   206,   207,     1,   133,   134,    47,   213,     1,    18,
     213,    64,    65,    66,    67,   208,   208,    68,    46,   212,
     212,    30,    31,     1,   205,    37,    79,    80,    81,    70,
      39,    40,    68,    45,    43,    44,    89,    90,    91,    92,
      93,     1,   206,   207,   405,     1,    85,   100,   206,   207,
     210,   412,   413,   525,    63,   416,   417,   418,   108,   420,
     421,     1,   213,   424,   425,    74,    59,   108,    77,    78,
      68,    49,   213,   434,   108,    68,   437,    70,    87,    88,
     213,   442,   108,   124,     1,    94,    95,   115,    97,     1,
      99,     1,   128,   102,   103,     1,   108,     1,   108,   213,
     108,     1,   128,     3,   213,     5,   213,    85,    25,   128,
     119,   139,   121,   122,   123,   213,   125,    21,    22,   162,
     129,     1,   213,   162,   213,    25,   176,   155,    34,   138,
      47,    37,   178,     1,   127,   162,     1,     1,   179,     1,
     149,   150,   176,   213,   153,   154,   196,    47,   108,   190,
     128,   192,   108,    70,    60,   198,   209,   213,   199,    59,
     201,    61,   196,   164,   165,    71,   209,    26,   209,     1,
      70,   198,   210,   209,   211,   209,    35,   186,   187,   208,
     199,   209,    82,   209,   193,   194,   196,    91,   128,   199,
      96,   200,   213,   202,    98,   213,   108,   209,   108,   209,
     209,   107,   108,    68,   108,   111,   112,   124,   108,   213,
      42,   209,   116,   117,   118,   210,   209,    85,    50,    51,
      52,   213,   126,    55,    56,    57,    58,   127,   108,   208,
     213,   209,   213,   212,   151,     1,   196,   137,   210,   199,
     196,   210,   146,   419,   108,   145,   108,   423,   158,   610,
     611,   612,   613,   618,   615,   616,   617,   157,   168,   199,
     206,   207,   210,   128,   128,     1,   170,   177,   210,   209,
       1,    37,   206,   207,   210,   210,   208,   642,     1,    45,
     645,     1,   199,   189,   196,   191,   210,   210,   188,    25,
     190,   210,   209,     1,   162,   210,   158,   209,     6,   209,
       8,     9,    25,   209,   205,   209,   168,   210,   210,   209,
      18,    47,   210,   172,   210,   177,   210,   210,    49,   178,
     210,   210,    30,    31,    47,   210,   210,   210,   210,   209,
     208,    39,    40,   210,    70,    43,    44,     1,    73,    59,
      75,   209,   108,   210,   210,   208,   162,    70,    68,    19,
      70,   208,   210,  1053,    85,    63,   210,   210,   210,    23,
      24,   210,   538,   210,   210,   210,    74,   210,   210,    77,
      78,   210,   108,   210,   210,   210,   210,   209,    48,    87,
      88,   210,    46,   210,     4,   120,    94,    95,   124,    97,
      10,    99,   210,   210,   102,   103,   210,   128,   210,   210,
     135,   124,   210,   210,   210,   210,    76,   127,    28,    29,
     210,   119,   210,   121,   122,   123,   210,   125,    38,   210,
     210,   129,   210,   210,   210,   160,   161,   210,   151,   210,
     138,   210,  1112,   210,   210,   210,   210,   210,     1,   109,
     110,   149,   150,   179,   114,   153,   154,   210,   210,   210,
     210,   115,    72,    73,   190,    75,   192,   210,     1,   210,
       3,   210,     5,   199,   199,   201,   136,   210,   203,   210,
     210,    34,   210,   210,    37,   139,   199,   210,   186,   187,
     210,   101,    25,   210,   104,   193,   194,   205,   210,   210,
     205,   155,   200,   113,   202,   208,   207,    60,   185,   208,
     185,    75,   208,   210,    47,   210,   210,   210,    71,   210,
     130,   210,   132,   210,   184,   135,    59,   210,    61,    11,
      12,    13,    14,    15,    16,    17,   210,    70,   210,   210,
     207,   205,   152,    96,   204,   208,   205,   208,   210,    82,
     205,   161,   210,   163,   107,   108,   166,   210,   111,   112,
     210,   171,   210,     1,   174,   210,   130,   210,    75,   210,
     180,   135,   182,   183,   210,   108,   210,   210,     0,     1,
     210,   210,     4,    21,    22,   210,   210,   197,   210,   208,
     210,   207,   156,   203,   127,   210,   185,   161,    20,   185,
     185,   205,   166,    25,   137,    27,   185,    29,   185,   205,
     185,   185,   145,   185,    36,   185,   180,   208,   182,   183,
     208,   213,   212,   210,   157,   208,   210,    49,   135,   210,
     210,    53,    54,   197,   210,   185,   189,   210,   191,   203,
     205,   210,   210,   210,   210,   208,   185,    69,   210,   156,
     210,    73,   208,    91,   161,   188,   210,   190,   210,   166,
      98,    83,    84,   210,   210,   210,   210,   210,   210,   210,
     108,   208,   210,   180,   210,   182,   183,   185,   116,   117,
     118,   210,   205,   105,   106,   185,   185,   208,   126,   205,
     197,   185,   205,   205,   205,   205,   203,   185,   120,   205,
     205,   205,     1,   205,   404,     1,   406,   407,   146,   409,
     208,   208,   205,   135,   210,   415,   208,   208,   195,   185,
     210,   210,   422,   210,   210,   147,   148,   208,   428,   429,
     208,   431,   170,    32,    33,   210,   210,   159,   438,   439,
     440,   208,    41,   208,   208,   167,    42,   169,   208,   208,
     208,   173,   208,   175,    50,    51,    52,   208,   208,    55,
      56,    57,    58,   208,   208,    64,    65,    66,    67,   208,
     210,   208,   208,   208,   208,   208,   208,   208,   208,   208,
      79,    80,    81,   208,   208,   208,   205,   208,   208,   205,
      89,    90,    91,    92,    93,   205,   205,   205,   205,   205,
     212,   100,   207,   205,   205,   208,   205,   205,   208,   205,
     205,   208,   534,   592,   208,   208,   208,   208,   208,   208,
     208,   208,   208,   208,   208,   525,   208,   208,   208,   208,
     208,   208,   208,   208,   208,   208,   208,   208,   208,   208,
     208,   208,   208,   208,   208,   208,   208,   208,   208,   208,
     208,   208,   208,   208,   208,   205,   185,   210,   205,   205,
     205,   210,   205,   205,   208,   205,   205,   208,   205,   205,
     208,   205,   185,   208,   205,   205,   185,   210,   205,   205,
     205,   205,   210,   205,   205,   208,   205,    62,   208,    86,
     208,   208,   208,   208,   208,   830,   208,   208,   208,   827,
     208,   208,   208,   208,   208,   208,   208,   208,   208,   588,
     208,   208,   205,   208,   208,   205,   205,   205,   205,   210,
      69,   205,   208,   208,   205,   208,   208,   131,   208,   208,
     208,   208,   208,   208,   208,   208,   208,   208,   208,   208,
     208,   208,   208,   208,   208,   208,   208,   208,   208,   208,
     208,   208,   208,   208,   208,   208,   208,   208,   208,   208,
     208,   208,   208,   208,   208,   208,   208,   208,   208,   208,
     208,   208,   208,   208,   208,   208,   208,   208,   208,   208,
     208,   208,   205,   135,   210,   210,   208,   208,   208,   208,
     208,   208,   208,   131,   135,   131,   211,   211,   211,   211,
     211,   211,   211,   211,   210,   208,   131,   208,   208,   208,
     208,    84,   721,   564,   487,   967,  1153,   502,  1140,   473,
    1054,  1138,   577,   518,   452,   550,  1162,  1155,  1136,   144,
     188,   132,   106,    -1,    -1,    -1,   463,    -1,   370,   390,
      -1,   333,    -1,    -1,    -1,   269,    -1,    -1,   400,    -1,
      -1,   247,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   285,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   293
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_int16 yystos[] =
{
       0,   215,     0,     1,     4,    20,    25,    27,    29,    36,
      49,    53,    54,    69,    73,    83,    84,   105,   106,   120,
     135,   147,   148,   159,   167,   169,   173,   175,   216,   231,
     232,   237,   251,   257,   263,   271,   284,   301,   316,   330,
     343,   350,   354,   364,   373,   395,   401,   407,   411,   417,
     459,   468,   487,   208,   209,   213,   213,   302,   213,   374,
     402,   213,   412,   213,   331,   396,   317,   205,   233,   210,
     258,   285,   344,   213,   213,   365,   213,   264,   213,   355,
       1,    37,    45,   108,   252,   253,   254,   255,   256,     1,
      32,    33,    41,    64,    65,    66,    67,    79,    80,    81,
      89,    90,    91,    92,    93,   100,   469,   470,   471,   472,
     473,   474,   475,   476,   477,   478,   479,   480,   481,   482,
     483,   484,   485,   486,   213,     1,    23,    24,    46,   115,
     139,   155,   460,   461,   462,   463,   464,   465,   466,   467,
     213,   213,     1,    68,   408,   409,   410,   213,     1,     6,
       8,     9,    18,    30,    31,    39,    40,    43,    44,    63,
      74,    77,    78,    87,    88,    94,    95,    97,    99,   102,
     103,   119,   121,   122,   123,   125,   129,   138,   149,   150,
     153,   154,   186,   187,   193,   194,   200,   202,   418,   419,
     420,   421,   422,   423,   424,   425,   426,   427,   428,   429,
     430,   431,   432,   433,   434,   435,   436,   437,   438,   439,
     440,   441,   442,   443,   444,   445,   446,   447,   448,   449,
     450,   451,   452,   453,   454,   455,   456,   457,   458,   213,
     213,   213,   211,   234,   233,   213,   213,   213,     1,    42,
      50,    51,    52,    55,    56,    57,    58,   488,   489,   490,
     491,   492,   493,   494,   495,   496,   497,     1,    34,    37,
      60,    71,    96,   107,   108,   111,   112,   189,   191,   238,
     239,   240,   241,   242,   243,   244,   245,   246,   247,   248,
     249,   250,   213,     1,   198,   272,   273,   274,   275,   276,
     213,     1,   108,   351,   352,   353,   213,   208,   210,   210,
     210,   209,   253,   210,   210,   210,   210,   210,   210,   210,
     210,   210,   210,   210,   210,   210,   210,   210,   210,   209,
     470,     1,    21,    22,    91,    98,   108,   116,   117,   118,
     126,   146,   170,   303,   304,   305,   306,   307,   308,   309,
     310,   311,   312,   313,   314,   315,   210,   210,   210,   210,
     210,   210,   209,   461,     1,     3,     5,    25,    47,    59,
      61,    70,    82,   108,   127,   137,   145,   157,   188,   190,
     375,   376,   377,   378,   379,   380,   381,   382,   383,   384,
     385,   386,   387,   391,   392,   393,   394,     1,    68,   128,
     403,   404,   405,   406,   210,   209,   409,     1,   108,   128,
     413,   414,   415,   416,   210,   210,   210,   210,   210,   210,
     210,   210,   210,   210,   210,   210,   210,   210,   210,   210,
     210,   210,   210,   210,   210,   210,   210,   210,   210,   210,
     210,   210,   210,   210,   210,   210,   210,   210,   210,   210,
     210,   210,   210,   209,   419,     1,    25,    47,    70,   124,
     151,   199,   332,   333,   334,   335,   336,   337,   338,   342,
       1,   128,   199,   397,   398,   399,   400,     1,    59,    68,
      70,   127,   318,   322,   323,   324,   328,   329,   133,   134,
     235,   236,   208,   208,     1,    85,   162,   259,   260,   261,
     262,     1,    25,    47,    70,   108,   124,   179,   190,   192,
     199,   201,   286,   287,   288,   289,   290,   291,   292,   293,
     294,   295,   296,   297,     1,    49,    85,   128,   345,   346,
     347,   348,   349,   210,   210,   210,   210,   210,   210,   210,
     210,   209,   489,   208,   210,   210,   210,   210,   210,   210,
     210,   210,   210,   210,   210,   209,   239,     1,   108,   196,
     366,   367,   368,   369,   208,   210,   209,   273,   162,     1,
     108,   158,   168,   177,   265,   266,   267,   268,   269,   270,
     210,   209,   352,     1,   108,   196,   199,   356,   357,   358,
     359,   360,   205,   205,   205,   208,   207,   217,   206,   207,
     220,   222,   223,   224,   185,   217,   220,   220,   220,   217,
     220,   220,   217,   217,   217,   217,   217,   217,   208,   208,
     210,   210,   210,   210,   210,   210,   210,   210,   210,   210,
     210,   209,   304,   217,   217,   185,   207,   219,   205,   205,
     208,   208,   210,   210,   210,   210,   210,   210,   388,   210,
     210,   210,   210,   210,   210,   210,   210,   209,   376,   210,
     210,   209,   404,   205,   208,   210,   210,   209,   414,   222,
     217,   222,   222,   207,   218,   221,   222,   185,   185,   217,
     217,   185,   222,   217,   217,   217,   219,   217,   217,   222,
     219,   217,   217,   205,   185,   222,   222,   185,   221,   205,
     185,   217,   185,   185,   217,   222,   222,   222,   185,   217,
     208,   208,   210,   210,   339,   210,   210,   210,   209,   333,
     210,   210,   209,   398,   208,   210,   210,   319,   210,   209,
     323,   212,   208,   210,   210,   209,   260,   208,   210,   210,
     298,   210,   210,   210,   210,   210,   210,   210,   209,   287,
     208,   210,   210,   210,   209,   346,   185,   185,   221,   205,
     185,   205,   185,   185,   208,   218,   205,   185,   205,   219,
     205,   205,   205,   205,   205,   205,   208,   208,   210,   370,
     209,   367,   185,   208,   213,   208,   210,   210,   210,   210,
     209,   266,   205,   208,   208,   210,   361,   210,   209,   357,
     208,   208,   208,   208,   140,   141,   142,   143,   144,   225,
     225,   208,   207,   224,   208,   208,   208,   208,   208,   208,
     208,   208,   208,   208,   208,   208,   208,   208,   217,   217,
     217,   217,   205,   217,   217,   217,   220,   206,   207,   226,
     227,   228,   226,   208,   208,   208,   208,   208,   208,   208,
     205,   164,   165,   205,   185,   205,   205,   210,   205,   205,
     207,   230,   220,   205,   205,   220,   205,   208,   205,   205,
     208,   208,   205,   205,   208,   208,   208,   208,   208,   208,
     208,   208,   208,   208,   208,   208,   208,   208,   208,   208,
     208,   208,   208,   208,   208,   208,   208,   208,   208,   208,
     208,   208,   208,   208,   208,   208,   208,   208,   208,   208,
     208,   208,   208,   208,   205,   185,   210,   205,   205,   205,
     208,   205,   205,   208,   205,   205,   210,   230,   326,   327,
     208,   236,   205,   205,   208,   205,   185,   210,   205,   205,
     205,   205,   185,   205,   205,   208,   205,   205,   205,   208,
     208,   208,   208,   208,   208,   208,   208,   208,   208,   208,
     208,   208,   208,   208,   208,   208,   208,   208,   208,   205,
     210,   208,   208,     1,   108,   176,   196,   277,   278,   279,
     280,   281,   205,   205,   205,   205,   208,   208,   205,   210,
     205,   208,   208,   208,   208,   208,   208,   208,   208,   208,
     208,    11,    12,    13,    14,    15,    16,    17,   229,   229,
     208,   207,   228,   208,   208,   208,   208,   208,   208,   208,
     208,     7,   178,   389,   390,   208,   208,   208,   208,   208,
     208,   208,   208,   208,   208,   208,   208,   208,   208,    19,
      48,    76,   109,   110,   114,   136,   184,   204,   340,   341,
     208,   208,   208,   208,   208,   208,   208,    26,    35,   172,
     178,   320,   321,   195,   212,   325,   208,   208,   208,   208,
       4,    10,    28,    29,    38,    72,    73,    75,   101,   104,
     113,   130,   132,   135,   152,   161,   163,   166,   171,   174,
     180,   182,   183,   197,   203,   299,   300,   208,   208,   208,
     208,   208,   208,   208,   208,   208,   208,   208,    75,   135,
     156,   161,   166,   180,   182,   183,   197,   203,   371,   372,
     208,   210,   210,   282,   209,   278,   208,   208,   208,   208,
     208,    75,   130,   135,   156,   161,   166,   180,   182,   183,
     197,   203,   362,   363,   208,   208,   212,   208,   212,   208,
     212,   230,   327,   208,   211,   211,   211,   211,   211,   211,
     211,   211,   208,   212,   208,   212,   205,   181,   226,   210,
     208,   208,   212,   390,   341,   321,    62,   131,   135,   131,
      86,   135,   131,   131,   300,   372,   208,   208,   208,    73,
      75,   120,   135,   160,   161,   199,   203,   283,   363,   208
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_int16 yyr1[] =
{
       0,   214,   215,   215,   216,   216,   216,   216,   216,   216,
     216,   216,   216,   216,   216,   216,   216,   216,   216,   216,
     216,   216,   216,   216,   216,   216,   216,   216,   216,   216,
     217,   218,   219,   220,   221,   222,   222,   223,   223,   224,
     224,   225,   225,   225,   225,   225,   226,   226,   227,   227,
     228,   228,   229,   229,   229,   229,   229,   229,   229,   230,
     231,   232,   233,   234,   234,   235,   235,   236,   236,   237,
     238,   238,   239,   239,   239,   239,   239,   239,   239,   239,
     239,   239,   239,   239,   240,   241,   242,   243,   244,   245,
     246,   247,   248,   249,   250,   251,   252,   252,   253,   253,
     253,   253,   254,   255,   256,   258,   257,   259,   259,   260,
     260,   260,   261,   262,   264,   263,   265,   265,   266,   266,
     266,   266,   266,   267,   268,   269,   270,   271,   272,   272,
     273,   273,   273,   274,   276,   275,   277,   277,   278,   278,
     278,   278,   279,   280,   280,   282,   281,   283,   283,   283,
     283,   283,   283,   283,   283,   285,   284,   286,   286,   287,
     287,   287,   287,   287,   287,   287,   287,   287,   287,   287,
     288,   289,   290,   291,   292,   293,   294,   295,   296,   298,
     297,   299,   299,   300,   300,   300,   300,   300,   300,   300,
     300,   300,   300,   300,   300,   300,   300,   300,   300,   300,
     300,   300,   300,   300,   300,   300,   300,   300,   300,   300,
     300,   300,   302,   301,   303,   303,   304,   304,   304,   304,
     304,   304,   304,   304,   304,   304,   304,   304,   305,   306,
     307,   308,   309,   310,   311,   312,   313,   314,   315,   317,
     316,   319,   318,   320,   320,   321,   321,   321,   321,   322,
     322,   323,   323,   323,   323,   323,   325,   324,   326,   326,
     327,   327,   328,   329,   331,   330,   332,   332,   333,   333,
     333,   333,   333,   333,   333,   334,   335,   336,   337,   339,
     338,   340,   340,   341,   341,   341,   341,   341,   341,   341,
     341,   341,   342,   344,   343,   345,   345,   346,   346,   346,
     346,   347,   348,   349,   350,   351,   351,   352,   352,   353,
     355,   354,   356,   356,   357,   357,   357,   357,   358,   359,
     361,   360,   362,   362,   363,   363,   363,   363,   363,   363,
     363,   363,   363,   363,   363,   365,   364,   366,   366,   367,
     367,   367,   368,   370,   369,   371,   371,   372,   372,   372,
     372,   372,   372,   372,   372,   372,   372,   374,   373,   375,
     375,   376,   376,   376,   376,   376,   376,   376,   376,   376,
     376,   376,   376,   376,   376,   376,   376,   377,   378,   379,
     380,   381,   382,   383,   384,   385,   386,   386,   388,   387,
     389,   389,   390,   390,   391,   392,   393,   394,   396,   395,
     397,   397,   398,   398,   398,   399,   400,   402,   401,   403,
     403,   404,   404,   404,   405,   406,   407,   408,   408,   409,
     409,   410,   412,   411,   413,   413,   414,   414,   414,   415,
     416,   417,   418,   418,   419,   419,   419,   419,   419,   419,
     419,   419,   419,   419,   419,   419,   419,   419,   419,   419,
     419,   419,   419,   419,   419,   419,   419,   419,   419,   419,
     419,   419,   419,   419,   419,   419,   419,   419,   419,   419,
     419,   419,   419,   419,   420,   421,   422,   423,   424,   425,
     426,   427,   428,   429,   430,   431,   432,   433,   434,   435,
     436,   437,   438,   439,   440,   441,   442,   443,   444,   445,
     446,   447,   448,   449,   450,   451,   452,   453,   454,   455,
     456,   457,   458,   459,   460,   460,   461,   461,   461,   461,
     461,   461,   461,   462,   463,   464,   465,   466,   467,   468,
     469,   469,   470,   470,   470,   470,   470,   470,   470,   470,
     470,   470,   470,   470,   470,   470,   470,   470,   470,   471,
     472,   473,   474,   475,   476,   477,   478,   479,   480,   481,
     482,   483,   484,   485,   486,   487,   488,   488,   489,   489,
     489,   489,   489,   489,   489,   489,   489,   490,   491,   492,
     493,   494,   495,   496,   497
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
       1,     1,     1,     2,     4,     4,     4,     4,     4,     4,
       4,     4,     4,     4,     4,     5,     2,     1,     1,     1,
       1,     2,     4,     4,     4,     0,     6,     2,     1,     1,
       1,     2,     4,     4,     0,     6,     2,     1,     1,     1,
       1,     1,     2,     4,     4,     4,     4,     5,     2,     1,
       1,     1,     2,     4,     0,     6,     2,     1,     1,     1,
       1,     2,     4,     4,     4,     0,     5,     1,     1,     1,
       1,     1,     1,     1,     1,     0,     6,     2,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     2,
       4,     4,     4,     4,     4,     4,     4,     4,     4,     0,
       5,     3,     1,     3,     1,     3,     1,     3,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     3,     1,     1,
       1,     1,     1,     1,     1,     3,     3,     1,     1,     1,
       3,     3,     0,     6,     2,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     2,     4,     4,
       4,     4,     4,     4,     4,     4,     4,     4,     4,     0,
       6,     0,     5,     3,     1,     1,     1,     1,     1,     2,
       1,     1,     1,     1,     1,     2,     0,     5,     3,     1,
       1,     3,     4,     4,     0,     6,     2,     1,     1,     1,
       1,     1,     1,     1,     2,     4,     4,     4,     4,     0,
       5,     3,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     4,     0,     6,     2,     1,     1,     1,     1,
       2,     4,     4,     4,     5,     2,     1,     1,     1,     4,
       0,     6,     2,     1,     1,     1,     1,     2,     4,     4,
       0,     5,     3,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     0,     6,     2,     1,     1,
       1,     2,     4,     0,     5,     3,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     0,     6,     2,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     2,     4,     4,     4,
       4,     4,     4,     4,     4,     4,     4,     4,     0,     5,
       3,     1,     1,     1,     4,     4,     4,     4,     0,     6,
       2,     1,     1,     1,     1,     4,     4,     0,     6,     2,
       1,     1,     1,     1,     4,     4,     5,     2,     1,     1,
       1,     4,     0,     6,     2,     1,     1,     1,     1,     4,
       4,     5,     2,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     4,     4,     4,     4,     4,     4,
       4,     4,     4,     4,     4,     4,     4,     4,     4,     4,
       4,     4,     4,     4,     4,     4,     4,     4,     4,     4,
       4,     4,     4,     4,     4,     4,     4,     4,     4,     4,
       4,     4,     4,     5,     2,     1,     1,     1,     1,     1,
       1,     1,     1,     4,     4,     4,     4,     4,     4,     5,
       2,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     4,
       4,     4,     4,     4,     4,     4,     4,     4,     4,     4,
       4,     4,     4,     4,     4,     5,     2,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     4,     4,     4,
       4,     4,     4,     4,     4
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
#line 436 "conf_parser.y"
            { io_free(((*yyvaluep).string)); }
#line 2716 "conf_parser.c"
        break;

    case YYSYMBOL_module_string: /* module_string  */
#line 436 "conf_parser.y"
            { io_free(((*yyvaluep).string)); }
#line 2722 "conf_parser.c"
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
#line 473 "conf_parser.y"
{
  if ((yyvsp[0].uintmax_number) > UINT_MAX)
  {
    yyerror("Integer literal out of range");
    YYERROR;
  }

  (yyval.unsigned_number) = (unsigned int)(yyvsp[0].uintmax_number);
}
#line 3003 "conf_parser.c"
    break;

  case 31: /* uint32_number: NUMBER  */
#line 484 "conf_parser.y"
{
  if ((yyvsp[0].uintmax_number) > UINT32_MAX)
  {
    yyerror("Integer literal out of range");
    YYERROR;
  }

  (yyval.uint32_number) = (uint32_t)(yyvsp[0].uintmax_number);
}
#line 3017 "conf_parser.c"
    break;

  case 32: /* size_number: NUMBER  */
#line 495 "conf_parser.y"
{
  if ((yyvsp[0].uintmax_number) > SIZE_MAX)
  {
    yyerror("Integer literal out of range");
    YYERROR;
  }

  (yyval.size_number) = (size_t)(yyvsp[0].uintmax_number);
}
#line 3031 "conf_parser.c"
    break;

  case 33: /* unsigned_timespec: uintmax_timespec  */
#line 506 "conf_parser.y"
{
  if ((yyvsp[0].uintmax_number) > UINT_MAX)
  {
    yyerror("Duration out of range");
    YYERROR;
  }

  (yyval.unsigned_number) = (unsigned int)(yyvsp[0].uintmax_number);
}
#line 3045 "conf_parser.c"
    break;

  case 34: /* uint32_timespec: uintmax_timespec  */
#line 517 "conf_parser.y"
{
  if ((yyvsp[0].uintmax_number) > UINT32_MAX)
  {
    yyerror("Duration out of range");
    YYERROR;
  }

  (yyval.uint32_number) = (uint32_t)(yyvsp[0].uintmax_number);
}
#line 3059 "conf_parser.c"
    break;

  case 35: /* uintmax_timespec: NUMBER  */
#line 528 "conf_parser.y"
{
  if ((yyvsp[0].uintmax_number) != 0)
  {
    yyerror("Nonzero durations require a unit");
    YYERROR;
  }

  (yyval.uintmax_number) = 0;
}
#line 3073 "conf_parser.c"
    break;

  case 38: /* time_components: time_components time_component  */
#line 539 "conf_parser.y"
{
  if (!_conf_parser_quantity_add((yyvsp[-1].uintmax_number), (yyvsp[0].uintmax_number), 1U, &(yyval.uintmax_number)))
  {
    yyerror("Duration out of range");
    YYERROR;
  }
}
#line 3085 "conf_parser.c"
    break;

  case 39: /* time_component: NUMBER time_unit  */
#line 548 "conf_parser.y"
{
  if (!_conf_parser_quantity_add(0, (yyvsp[-1].uintmax_number), (yyvsp[0].uintmax_number), &(yyval.uintmax_number)))
  {
    yyerror("Duration out of range");
    YYERROR;
  }
}
#line 3097 "conf_parser.c"
    break;

  case 40: /* time_component: DECIMAL time_unit  */
#line 555 "conf_parser.y"
{
  const enum conf_quantity_status status = _conf_parser_quantity_from_decimal((yyvsp[-1].string), (yyvsp[0].uintmax_number), &(yyval.uintmax_number));
  io_free((yyvsp[-1].string));

  if (status != CONF_QUANTITY_OK)
  {
    yyerror(status == CONF_QUANTITY_INEXACT ? "Duration component must resolve to whole seconds" : "Duration out of range");
    YYERROR;
  }
}
#line 3112 "conf_parser.c"
    break;

  case 41: /* time_unit: SECONDS  */
#line 566 "conf_parser.y"
                   { (yyval.uintmax_number) = UINTMAX_C(1); }
#line 3118 "conf_parser.c"
    break;

  case 42: /* time_unit: MINUTES  */
#line 567 "conf_parser.y"
                   { (yyval.uintmax_number) = UINTMAX_C(60); }
#line 3124 "conf_parser.c"
    break;

  case 43: /* time_unit: HOURS  */
#line 568 "conf_parser.y"
                   { (yyval.uintmax_number) = UINTMAX_C(60) * 60U; }
#line 3130 "conf_parser.c"
    break;

  case 44: /* time_unit: DAYS  */
#line 569 "conf_parser.y"
                   { (yyval.uintmax_number) = UINTMAX_C(60) * 60U * 24U; }
#line 3136 "conf_parser.c"
    break;

  case 45: /* time_unit: WEEKS  */
#line 570 "conf_parser.y"
                   { (yyval.uintmax_number) = UINTMAX_C(60) * 60U * 24U * 7U; }
#line 3142 "conf_parser.c"
    break;

  case 46: /* unsigned_sizespec: NUMBER  */
#line 574 "conf_parser.y"
{
  if ((yyvsp[0].uintmax_number) != 0)
  {
    yyerror("Nonzero sizes require a unit");
    YYERROR;
  }

  (yyval.unsigned_number) = 0;
}
#line 3156 "conf_parser.c"
    break;

  case 47: /* unsigned_sizespec: size_components  */
#line 583 "conf_parser.y"
{
  if ((yyvsp[0].uintmax_number) > UINT_MAX)
  {
    yyerror("Size out of range");
    YYERROR;
  }

  (yyval.unsigned_number) = (unsigned int)(yyvsp[0].uintmax_number);
}
#line 3170 "conf_parser.c"
    break;

  case 49: /* size_components: size_components size_component  */
#line 594 "conf_parser.y"
{
  if (!_conf_parser_quantity_add((yyvsp[-1].uintmax_number), (yyvsp[0].uintmax_number), 1U, &(yyval.uintmax_number)))
  {
    yyerror("Size out of range");
    YYERROR;
  }
}
#line 3182 "conf_parser.c"
    break;

  case 50: /* size_component: NUMBER size_unit  */
#line 603 "conf_parser.y"
{
  if (!_conf_parser_quantity_add(0, (yyvsp[-1].uintmax_number), (yyvsp[0].uintmax_number), &(yyval.uintmax_number)))
  {
    yyerror("Size out of range");
    YYERROR;
  }
}
#line 3194 "conf_parser.c"
    break;

  case 51: /* size_component: DECIMAL size_unit  */
#line 610 "conf_parser.y"
{
  const enum conf_quantity_status status = _conf_parser_quantity_from_decimal((yyvsp[-1].string), (yyvsp[0].uintmax_number), &(yyval.uintmax_number));
  io_free((yyvsp[-1].string));

  if (status != CONF_QUANTITY_OK)
  {
    yyerror(status == CONF_QUANTITY_INEXACT ? "Size component must resolve to whole bytes" : "Size out of range");
    YYERROR;
  }
}
#line 3209 "conf_parser.c"
    break;

  case 52: /* size_unit: BYTES  */
#line 621 "conf_parser.y"
                   { (yyval.uintmax_number) = UINTMAX_C(1); }
#line 3215 "conf_parser.c"
    break;

  case 53: /* size_unit: KBYTES  */
#line 622 "conf_parser.y"
                   { (yyval.uintmax_number) = UINTMAX_C(1000); }
#line 3221 "conf_parser.c"
    break;

  case 54: /* size_unit: KIBYTES  */
#line 623 "conf_parser.y"
                   { (yyval.uintmax_number) = UINTMAX_C(1024); }
#line 3227 "conf_parser.c"
    break;

  case 55: /* size_unit: MBYTES  */
#line 624 "conf_parser.y"
                   { (yyval.uintmax_number) = UINTMAX_C(1000) * 1000U; }
#line 3233 "conf_parser.c"
    break;

  case 56: /* size_unit: MIBYTES  */
#line 625 "conf_parser.y"
                   { (yyval.uintmax_number) = UINTMAX_C(1024) * 1024U; }
#line 3239 "conf_parser.c"
    break;

  case 57: /* size_unit: GBYTES  */
#line 626 "conf_parser.y"
                   { (yyval.uintmax_number) = UINTMAX_C(1000) * 1000U * 1000U; }
#line 3245 "conf_parser.c"
    break;

  case 58: /* size_unit: GIBYTES  */
#line 627 "conf_parser.y"
                   { (yyval.uintmax_number) = UINTMAX_C(1024) * 1024U * 1024U; }
#line 3251 "conf_parser.c"
    break;

  case 59: /* port_number: NUMBER  */
#line 631 "conf_parser.y"
{
  if ((yyvsp[0].uintmax_number) > UINT16_MAX)
  {
    yyerror("Port out of range");
    YYERROR;
  }

  (yyval.unsigned_number) = (unsigned int)(yyvsp[0].uintmax_number);
}
#line 3265 "conf_parser.c"
    break;

  case 60: /* module_base_path_entry: MODULE_BASE_PATH '=' module_string ';'  */
#line 646 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    struct module_error_info error;
    if (module_config_set_base_path(conf_parser_ctx.module_config, (yyvsp[-1].string), &error) != MODULE_SUCCESS)
      conf_report_module_error(error.message);
  }
  io_free((yyvsp[-1].string));
}
#line 3279 "conf_parser.c"
    break;

  case 61: /* loadmodule_entry: LOADMODULE module_string module_attributes ';'  */
#line 661 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    struct module_error_info error;
    if (module_config_add(conf_parser_ctx.module_config, (yyvsp[-2].string), (module_flags_t)(yyvsp[-1].unsigned_number), &error) != MODULE_SUCCESS)
      conf_report_module_error(error.message);
  }
  io_free((yyvsp[-2].string));
}
#line 3293 "conf_parser.c"
    break;

  case 62: /* module_string: QSTRING  */
#line 673 "conf_parser.y"
{
  (yyval.string) = io_strdup((yyvsp[0].string));
}
#line 3301 "conf_parser.c"
    break;

  case 63: /* module_attributes: %empty  */
#line 678 "conf_parser.y"
{
  (yyval.unsigned_number) = 0;
}
#line 3309 "conf_parser.c"
    break;

  case 64: /* module_attributes: ':' module_attributes_items  */
#line 681 "conf_parser.y"
{
  (yyval.unsigned_number) = (yyvsp[0].unsigned_number);
}
#line 3317 "conf_parser.c"
    break;

  case 65: /* module_attributes_items: module_attributes_items ',' module_attributes_item  */
#line 686 "conf_parser.y"
{
  (yyval.unsigned_number) = (yyvsp[-2].unsigned_number) | (yyvsp[0].unsigned_number);
}
#line 3325 "conf_parser.c"
    break;

  case 66: /* module_attributes_items: module_attributes_item  */
#line 689 "conf_parser.y"
{
  (yyval.unsigned_number) = (yyvsp[0].unsigned_number);
}
#line 3333 "conf_parser.c"
    break;

  case 67: /* module_attributes_item: RESIDENT  */
#line 694 "conf_parser.y"
{
  (yyval.unsigned_number) = MODULE_FLAG_NO_DEACTIVATE;
}
#line 3341 "conf_parser.c"
    break;

  case 68: /* module_attributes_item: REQUIRED  */
#line 697 "conf_parser.y"
{
  (yyval.unsigned_number) = MODULE_FLAG_NO_REMOVE;
}
#line 3349 "conf_parser.c"
    break;

  case 84: /* serverinfo_tls_certificate_file: TLS_CERTIFICATE_FILE '=' QSTRING ';'  */
#line 723 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    io_free(ConfigServerInfo.tls_certificate_file);
    ConfigServerInfo.tls_certificate_file = io_strdup(yylval.string);
  }
}
#line 3361 "conf_parser.c"
    break;

  case 85: /* serverinfo_tls_private_key_file: TLS_PRIVATE_KEY_FILE '=' QSTRING ';'  */
#line 732 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    io_free(ConfigServerInfo.tls_private_key_file);
    ConfigServerInfo.tls_private_key_file = io_strdup(yylval.string);
  }
}
#line 3373 "conf_parser.c"
    break;

  case 86: /* serverinfo_name: NAME '=' QSTRING ';'  */
#line 741 "conf_parser.y"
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
#line 3390 "conf_parser.c"
    break;

  case 87: /* serverinfo_sid: IRCD_SID '=' QSTRING ';'  */
#line 755 "conf_parser.y"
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
#line 3407 "conf_parser.c"
    break;

  case 88: /* serverinfo_description: DESCRIPTION '=' QSTRING ';'  */
#line 769 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    io_free(ConfigServerInfo.description);
    ConfigServerInfo.description = io_strdup(yylval.string);
    strlcpy(me.info, ConfigServerInfo.description, sizeof(me.info));
  }
}
#line 3420 "conf_parser.c"
    break;

  case 89: /* serverinfo_network_name: NETWORK_NAME '=' QSTRING ';'  */
#line 779 "conf_parser.y"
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
#line 3437 "conf_parser.c"
    break;

  case 90: /* serverinfo_network_description: NETWORK_DESCRIPTION '=' QSTRING ';'  */
#line 793 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  io_free(ConfigServerInfo.network_description);
  ConfigServerInfo.network_description = io_strdup(yylval.string);
}
#line 3449 "conf_parser.c"
    break;

  case 91: /* serverinfo_default_max_clients: DEFAULT_MAX_CLIENTS '=' uint32_number ';'  */
#line 802 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  const uint32_t limit = ircd_get_max_clients_limit();
  if ((yyvsp[-1].uint32_number) == 0)
  {
    conf_report_warning("default_max_clients too low, setting to 1");
    ConfigServerInfo.default_max_clients = 1;
  }
  else if ((yyvsp[-1].uint32_number) > limit)
  {
    char buf[IRCD_BUFSIZE];

    snprintf(buf, sizeof(buf), "default_max_clients too high, setting to %" PRIu32, limit);
    conf_report_warning(buf);

    ConfigServerInfo.default_max_clients = limit;
  }
  else
    ConfigServerInfo.default_max_clients = (yyvsp[-1].uint32_number);
}
#line 3476 "conf_parser.c"
    break;

  case 92: /* serverinfo_max_nick_length: MAX_NICK_LENGTH '=' size_number ';'  */
#line 826 "conf_parser.y"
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
#line 3502 "conf_parser.c"
    break;

  case 93: /* serverinfo_motd_file: MOTD_FILE '=' QSTRING ';'  */
#line 849 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    io_free(ConfigServerInfo.motd_file);
    ConfigServerInfo.motd_file = io_strdup(yylval.string);
  }
}
#line 3514 "conf_parser.c"
    break;

  case 94: /* serverinfo_hub: HUB '=' TBOOL ';'  */
#line 858 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    ConfigServerInfo.hub = (yyvsp[-1].boolean);
}
#line 3523 "conf_parser.c"
    break;

  case 102: /* admin_name: NAME '=' QSTRING ';'  */
#line 876 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  io_free(ConfigAdminInfo.name);
  ConfigAdminInfo.name = io_strdup(yylval.string);
}
#line 3535 "conf_parser.c"
    break;

  case 103: /* admin_email: EMAIL '=' QSTRING ';'  */
#line 885 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  io_free(ConfigAdminInfo.email);
  ConfigAdminInfo.email = io_strdup(yylval.string);
}
#line 3547 "conf_parser.c"
    break;

  case 104: /* admin_description: DESCRIPTION '=' QSTRING ';'  */
#line 894 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  io_free(ConfigAdminInfo.description);
  ConfigAdminInfo.description = io_strdup(yylval.string);
}
#line 3559 "conf_parser.c"
    break;

  case 105: /* $@1: %empty  */
#line 907 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    reset_block_state();
}
#line 3568 "conf_parser.c"
    break;

  case 106: /* motd_entry: MOTD $@1 '{' motd_items '}' ';'  */
#line 911 "conf_parser.y"
{
  list_node_t *node;

  if (conf_parser_ctx.pass != 2)
    break;

  if (!block_state.file.buf[0])
    break;

  LIST_FOREACH(node, block_state.mask.list.head)
    motd_add(node->data, block_state.file.buf);
}
#line 3585 "conf_parser.c"
    break;

  case 112: /* motd_mask: MASK '=' QSTRING ';'  */
#line 928 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    list_add(io_strdup(yylval.string), list_make_node(), &block_state.mask.list);
}
#line 3594 "conf_parser.c"
    break;

  case 113: /* motd_file: T_FILE '=' QSTRING ';'  */
#line 934 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.file.buf, yylval.string, sizeof(block_state.file.buf));
}
#line 3603 "conf_parser.c"
    break;

  case 114: /* $@2: %empty  */
#line 944 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    reset_block_state();
}
#line 3612 "conf_parser.c"
    break;

  case 115: /* pseudo_entry: T_PSEUDO $@2 '{' pseudo_items '}' ';'  */
#line 948 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  if (!block_state.command.buf[0] ||
      !block_state.name.buf[0] ||
      !block_state.nick.buf[0] ||
      !block_state.host.buf[0])
    break;

  const command_result_t result =
    pseudo_register(block_state.name.buf, block_state.nick.buf, block_state.host.buf,
                    block_state.prepend.buf, block_state.command.buf);

  char message[IRCD_BUFSIZE];
  switch (result)
  {
    case COMMAND_SUCCESS:
      break;
    case COMMAND_INVALID_NAME:
      snprintf(message, sizeof(message), "Invalid pseudo::command: %s", block_state.command.buf);
      conf_report_error(message);
      break;
    case COMMAND_ALREADY_REGISTERED:
      snprintf(message, sizeof(message), "Pseudo command %s is already registered", block_state.command.buf);
      conf_report_error(message);
      break;
  }
}
#line 3646 "conf_parser.c"
    break;

  case 123: /* pseudo_command: T_COMMAND '=' QSTRING ';'  */
#line 982 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.command.buf, yylval.string, sizeof(block_state.command.buf));
}
#line 3655 "conf_parser.c"
    break;

  case 124: /* pseudo_name: NAME '=' QSTRING ';'  */
#line 988 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.name.buf, yylval.string, sizeof(block_state.name.buf));
}
#line 3664 "conf_parser.c"
    break;

  case 125: /* pseudo_prepend: T_PREPEND '=' QSTRING ';'  */
#line 994 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.prepend.buf, yylval.string, sizeof(block_state.prepend.buf));
}
#line 3673 "conf_parser.c"
    break;

  case 126: /* pseudo_target: T_TARGET '=' QSTRING ';'  */
#line 1000 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    struct nuh_split nuh =
    {
      .nuhmask = yylval.string,
      .nickptr = NULL,
      .userptr = block_state.nick.buf,
      .hostptr = block_state.host.buf,
      .nicksize = 0,
      .usersize = sizeof(block_state.nick.buf),
      .hostsize = sizeof(block_state.host.buf)
    };

    nuh_split(&nuh);
  }
}
#line 3695 "conf_parser.c"
    break;

  case 133: /* logging_use_logging: USE_LOGGING '=' TBOOL ';'  */
#line 1029 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    ConfigLog.use_logging = (yyvsp[-1].boolean);
    log_set_enabled(ConfigLog.use_logging);
  }
}
#line 3707 "conf_parser.c"
    break;

  case 134: /* $@3: %empty  */
#line 1038 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    reset_block_state();
}
#line 3716 "conf_parser.c"
    break;

  case 135: /* logging_file_entry: $@3 T_FILE '{' logging_file_items '}' ';'  */
#line 1042 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  if (block_state.type.value && block_state.file.buf[0])
    log_add(block_state.type.value, false, block_state.size.value,
            block_state.file.buf);
}
#line 3729 "conf_parser.c"
    break;

  case 142: /* logging_file_name: NAME '=' QSTRING ';'  */
#line 1058 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  strlcpy(block_state.file.buf, yylval.string, sizeof(block_state.file.buf));
}
#line 3740 "conf_parser.c"
    break;

  case 143: /* logging_file_size: T_SIZE '=' unsigned_sizespec ';'  */
#line 1066 "conf_parser.y"
{
  block_state.size.value = (yyvsp[-1].unsigned_number);
}
#line 3748 "conf_parser.c"
    break;

  case 144: /* logging_file_size: T_SIZE '=' T_UNLIMITED ';'  */
#line 1069 "conf_parser.y"
{
  block_state.size.value = 0;
}
#line 3756 "conf_parser.c"
    break;

  case 145: /* $@4: %empty  */
#line 1074 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.type.value = 0;
}
#line 3765 "conf_parser.c"
    break;

  case 147: /* logging_file_type_item: USER  */
#line 1080 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.type.value = LOG_TYPE_USER;
}
#line 3774 "conf_parser.c"
    break;

  case 148: /* logging_file_type_item: OPERATOR  */
#line 1084 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.type.value = LOG_TYPE_OPER;
}
#line 3783 "conf_parser.c"
    break;

  case 149: /* logging_file_type_item: XLINE  */
#line 1088 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.type.value = LOG_TYPE_XLINE;
}
#line 3792 "conf_parser.c"
    break;

  case 150: /* logging_file_type_item: RESV  */
#line 1092 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.type.value = LOG_TYPE_RESV;
}
#line 3801 "conf_parser.c"
    break;

  case 151: /* logging_file_type_item: T_DLINE  */
#line 1096 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.type.value = LOG_TYPE_DLINE;
}
#line 3810 "conf_parser.c"
    break;

  case 152: /* logging_file_type_item: KLINE  */
#line 1100 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.type.value = LOG_TYPE_KLINE;
}
#line 3819 "conf_parser.c"
    break;

  case 153: /* logging_file_type_item: KILL  */
#line 1104 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.type.value = LOG_TYPE_KILL;
}
#line 3828 "conf_parser.c"
    break;

  case 154: /* logging_file_type_item: T_DEBUG  */
#line 1108 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.type.value = LOG_TYPE_DEBUG;
}
#line 3837 "conf_parser.c"
    break;

  case 155: /* $@5: %empty  */
#line 1118 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  reset_block_state();
  block_state.flags.value |= OPER_CONF_FLAG_ENCRYPTED_PASSWORD;
}
#line 3849 "conf_parser.c"
    break;

  case 156: /* oper_entry: OPERATOR $@5 '{' oper_items '}' ';'  */
#line 1125 "conf_parser.y"
{
  list_node_t *node;

  if (conf_parser_ctx.pass != 2)
    break;

  if (!block_state.name.buf[0])
    break;

  if (!block_state.rpass.buf[0])
    break;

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

    struct OperItem *const oper = oper_create();
    oper->name = io_strdup(block_state.name.buf);
    oper->user = io_strdup(block_state.user.buf);
    oper->host = io_strdup(block_state.host.buf);

    if (block_state.cert.buf[0])
      oper->tls_cert_fingerprint = io_strdup(block_state.cert.buf);
    if (block_state.rpass.buf[0])
      oper->password = io_strdup(block_state.rpass.buf);
    if (block_state.whois.buf[0])
      oper->whois_text = io_strdup(block_state.whois.buf);
    if (block_state.modes.buf[0])
      oper->modes = io_strdup(block_state.modes.buf);

    oper->flags = block_state.flags.value;
    oper->oper_privs = block_state.port.value;
    address_parse_prefix(oper->host, &oper->addr, &oper->bits);

    oper_assign_class(oper, block_state.klass.buf);
  }
}
#line 3907 "conf_parser.c"
    break;

  case 170: /* oper_name: NAME '=' QSTRING ';'  */
#line 1193 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.name.buf, yylval.string, sizeof(block_state.name.buf));
}
#line 3916 "conf_parser.c"
    break;

  case 171: /* oper_user: USER '=' QSTRING ';'  */
#line 1199 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    list_add(io_strdup(yylval.string), list_make_node(), &block_state.mask.list);
}
#line 3925 "conf_parser.c"
    break;

  case 172: /* oper_password: PASSWORD '=' QSTRING ';'  */
#line 1205 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.rpass.buf, yylval.string, sizeof(block_state.rpass.buf));
}
#line 3934 "conf_parser.c"
    break;

  case 173: /* oper_whois: WHOIS '=' QSTRING ';'  */
#line 1211 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.whois.buf, yylval.string, sizeof(block_state.whois.buf));
}
#line 3943 "conf_parser.c"
    break;

  case 174: /* oper_encrypted: ENCRYPTED '=' TBOOL ';'  */
#line 1217 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  if ((yyvsp[-1].boolean))
    block_state.flags.value |= OPER_CONF_FLAG_ENCRYPTED_PASSWORD;
  else
    block_state.flags.value &= ~OPER_CONF_FLAG_ENCRYPTED_PASSWORD;
}
#line 3957 "conf_parser.c"
    break;

  case 175: /* oper_tls_certificate_fingerprint: TLS_CERTIFICATE_FINGERPRINT '=' QSTRING ';'  */
#line 1228 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.cert.buf, yylval.string, sizeof(block_state.cert.buf));
}
#line 3966 "conf_parser.c"
    break;

  case 176: /* oper_tls_connection_required: TLS_CONNECTION_REQUIRED '=' TBOOL ';'  */
#line 1234 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  if ((yyvsp[-1].boolean))
    block_state.flags.value |= OPER_CONF_FLAG_REQUIRE_TLS;
  else
    block_state.flags.value &= ~OPER_CONF_FLAG_REQUIRE_TLS;
}
#line 3980 "conf_parser.c"
    break;

  case 177: /* oper_class: CLASS '=' QSTRING ';'  */
#line 1245 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.klass.buf, yylval.string, sizeof(block_state.klass.buf));
}
#line 3989 "conf_parser.c"
    break;

  case 178: /* oper_umodes: T_UMODES '=' QSTRING ';'  */
#line 1251 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.modes.buf, yylval.string, sizeof(block_state.modes.buf));
}
#line 3998 "conf_parser.c"
    break;

  case 179: /* $@6: %empty  */
#line 1257 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value = 0;
}
#line 4007 "conf_parser.c"
    break;

  case 183: /* oper_flags_item: KILL ':' REMOTE  */
#line 1264 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_KILL_REMOTE;
}
#line 4016 "conf_parser.c"
    break;

  case 184: /* oper_flags_item: KILL  */
#line 1268 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_KILL;
}
#line 4025 "conf_parser.c"
    break;

  case 185: /* oper_flags_item: CONNECT ':' REMOTE  */
#line 1272 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_CONNECT_REMOTE;
}
#line 4034 "conf_parser.c"
    break;

  case 186: /* oper_flags_item: CONNECT  */
#line 1276 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_CONNECT;
}
#line 4043 "conf_parser.c"
    break;

  case 187: /* oper_flags_item: SQUIT ':' REMOTE  */
#line 1280 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_SQUIT_REMOTE;
}
#line 4052 "conf_parser.c"
    break;

  case 188: /* oper_flags_item: SQUIT  */
#line 1284 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_SQUIT;
}
#line 4061 "conf_parser.c"
    break;

  case 189: /* oper_flags_item: KLINE  */
#line 1288 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_KLINE;
}
#line 4070 "conf_parser.c"
    break;

  case 190: /* oper_flags_item: UNKLINE  */
#line 1292 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_UNKLINE;
}
#line 4079 "conf_parser.c"
    break;

  case 191: /* oper_flags_item: T_DLINE  */
#line 1296 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_DLINE;
}
#line 4088 "conf_parser.c"
    break;

  case 192: /* oper_flags_item: T_UNDLINE  */
#line 1300 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_UNDLINE;
}
#line 4097 "conf_parser.c"
    break;

  case 193: /* oper_flags_item: XLINE  */
#line 1304 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_XLINE;
}
#line 4106 "conf_parser.c"
    break;

  case 194: /* oper_flags_item: T_UNXLINE  */
#line 1308 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_UNXLINE;
}
#line 4115 "conf_parser.c"
    break;

  case 195: /* oper_flags_item: DIE  */
#line 1312 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_DIE;
}
#line 4124 "conf_parser.c"
    break;

  case 196: /* oper_flags_item: T_RESTART  */
#line 1316 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_RESTART;
}
#line 4133 "conf_parser.c"
    break;

  case 197: /* oper_flags_item: REHASH ':' REMOTE  */
#line 1320 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_REHASH_REMOTE;
}
#line 4142 "conf_parser.c"
    break;

  case 198: /* oper_flags_item: REHASH  */
#line 1324 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_REHASH;
}
#line 4151 "conf_parser.c"
    break;

  case 199: /* oper_flags_item: ADMIN  */
#line 1328 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_ADMIN;
}
#line 4160 "conf_parser.c"
    break;

  case 200: /* oper_flags_item: T_GLOBOPS  */
#line 1332 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_GLOBOPS;
}
#line 4169 "conf_parser.c"
    break;

  case 201: /* oper_flags_item: T_LOCOPS  */
#line 1336 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_LOCOPS;
}
#line 4178 "conf_parser.c"
    break;

  case 202: /* oper_flags_item: REMOTEBAN  */
#line 1340 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_REMOTEBAN;
}
#line 4187 "conf_parser.c"
    break;

  case 203: /* oper_flags_item: T_SET  */
#line 1344 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_SET;
}
#line 4196 "conf_parser.c"
    break;

  case 204: /* oper_flags_item: MODULE  */
#line 1348 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_MODULE;
}
#line 4205 "conf_parser.c"
    break;

  case 205: /* oper_flags_item: NICK ':' RESV  */
#line 1352 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_NICK_RESV;
}
#line 4214 "conf_parser.c"
    break;

  case 206: /* oper_flags_item: JOIN ':' RESV  */
#line 1356 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_JOIN_RESV;
}
#line 4223 "conf_parser.c"
    break;

  case 207: /* oper_flags_item: RESV  */
#line 1360 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_RESV;
}
#line 4232 "conf_parser.c"
    break;

  case 208: /* oper_flags_item: T_UNRESV  */
#line 1364 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_UNRESV;
}
#line 4241 "conf_parser.c"
    break;

  case 209: /* oper_flags_item: CLOSE  */
#line 1368 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_CLOSE;
}
#line 4250 "conf_parser.c"
    break;

  case 210: /* oper_flags_item: MESSAGE ':' MASS  */
#line 1372 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_MESSAGE_MASS;
}
#line 4259 "conf_parser.c"
    break;

  case 211: /* oper_flags_item: BYPASS ':' INPUT_FLOOD  */
#line 1376 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_BYPASS_INPUT_FLOOD;
}
#line 4268 "conf_parser.c"
    break;

  case 212: /* $@7: %empty  */
#line 1386 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 1)
    break;

  reset_block_state();

  block_state.ping_freq.value = CLASS_DEFAULT_PING_FREQ;
  block_state.max_sendq.value = CLASS_DEFAULT_MAX_SENDQ;
  block_state.max_recvq.value = CLASS_DEFAULT_MAX_RECVQ;
}
#line 4283 "conf_parser.c"
    break;

  case 213: /* class_entry: CLASS $@7 '{' class_items '}' ';'  */
#line 1396 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 1)
    break;

  if (!block_state.klass.buf[0])
    break;

  struct ClassItem *klass = class_find(block_state.klass.buf, false);
  if (klass == NULL)
    klass = class_create();

  klass->active = true;
  io_free(klass->name);
  klass->name = io_strdup(block_state.klass.buf);
  klass->ping_freq = block_state.ping_freq.value;
  klass->max_perip_local = block_state.max_perip_local.value;
  klass->max_perip_global = block_state.max_perip_global.value;
  klass->max_total = block_state.max_total.value;
  klass->max_sendq = block_state.max_sendq.value;
  klass->max_recvq = block_state.max_recvq.value;
  klass->max_channels = block_state.max_channels.value;

  bool diff = (klass->cidr_bitlen_ipv4 != block_state.cidr_bitlen_ipv4.value ||
               klass->cidr_bitlen_ipv6 != block_state.cidr_bitlen_ipv6.value);
  klass->cidr_bitlen_ipv4 = block_state.cidr_bitlen_ipv4.value;
  klass->cidr_bitlen_ipv6 = block_state.cidr_bitlen_ipv6.value;
  klass->number_per_cidr = block_state.number_per_cidr.value;

  if (diff)
    class_ip_limit_rebuild(klass);
}
#line 4319 "conf_parser.c"
    break;

  case 228: /* class_name: NAME '=' QSTRING ';'  */
#line 1443 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    strlcpy(block_state.klass.buf, yylval.string, sizeof(block_state.klass.buf));
}
#line 4328 "conf_parser.c"
    break;

  case 229: /* class_ping_time: PING_TIME '=' unsigned_timespec ';'  */
#line 1449 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    block_state.ping_freq.value = (yyvsp[-1].unsigned_number);
}
#line 4337 "conf_parser.c"
    break;

  case 230: /* class_number_per_ip_local: NUMBER_PER_IP_LOCAL '=' unsigned_number ';'  */
#line 1455 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    block_state.max_perip_local.value = (yyvsp[-1].unsigned_number);
}
#line 4346 "conf_parser.c"
    break;

  case 231: /* class_number_per_ip_global: NUMBER_PER_IP_GLOBAL '=' unsigned_number ';'  */
#line 1461 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    block_state.max_perip_global.value = (yyvsp[-1].unsigned_number);
}
#line 4355 "conf_parser.c"
    break;

  case 232: /* class_max_channels: MAX_CHANNELS '=' unsigned_number ';'  */
#line 1467 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    block_state.max_channels.value = (yyvsp[-1].unsigned_number);
}
#line 4364 "conf_parser.c"
    break;

  case 233: /* class_max_number: MAX_NUMBER '=' unsigned_number ';'  */
#line 1473 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    block_state.max_total.value = (yyvsp[-1].unsigned_number);
}
#line 4373 "conf_parser.c"
    break;

  case 234: /* class_sendq: SENDQ '=' unsigned_sizespec ';'  */
#line 1479 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    block_state.max_sendq.value = (yyvsp[-1].unsigned_number);
}
#line 4382 "conf_parser.c"
    break;

  case 235: /* class_recvq: T_RECVQ '=' unsigned_sizespec ';'  */
#line 1485 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    if ((yyvsp[-1].unsigned_number) >= CLIENT_FLOOD_MIN)
      block_state.max_recvq.value = (yyvsp[-1].unsigned_number);
}
#line 4392 "conf_parser.c"
    break;

  case 236: /* class_cidr_bitlen_ipv4: CIDR_BITLEN_IPV4 '=' unsigned_number ';'  */
#line 1492 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    block_state.cidr_bitlen_ipv4.value = (yyvsp[-1].unsigned_number) > 32 ? 32 : (yyvsp[-1].unsigned_number);
}
#line 4401 "conf_parser.c"
    break;

  case 237: /* class_cidr_bitlen_ipv6: CIDR_BITLEN_IPV6 '=' unsigned_number ';'  */
#line 1498 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    block_state.cidr_bitlen_ipv6.value = (yyvsp[-1].unsigned_number) > 128 ? 128 : (yyvsp[-1].unsigned_number);
}
#line 4410 "conf_parser.c"
    break;

  case 238: /* class_number_per_cidr: NUMBER_PER_CIDR '=' unsigned_number ';'  */
#line 1504 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    block_state.number_per_cidr.value = (yyvsp[-1].unsigned_number);
}
#line 4419 "conf_parser.c"
    break;

  case 239: /* $@8: %empty  */
#line 1513 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    reset_block_state();
}
#line 4428 "conf_parser.c"
    break;

  case 241: /* $@9: %empty  */
#line 1519 "conf_parser.y"
{
  block_state.flags.value = 0;
}
#line 4436 "conf_parser.c"
    break;

  case 245: /* listen_flags_item: T_TLS  */
#line 1525 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= LISTENER_TLS;
}
#line 4445 "conf_parser.c"
    break;

  case 246: /* listen_flags_item: T_SERVER  */
#line 1529 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
   block_state.flags.value |= LISTENER_SERVER;
}
#line 4454 "conf_parser.c"
    break;

  case 247: /* listen_flags_item: CLIENT  */
#line 1533 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
   block_state.flags.value |= LISTENER_CLIENT;
}
#line 4463 "conf_parser.c"
    break;

  case 248: /* listen_flags_item: DEFER  */
#line 1537 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
   block_state.flags.value |= LISTENER_DEFER;
}
#line 4472 "conf_parser.c"
    break;

  case 256: /* $@10: %empty  */
#line 1545 "conf_parser.y"
                                 { reset_block_state(); }
#line 4478 "conf_parser.c"
    break;

  case 260: /* port_item: port_number  */
#line 1550 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    _conf_parser_add_listeners((uint16_t)(yyvsp[0].unsigned_number), (uint16_t)(yyvsp[0].unsigned_number), block_state.addr.buf, block_state.flags.value);
}
#line 4487 "conf_parser.c"
    break;

  case 261: /* port_item: port_number TWODOTS port_number  */
#line 1554 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    _conf_parser_add_listeners((uint16_t)(yyvsp[-2].unsigned_number), (uint16_t)(yyvsp[0].unsigned_number), block_state.addr.buf, block_state.flags.value);
}
#line 4496 "conf_parser.c"
    break;

  case 262: /* listen_address: IP '=' QSTRING ';'  */
#line 1560 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.addr.buf, yylval.string, sizeof(block_state.addr.buf));
}
#line 4505 "conf_parser.c"
    break;

  case 263: /* listen_host: HOST '=' QSTRING ';'  */
#line 1566 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.addr.buf, yylval.string, sizeof(block_state.addr.buf));
}
#line 4514 "conf_parser.c"
    break;

  case 264: /* $@11: %empty  */
#line 1576 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    reset_block_state();
}
#line 4523 "conf_parser.c"
    break;

  case 265: /* auth_entry: IRCD_AUTH $@11 '{' auth_items '}' ';'  */
#line 1580 "conf_parser.y"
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
#line 4578 "conf_parser.c"
    break;

  case 275: /* auth_user: USER '=' QSTRING ';'  */
#line 1641 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    list_add(io_strdup(yylval.string), list_make_node(), &block_state.mask.list);
}
#line 4587 "conf_parser.c"
    break;

  case 276: /* auth_passwd: PASSWORD '=' QSTRING ';'  */
#line 1647 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.rpass.buf, yylval.string, sizeof(block_state.rpass.buf));
}
#line 4596 "conf_parser.c"
    break;

  case 277: /* auth_class: CLASS '=' QSTRING ';'  */
#line 1653 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.klass.buf, yylval.string, sizeof(block_state.klass.buf));
}
#line 4605 "conf_parser.c"
    break;

  case 278: /* auth_encrypted: ENCRYPTED '=' TBOOL ';'  */
#line 1659 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    if ((yyvsp[-1].boolean))
      block_state.flags.value |= CONF_AUTH_FLAG_ENCRYPTED_PASSWORD;
    else
      block_state.flags.value &= ~CONF_AUTH_FLAG_ENCRYPTED_PASSWORD;
  }
}
#line 4619 "conf_parser.c"
    break;

  case 279: /* $@12: %empty  */
#line 1670 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value &= CONF_AUTH_FLAG_ENCRYPTED_PASSWORD;
}
#line 4628 "conf_parser.c"
    break;

  case 283: /* auth_flags_item: EXCEED_LIMIT  */
#line 1678 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CONF_AUTH_FLAG_EXEMPT_LIMITS;
}
#line 4637 "conf_parser.c"
    break;

  case 284: /* auth_flags_item: KLINE_EXEMPT  */
#line 1682 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CONF_AUTH_FLAG_EXEMPT_KLINE;
}
#line 4646 "conf_parser.c"
    break;

  case 285: /* auth_flags_item: XLINE_EXEMPT  */
#line 1686 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CONF_AUTH_FLAG_EXEMPT_XLINE;
}
#line 4655 "conf_parser.c"
    break;

  case 286: /* auth_flags_item: NEED_IDENT  */
#line 1690 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CONF_AUTH_FLAG_REQUIRE_IDENT;
}
#line 4664 "conf_parser.c"
    break;

  case 287: /* auth_flags_item: CAN_FLOOD  */
#line 1694 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CONF_AUTH_FLAG_CAN_FLOOD;
}
#line 4673 "conf_parser.c"
    break;

  case 288: /* auth_flags_item: NO_TILDE  */
#line 1698 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CONF_AUTH_FLAG_NO_TILDE;
}
#line 4682 "conf_parser.c"
    break;

  case 289: /* auth_flags_item: RESV_EXEMPT  */
#line 1702 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CONF_AUTH_FLAG_EXEMPT_RESV;
}
#line 4691 "conf_parser.c"
    break;

  case 290: /* auth_flags_item: T_WEBIRC  */
#line 1706 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CONF_AUTH_FLAG_WEBIRC;
}
#line 4700 "conf_parser.c"
    break;

  case 291: /* auth_flags_item: NEED_PASSWORD  */
#line 1710 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CONF_AUTH_FLAG_REJECT_PASSWORD_MISMATCH;
}
#line 4709 "conf_parser.c"
    break;

  case 292: /* auth_spoof: SPOOF '=' QSTRING ';'  */
#line 1716 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  if (hostname_is_valid(yylval.string))
    strlcpy(block_state.name.buf, yylval.string, sizeof(block_state.name.buf));
  else
    conf_report_warning("Invalid auth::spoof; ignoring value");
}
#line 4723 "conf_parser.c"
    break;

  case 293: /* $@13: %empty  */
#line 1730 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  reset_block_state();
  strlcpy(block_state.rpass.buf, IRCD_DEFAULT_REASON, sizeof(block_state.rpass.buf));
}
#line 4735 "conf_parser.c"
    break;

  case 294: /* resv_entry: RESV $@13 '{' resv_items '}' ';'  */
#line 1737 "conf_parser.y"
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
#line 4754 "conf_parser.c"
    break;

  case 301: /* resv_mask: MASK '=' QSTRING ';'  */
#line 1756 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.name.buf, yylval.string, sizeof(block_state.name.buf));
}
#line 4763 "conf_parser.c"
    break;

  case 302: /* resv_reason: REASON '=' QSTRING ';'  */
#line 1762 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.rpass.buf, yylval.string, sizeof(block_state.rpass.buf));
}
#line 4772 "conf_parser.c"
    break;

  case 303: /* resv_exempt: EXEMPT '=' QSTRING ';'  */
#line 1768 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    list_add(io_strdup(yylval.string), list_make_node(), &block_state.mask.list);
}
#line 4781 "conf_parser.c"
    break;

  case 309: /* service_name: NAME '=' QSTRING ';'  */
#line 1783 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  if (server_is_valid_name(yylval.string))
  {
    struct ServiceItem *service = service_make();
    service->name = io_strdup(yylval.string);
  }
}
#line 4796 "conf_parser.c"
    break;

  case 310: /* $@14: %empty  */
#line 1799 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  reset_block_state();

  strlcpy(block_state.name.buf, "*", sizeof(block_state.name.buf));
  strlcpy(block_state.user.buf, "*", sizeof(block_state.user.buf));
  strlcpy(block_state.host.buf, "*", sizeof(block_state.host.buf));
  block_state.flags.value = SHARED_ALL;
}
#line 4812 "conf_parser.c"
    break;

  case 311: /* shared_entry: T_SHARED $@14 '{' shared_items '}' ';'  */
#line 1810 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  struct SharedItem *shared = shared_make();
  shared->type = block_state.flags.value;
  shared->server = io_strdup(block_state.name.buf);
  shared->user = io_strdup(block_state.user.buf);
  shared->host = io_strdup(block_state.host.buf);
}
#line 4827 "conf_parser.c"
    break;

  case 318: /* shared_name: NAME '=' QSTRING ';'  */
#line 1825 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.name.buf, yylval.string, sizeof(block_state.name.buf));
}
#line 4836 "conf_parser.c"
    break;

  case 319: /* shared_user: USER '=' QSTRING ';'  */
#line 1831 "conf_parser.y"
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
#line 4858 "conf_parser.c"
    break;

  case 320: /* $@15: %empty  */
#line 1850 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value = 0;
}
#line 4867 "conf_parser.c"
    break;

  case 324: /* shared_type_item: KLINE  */
#line 1857 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= SHARED_KLINE;
}
#line 4876 "conf_parser.c"
    break;

  case 325: /* shared_type_item: UNKLINE  */
#line 1861 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= SHARED_UNKLINE;
}
#line 4885 "conf_parser.c"
    break;

  case 326: /* shared_type_item: T_DLINE  */
#line 1865 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= SHARED_DLINE;
}
#line 4894 "conf_parser.c"
    break;

  case 327: /* shared_type_item: T_UNDLINE  */
#line 1869 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= SHARED_UNDLINE;
}
#line 4903 "conf_parser.c"
    break;

  case 328: /* shared_type_item: XLINE  */
#line 1873 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= SHARED_XLINE;
}
#line 4912 "conf_parser.c"
    break;

  case 329: /* shared_type_item: T_UNXLINE  */
#line 1877 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= SHARED_UNXLINE;
}
#line 4921 "conf_parser.c"
    break;

  case 330: /* shared_type_item: REHASH  */
#line 1881 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= SHARED_REHASH;
}
#line 4930 "conf_parser.c"
    break;

  case 331: /* shared_type_item: RESV  */
#line 1885 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= SHARED_RESV;
}
#line 4939 "conf_parser.c"
    break;

  case 332: /* shared_type_item: T_UNRESV  */
#line 1889 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= SHARED_UNRESV;
}
#line 4948 "conf_parser.c"
    break;

  case 333: /* shared_type_item: T_LOCOPS  */
#line 1893 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= SHARED_LOCOPS;
}
#line 4957 "conf_parser.c"
    break;

  case 334: /* shared_type_item: T_ALL  */
#line 1897 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value = SHARED_ALL;
}
#line 4966 "conf_parser.c"
    break;

  case 335: /* $@16: %empty  */
#line 1907 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  reset_block_state();

  strlcpy(block_state.name.buf, "*", sizeof(block_state.name.buf));
  block_state.flags.value = CLUSTER_ALL;
}
#line 4980 "conf_parser.c"
    break;

  case 336: /* cluster_entry: T_CLUSTER $@16 '{' cluster_items '}' ';'  */
#line 1916 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  struct ClusterItem *cluster = cluster_make();
  cluster->type = block_state.flags.value;
  cluster->server = io_strdup(block_state.name.buf);
}
#line 4993 "conf_parser.c"
    break;

  case 342: /* cluster_name: NAME '=' QSTRING ';'  */
#line 1929 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.name.buf, yylval.string, sizeof(block_state.name.buf));
}
#line 5002 "conf_parser.c"
    break;

  case 343: /* $@17: %empty  */
#line 1935 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value = 0;
}
#line 5011 "conf_parser.c"
    break;

  case 347: /* cluster_type_item: KLINE  */
#line 1942 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CLUSTER_KLINE;
}
#line 5020 "conf_parser.c"
    break;

  case 348: /* cluster_type_item: UNKLINE  */
#line 1946 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CLUSTER_UNKLINE;
}
#line 5029 "conf_parser.c"
    break;

  case 349: /* cluster_type_item: T_DLINE  */
#line 1950 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CLUSTER_DLINE;
}
#line 5038 "conf_parser.c"
    break;

  case 350: /* cluster_type_item: T_UNDLINE  */
#line 1954 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CLUSTER_UNDLINE;
}
#line 5047 "conf_parser.c"
    break;

  case 351: /* cluster_type_item: XLINE  */
#line 1958 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CLUSTER_XLINE;
}
#line 5056 "conf_parser.c"
    break;

  case 352: /* cluster_type_item: T_UNXLINE  */
#line 1962 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CLUSTER_UNXLINE;
}
#line 5065 "conf_parser.c"
    break;

  case 353: /* cluster_type_item: RESV  */
#line 1966 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CLUSTER_RESV;
}
#line 5074 "conf_parser.c"
    break;

  case 354: /* cluster_type_item: T_UNRESV  */
#line 1970 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CLUSTER_UNRESV;
}
#line 5083 "conf_parser.c"
    break;

  case 355: /* cluster_type_item: T_LOCOPS  */
#line 1974 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CLUSTER_LOCOPS;
}
#line 5092 "conf_parser.c"
    break;

  case 356: /* cluster_type_item: T_ALL  */
#line 1978 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value = CLUSTER_ALL;
}
#line 5101 "conf_parser.c"
    break;

  case 357: /* $@18: %empty  */
#line 1988 "conf_parser.y"
{

  if (conf_parser_ctx.pass != 2)
    break;

  reset_block_state();
  block_state.aftype.value = AF_INET;
  block_state.timeout.value = CONNECT_DEFAULT_TIMEOUT_SEC;
  block_state.retry_delay_sec.value = CONNECT_DEFAULT_RETRY_DELAY_SEC;
}
#line 5116 "conf_parser.c"
    break;

  case 358: /* connect_entry: CONNECT $@18 '{' connect_items '}' ';'  */
#line 1998 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  if (!block_state.name.buf[0] ||
      !block_state.host.buf[0])
    break;

  if (!block_state.rpass.buf[0] ||
      !block_state.spass.buf[0])
    break;

  if (!server_is_valid_name(block_state.name.buf))
    break;

  if (has_wildcards(block_state.name.buf) ||
      has_wildcards(block_state.host.buf))
    break;

  struct ConnectItem *connect = connect_create();
  connect->name = io_strdup(block_state.name.buf);
  connect->host = io_strdup(block_state.host.buf);
  connect->accept_password = io_strdup(block_state.rpass.buf);
  connect->send_password = io_strdup(block_state.spass.buf);

  connect->port = (uint16_t)block_state.port.value;
  connect->timeout = block_state.timeout.value;
  connect->retry_delay_sec = block_state.retry_delay_sec.value;
  connect->address_family = block_state.aftype.value;
  connect->flags = block_state.flags.value;

  if (block_state.cert.buf[0])
    connect->tls_cert_fingerprint = io_strdup(block_state.cert.buf);

  list_concat(&connect->hub_masks, &block_state.hub.list);
  list_concat(&connect->leaf_masks, &block_state.leaf.list);

  if (block_state.bind.buf[0])
    if (!address_from_string(block_state.bind.buf, &connect->bind_addr))
      conf_report_error("Invalid IP address for bind address");

  connect_assign_class(connect, block_state.klass.buf);
  connect_dns_lookup(connect);
}
#line 5165 "conf_parser.c"
    break;

  case 377: /* connect_name: NAME '=' QSTRING ';'  */
#line 2062 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.name.buf, yylval.string, sizeof(block_state.name.buf));
}
#line 5174 "conf_parser.c"
    break;

  case 378: /* connect_host: HOST '=' QSTRING ';'  */
#line 2068 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.host.buf, yylval.string, sizeof(block_state.host.buf));
}
#line 5183 "conf_parser.c"
    break;

  case 379: /* connect_timeout: TIMEOUT '=' unsigned_timespec ';'  */
#line 2074 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.timeout.value = (yyvsp[-1].unsigned_number);
}
#line 5192 "conf_parser.c"
    break;

  case 380: /* connect_retry_delay: RETRY_DELAY '=' unsigned_timespec ';'  */
#line 2080 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.retry_delay_sec.value = (yyvsp[-1].unsigned_number);
}
#line 5201 "conf_parser.c"
    break;

  case 381: /* connect_bind: T_BIND '=' QSTRING ';'  */
#line 2086 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.bind.buf, yylval.string, sizeof(block_state.bind.buf));
}
#line 5210 "conf_parser.c"
    break;

  case 382: /* connect_send_password: SEND_PASSWORD '=' QSTRING ';'  */
#line 2092 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  if (*yylval.string == ':')
    conf_report_error("Server passwords cannot begin with a colon");
  else if (strchr(yylval.string, ' '))
    conf_report_error("Server passwords cannot contain spaces");
  else
    strlcpy(block_state.spass.buf, yylval.string, sizeof(block_state.spass.buf));
}
#line 5226 "conf_parser.c"
    break;

  case 383: /* connect_accept_password: ACCEPT_PASSWORD '=' QSTRING ';'  */
#line 2105 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  if (*yylval.string == ':')
    conf_report_error("Server passwords cannot begin with a colon");
  else if (strchr(yylval.string, ' '))
    conf_report_error("Server passwords cannot contain spaces");
  else
    strlcpy(block_state.rpass.buf, yylval.string, sizeof(block_state.rpass.buf));
}
#line 5242 "conf_parser.c"
    break;

  case 384: /* connect_tls_certificate_fingerprint: TLS_CERTIFICATE_FINGERPRINT '=' QSTRING ';'  */
#line 2118 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.cert.buf, yylval.string, sizeof(block_state.cert.buf));
}
#line 5251 "conf_parser.c"
    break;

  case 385: /* connect_port: PORT '=' port_number ';'  */
#line 2124 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value = (yyvsp[-1].unsigned_number);
}
#line 5260 "conf_parser.c"
    break;

  case 386: /* connect_aftype: AFTYPE '=' T_IPV4 ';'  */
#line 2130 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.aftype.value = AF_INET;
}
#line 5269 "conf_parser.c"
    break;

  case 387: /* connect_aftype: AFTYPE '=' T_IPV6 ';'  */
#line 2134 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.aftype.value = AF_INET6;
}
#line 5278 "conf_parser.c"
    break;

  case 388: /* $@19: %empty  */
#line 2140 "conf_parser.y"
{
  block_state.flags.value &= CONNECT_FLAG_ENCRYPTED_PASSWORD;
}
#line 5286 "conf_parser.c"
    break;

  case 392: /* connect_flags_item: AUTOCONN  */
#line 2146 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CONNECT_FLAG_ALLOW_AUTO_CONN;
}
#line 5295 "conf_parser.c"
    break;

  case 393: /* connect_flags_item: T_TLS  */
#line 2150 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CONNECT_FLAG_USE_TLS;
}
#line 5304 "conf_parser.c"
    break;

  case 394: /* connect_encrypted: ENCRYPTED '=' TBOOL ';'  */
#line 2156 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    if ((yyvsp[-1].boolean))
      block_state.flags.value |= CONNECT_FLAG_ENCRYPTED_PASSWORD;
    else
      block_state.flags.value &= ~CONNECT_FLAG_ENCRYPTED_PASSWORD;
  }
}
#line 5318 "conf_parser.c"
    break;

  case 395: /* connect_hub_mask: HUB_MASK '=' QSTRING ';'  */
#line 2167 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    list_add(io_strdup(yylval.string), list_make_node(), &block_state.hub.list);
}
#line 5327 "conf_parser.c"
    break;

  case 396: /* connect_leaf_mask: LEAF_MASK '=' QSTRING ';'  */
#line 2173 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    list_add(io_strdup(yylval.string), list_make_node(), &block_state.leaf.list);
}
#line 5336 "conf_parser.c"
    break;

  case 397: /* connect_class: CLASS '=' QSTRING ';'  */
#line 2179 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.klass.buf, yylval.string, sizeof(block_state.klass.buf));
}
#line 5345 "conf_parser.c"
    break;

  case 398: /* $@20: %empty  */
#line 2189 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    reset_block_state();
}
#line 5354 "conf_parser.c"
    break;

  case 399: /* kill_entry: KILL $@20 '{' kill_items '}' ';'  */
#line 2193 "conf_parser.y"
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
#line 5378 "conf_parser.c"
    break;

  case 405: /* kill_user: USER '=' QSTRING ';'  */
#line 2217 "conf_parser.y"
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
#line 5401 "conf_parser.c"
    break;

  case 406: /* kill_reason: REASON '=' QSTRING ';'  */
#line 2237 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.rpass.buf, yylval.string, sizeof(block_state.rpass.buf));
}
#line 5410 "conf_parser.c"
    break;

  case 407: /* $@21: %empty  */
#line 2247 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    reset_block_state();
}
#line 5419 "conf_parser.c"
    break;

  case 408: /* deny_entry: DENY $@21 '{' deny_items '}' ';'  */
#line 2251 "conf_parser.y"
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
#line 5441 "conf_parser.c"
    break;

  case 414: /* deny_ip: IP '=' QSTRING ';'  */
#line 2273 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.addr.buf, yylval.string, sizeof(block_state.addr.buf));
}
#line 5450 "conf_parser.c"
    break;

  case 415: /* deny_reason: REASON '=' QSTRING ';'  */
#line 2279 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.rpass.buf, yylval.string, sizeof(block_state.rpass.buf));
}
#line 5459 "conf_parser.c"
    break;

  case 421: /* exempt_ip: IP '=' QSTRING ';'  */
#line 2294 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  if (conf_exempt_add(yylval.string) == NULL)
    conf_report_error("Unable to add D-line exemption");
}
#line 5471 "conf_parser.c"
    break;

  case 422: /* $@22: %empty  */
#line 2307 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    reset_block_state();
}
#line 5480 "conf_parser.c"
    break;

  case 423: /* gecos_entry: GECOS $@22 '{' gecos_items '}' ';'  */
#line 2311 "conf_parser.y"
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
#line 5498 "conf_parser.c"
    break;

  case 429: /* gecos_name: NAME '=' QSTRING ';'  */
#line 2329 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.name.buf, yylval.string, sizeof(block_state.name.buf));
}
#line 5507 "conf_parser.c"
    break;

  case 430: /* gecos_reason: REASON '=' QSTRING ';'  */
#line 2335 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.rpass.buf, yylval.string, sizeof(block_state.rpass.buf));
}
#line 5516 "conf_parser.c"
    break;

  case 474: /* general_away_count: AWAY_COUNT '=' unsigned_number ';'  */
#line 2390 "conf_parser.y"
{
  ConfigGeneral.away_count = (yyvsp[-1].unsigned_number);
}
#line 5524 "conf_parser.c"
    break;

  case 475: /* general_away_time: AWAY_TIME '=' uintmax_timespec ';'  */
#line 2395 "conf_parser.y"
{
  ConfigGeneral.away_time = (yyvsp[-1].uintmax_number);
}
#line 5532 "conf_parser.c"
    break;

  case 476: /* general_max_monitor: MAX_MONITOR '=' unsigned_number ';'  */
#line 2400 "conf_parser.y"
{
  ConfigGeneral.max_monitor = (yyvsp[-1].unsigned_number);
}
#line 5540 "conf_parser.c"
    break;

  case 477: /* general_whowas_history_length: WHOWAS_HISTORY_LENGTH '=' unsigned_number ';'  */
#line 2405 "conf_parser.y"
{
  ConfigGeneral.whowas_history_length = (yyvsp[-1].unsigned_number);
}
#line 5548 "conf_parser.c"
    break;

  case 478: /* general_dline_min_cidr: DLINE_MIN_CIDR '=' unsigned_number ';'  */
#line 2410 "conf_parser.y"
{
  ConfigGeneral.dline_min_cidr = (yyvsp[-1].unsigned_number);
}
#line 5556 "conf_parser.c"
    break;

  case 479: /* general_dline_min_cidr6: DLINE_MIN_CIDR6 '=' unsigned_number ';'  */
#line 2415 "conf_parser.y"
{
  ConfigGeneral.dline_min_cidr6 = (yyvsp[-1].unsigned_number);
}
#line 5564 "conf_parser.c"
    break;

  case 480: /* general_kline_min_cidr: KLINE_MIN_CIDR '=' unsigned_number ';'  */
#line 2420 "conf_parser.y"
{
  ConfigGeneral.kline_min_cidr = (yyvsp[-1].unsigned_number);
}
#line 5572 "conf_parser.c"
    break;

  case 481: /* general_kline_min_cidr6: KLINE_MIN_CIDR6 '=' unsigned_number ';'  */
#line 2425 "conf_parser.y"
{
  ConfigGeneral.kline_min_cidr6 = (yyvsp[-1].unsigned_number);
}
#line 5580 "conf_parser.c"
    break;

  case 482: /* general_kill_chase_time_limit: KILL_CHASE_TIME_LIMIT '=' uintmax_timespec ';'  */
#line 2430 "conf_parser.y"
{
  ConfigGeneral.kill_chase_time_limit = (yyvsp[-1].uintmax_number);
}
#line 5588 "conf_parser.c"
    break;

  case 483: /* general_max_nick_time: MAX_NICK_TIME '=' uintmax_timespec ';'  */
#line 2435 "conf_parser.y"
{
  ConfigGeneral.max_nick_time = (yyvsp[-1].uintmax_number);
}
#line 5596 "conf_parser.c"
    break;

  case 484: /* general_max_nick_changes: MAX_NICK_CHANGES '=' unsigned_number ';'  */
#line 2440 "conf_parser.y"
{
  ConfigGeneral.max_nick_changes = (yyvsp[-1].unsigned_number);
}
#line 5604 "conf_parser.c"
    break;

  case 485: /* general_max_accept: MAX_ACCEPT '=' unsigned_number ';'  */
#line 2445 "conf_parser.y"
{
  ConfigGeneral.max_accept = (yyvsp[-1].unsigned_number);
}
#line 5612 "conf_parser.c"
    break;

  case 486: /* general_max_away_length: MAX_AWAY_LENGTH '=' size_number ';'  */
#line 2450 "conf_parser.y"
{
  if ((yyvsp[-1].size_number) < 1 || (yyvsp[-1].size_number) > AWAYLEN)
    ConfigGeneral.max_away_length = AWAYLEN;
  else
    ConfigGeneral.max_away_length = (yyvsp[-1].size_number);
}
#line 5623 "conf_parser.c"
    break;

  case 487: /* general_anti_spam_exit_message_time: ANTI_SPAM_EXIT_MESSAGE_TIME '=' uintmax_timespec ';'  */
#line 2458 "conf_parser.y"
{
  ConfigGeneral.anti_spam_exit_message_time = (yyvsp[-1].uintmax_number);
}
#line 5631 "conf_parser.c"
    break;

  case 488: /* general_ts_warn_delta: TS_WARN_DELTA '=' uintmax_timespec ';'  */
#line 2463 "conf_parser.y"
{
  ConfigGeneral.ts_warn_delta = (yyvsp[-1].uintmax_number);
}
#line 5639 "conf_parser.c"
    break;

  case 489: /* general_ts_max_delta: TS_MAX_DELTA '=' uintmax_timespec ';'  */
#line 2468 "conf_parser.y"
{
  ConfigGeneral.ts_max_delta = (yyvsp[-1].uintmax_number);
}
#line 5647 "conf_parser.c"
    break;

  case 490: /* general_invisible_on_connect: INVISIBLE_ON_CONNECT '=' TBOOL ';'  */
#line 2473 "conf_parser.y"
{
  ConfigGeneral.invisible_on_connect = (yyvsp[-1].boolean);
}
#line 5655 "conf_parser.c"
    break;

  case 491: /* general_warn_no_connect_block: WARN_NO_CONNECT_BLOCK '=' TBOOL ';'  */
#line 2478 "conf_parser.y"
{
  ConfigGeneral.warn_no_connect_block = (yyvsp[-1].boolean);
}
#line 5663 "conf_parser.c"
    break;

  case 492: /* general_stats_e_disabled: STATS_E_DISABLED '=' TBOOL ';'  */
#line 2483 "conf_parser.y"
{
  ConfigGeneral.stats_e_disabled = (yyvsp[-1].boolean);
}
#line 5671 "conf_parser.c"
    break;

  case 493: /* general_stats_u_oper_only: STATS_U_OPER_ONLY '=' TBOOL ';'  */
#line 2488 "conf_parser.y"
{
  ConfigGeneral.stats_u_oper_only = (yyvsp[-1].boolean);
}
#line 5679 "conf_parser.c"
    break;

  case 494: /* general_pace_wait: PACE_WAIT '=' uintmax_timespec ';'  */
#line 2493 "conf_parser.y"
{
  ConfigGeneral.pace_wait = (yyvsp[-1].uintmax_number);
}
#line 5687 "conf_parser.c"
    break;

  case 495: /* general_caller_id_wait: CALLER_ID_WAIT '=' uintmax_timespec ';'  */
#line 2498 "conf_parser.y"
{
  ConfigGeneral.caller_id_wait = (yyvsp[-1].uintmax_number);
}
#line 5695 "conf_parser.c"
    break;

  case 496: /* general_opers_bypass_callerid: OPERS_BYPASS_CALLERID '=' TBOOL ';'  */
#line 2503 "conf_parser.y"
{
  ConfigGeneral.opers_bypass_callerid = (yyvsp[-1].boolean);
}
#line 5703 "conf_parser.c"
    break;

  case 497: /* general_pace_wait_simple: PACE_WAIT_SIMPLE '=' uintmax_timespec ';'  */
#line 2508 "conf_parser.y"
{
  ConfigGeneral.pace_wait_simple = (yyvsp[-1].uintmax_number);
}
#line 5711 "conf_parser.c"
    break;

  case 498: /* general_short_motd: SHORT_MOTD '=' TBOOL ';'  */
#line 2513 "conf_parser.y"
{
  ConfigGeneral.short_motd = (yyvsp[-1].boolean);
}
#line 5719 "conf_parser.c"
    break;

  case 499: /* general_specials_in_ident: SPECIALS_IN_IDENT '=' unsigned_number ';'  */
#line 2518 "conf_parser.y"
{
  ConfigGeneral.specials_in_ident = (yyvsp[-1].unsigned_number);
}
#line 5727 "conf_parser.c"
    break;

  case 500: /* general_max_targets: MAX_TARGETS '=' size_number ';'  */
#line 2523 "conf_parser.y"
{
  ConfigGeneral.max_targets = (yyvsp[-1].size_number);
}
#line 5735 "conf_parser.c"
    break;

  case 501: /* general_ping_cookie: PING_COOKIE '=' TBOOL ';'  */
#line 2528 "conf_parser.y"
{
  ConfigGeneral.ping_cookie = (yyvsp[-1].boolean);
}
#line 5743 "conf_parser.c"
    break;

  case 502: /* general_disable_ident: DISABLE_IDENT '=' TBOOL ';'  */
#line 2533 "conf_parser.y"
{
  ConfigGeneral.disable_ident = (yyvsp[-1].boolean);
}
#line 5751 "conf_parser.c"
    break;

  case 503: /* general_disable_dns: DISABLE_DNS '=' TBOOL ';'  */
#line 2538 "conf_parser.y"
{
  ConfigGeneral.disable_dns = (yyvsp[-1].boolean);
}
#line 5759 "conf_parser.c"
    break;

  case 504: /* general_throttle_count: THROTTLE_COUNT '=' unsigned_number ';'  */
#line 2543 "conf_parser.y"
{
  ConfigGeneral.throttle_count = (yyvsp[-1].unsigned_number);
}
#line 5767 "conf_parser.c"
    break;

  case 505: /* general_throttle_time: THROTTLE_TIME '=' uintmax_timespec ';'  */
#line 2548 "conf_parser.y"
{
  ConfigGeneral.throttle_time = (yyvsp[-1].uintmax_number);
}
#line 5775 "conf_parser.c"
    break;

  case 506: /* general_oper_umodes: OPER_UMODES '=' QSTRING ';'  */
#line 2553 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  io_free(ConfigGeneral.oper_umodes);
  ConfigGeneral.oper_umodes = io_strdup(yylval.string);
}
#line 5787 "conf_parser.c"
    break;

  case 507: /* general_min_nonwildcard: MIN_NONWILDCARD '=' unsigned_number ';'  */
#line 2562 "conf_parser.y"
{
  ConfigGeneral.min_nonwildcard = (yyvsp[-1].unsigned_number);
}
#line 5795 "conf_parser.c"
    break;

  case 508: /* general_min_nonwildcard_simple: MIN_NONWILDCARD_SIMPLE '=' unsigned_number ';'  */
#line 2567 "conf_parser.y"
{
  ConfigGeneral.min_nonwildcard_simple = (yyvsp[-1].unsigned_number);
}
#line 5803 "conf_parser.c"
    break;

  case 509: /* general_default_floodcount: DEFAULT_FLOODCOUNT '=' uint32_number ';'  */
#line 2572 "conf_parser.y"
{
  ConfigGeneral.default_floodcount = (yyvsp[-1].uint32_number);
}
#line 5811 "conf_parser.c"
    break;

  case 510: /* general_default_floodtime: DEFAULT_FLOODTIME '=' uint32_timespec ';'  */
#line 2577 "conf_parser.y"
{
  ConfigGeneral.default_floodtime = (yyvsp[-1].uint32_number);
}
#line 5819 "conf_parser.c"
    break;

  case 511: /* general_registration_timeout: REGISTRATION_TIMEOUT '=' uint32_timespec ';'  */
#line 2582 "conf_parser.y"
{
  ConfigGeneral.registration_timeout = (yyvsp[-1].uint32_number);
}
#line 5827 "conf_parser.c"
    break;

  case 512: /* general_sasl_service: SASL_SERVICE '=' QSTRING ';'  */
#line 2587 "conf_parser.y"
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
#line 5850 "conf_parser.c"
    break;

  case 523: /* cloak_enabled: ENABLED '=' TBOOL ';'  */
#line 2622 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  ConfigCloak.enabled = (yyvsp[-1].boolean);
  if (ConfigCloak.enabled)
    cloak_set_enabled();
  else
    cloak_set_disabled();
}
#line 5865 "conf_parser.c"
    break;

  case 524: /* cloak_cidr_len_ipv4: CIDR_LEN_IPV4 '=' unsigned_number ';'  */
#line 2634 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  ConfigCloak.cidr_len_ipv4 = cloak_set_cidr_len_ipv4((yyvsp[-1].unsigned_number));
}
#line 5876 "conf_parser.c"
    break;

  case 525: /* cloak_cidr_len_ipv6: CIDR_LEN_IPV6 '=' unsigned_number ';'  */
#line 2642 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  ConfigCloak.cidr_len_ipv6 = cloak_set_cidr_len_ipv6((yyvsp[-1].unsigned_number));
}
#line 5887 "conf_parser.c"
    break;

  case 526: /* cloak_num_bits: NUM_BITS '=' size_number ';'  */
#line 2650 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  ConfigCloak.num_bits = cloak_set_num_bits((yyvsp[-1].size_number));
}
#line 5898 "conf_parser.c"
    break;

  case 527: /* cloak_secret: SECRET '=' QSTRING ';'  */
#line 2658 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  io_free(ConfigCloak.secret);
  ConfigCloak.secret = io_strdup((yyvsp[-1].string));
  cloak_set_secret((yyvsp[-1].string));
}
#line 5911 "conf_parser.c"
    break;

  case 528: /* cloak_suffix: SUFFIX '=' QSTRING ';'  */
#line 2668 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  io_free(ConfigCloak.suffix);
  ConfigCloak.suffix = io_strdup((yyvsp[-1].string));
  cloak_set_suffix((yyvsp[-1].string));
}
#line 5924 "conf_parser.c"
    break;

  case 549: /* channel_disable_fake_channels: DISABLE_FAKE_CHANNELS '=' TBOOL ';'  */
#line 2703 "conf_parser.y"
{
  ConfigChannel.disable_fake_channels = (yyvsp[-1].boolean);
}
#line 5932 "conf_parser.c"
    break;

  case 550: /* channel_invite_client_count: INVITE_CLIENT_COUNT '=' unsigned_number ';'  */
#line 2708 "conf_parser.y"
{
  ConfigChannel.invite_client_count = (yyvsp[-1].unsigned_number);
}
#line 5940 "conf_parser.c"
    break;

  case 551: /* channel_invite_client_time: INVITE_CLIENT_TIME '=' unsigned_timespec ';'  */
#line 2713 "conf_parser.y"
{
  ConfigChannel.invite_client_time = (yyvsp[-1].unsigned_number);
}
#line 5948 "conf_parser.c"
    break;

  case 552: /* channel_invite_delay_channel: INVITE_DELAY_CHANNEL '=' unsigned_timespec ';'  */
#line 2718 "conf_parser.y"
{
  ConfigChannel.invite_delay_channel = (yyvsp[-1].unsigned_number);
}
#line 5956 "conf_parser.c"
    break;

  case 553: /* channel_invite_expire_time: INVITE_EXPIRE_TIME '=' unsigned_timespec ';'  */
#line 2723 "conf_parser.y"
{
  ConfigChannel.invite_expire_time = (yyvsp[-1].unsigned_number);
}
#line 5964 "conf_parser.c"
    break;

  case 554: /* channel_knock_client_count: KNOCK_CLIENT_COUNT '=' unsigned_number ';'  */
#line 2728 "conf_parser.y"
{
  ConfigChannel.knock_client_count = (yyvsp[-1].unsigned_number);
}
#line 5972 "conf_parser.c"
    break;

  case 555: /* channel_knock_client_time: KNOCK_CLIENT_TIME '=' unsigned_timespec ';'  */
#line 2733 "conf_parser.y"
{
  ConfigChannel.knock_client_time = (yyvsp[-1].unsigned_number);
}
#line 5980 "conf_parser.c"
    break;

  case 556: /* channel_knock_delay_channel: KNOCK_DELAY_CHANNEL '=' unsigned_timespec ';'  */
#line 2738 "conf_parser.y"
{
  ConfigChannel.knock_delay_channel = (yyvsp[-1].unsigned_number);
}
#line 5988 "conf_parser.c"
    break;

  case 557: /* channel_max_channels: MAX_CHANNELS '=' unsigned_number ';'  */
#line 2743 "conf_parser.y"
{
  ConfigChannel.max_channels = (yyvsp[-1].unsigned_number);
}
#line 5996 "conf_parser.c"
    break;

  case 558: /* channel_max_invites: MAX_INVITES '=' unsigned_number ';'  */
#line 2748 "conf_parser.y"
{
  ConfigChannel.max_invites = (yyvsp[-1].unsigned_number);
}
#line 6004 "conf_parser.c"
    break;

  case 559: /* channel_max_bans: MAX_BANS '=' unsigned_number ';'  */
#line 2753 "conf_parser.y"
{
  ConfigChannel.max_bans = (yyvsp[-1].unsigned_number);
}
#line 6012 "conf_parser.c"
    break;

  case 560: /* channel_max_bans_large: MAX_BANS_LARGE '=' unsigned_number ';'  */
#line 2758 "conf_parser.y"
{
  ConfigChannel.max_bans_large = (yyvsp[-1].unsigned_number);
}
#line 6020 "conf_parser.c"
    break;

  case 561: /* channel_max_kick_length: MAX_KICK_LENGTH '=' unsigned_number ';'  */
#line 2763 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  if ((yyvsp[-1].unsigned_number) < 1 || (yyvsp[-1].unsigned_number) > KICKLEN)
  {
    char buf[IRCD_BUFSIZE];

    snprintf(buf, sizeof(buf), "max_kick_length out of range, setting to %d", KICKLEN);
    conf_report_warning(buf);

    ConfigChannel.max_kick_length = KICKLEN;
  }
  else
    ConfigChannel.max_kick_length = (yyvsp[-1].unsigned_number);
}
#line 6041 "conf_parser.c"
    break;

  case 562: /* channel_max_topic_length: MAX_TOPIC_LENGTH '=' unsigned_number ';'  */
#line 2781 "conf_parser.y"
{
  if ((yyvsp[-1].unsigned_number) < 1 || (yyvsp[-1].unsigned_number) > TOPICLEN)
    ConfigChannel.max_topic_length = TOPICLEN;
  else
    ConfigChannel.max_topic_length = (yyvsp[-1].unsigned_number);
}
#line 6052 "conf_parser.c"
    break;

  case 563: /* channel_default_join_flood_count: DEFAULT_JOIN_FLOOD_COUNT '=' unsigned_number ';'  */
#line 2789 "conf_parser.y"
{
  ConfigChannel.default_join_flood_count = (yyvsp[-1].unsigned_number);
}
#line 6060 "conf_parser.c"
    break;

  case 564: /* channel_default_join_flood_time: DEFAULT_JOIN_FLOOD_TIME '=' unsigned_timespec ';'  */
#line 2794 "conf_parser.y"
{
  ConfigChannel.default_join_flood_time = (yyvsp[-1].unsigned_number);
}
#line 6068 "conf_parser.c"
    break;

  case 577: /* serverhide_flatten_links: FLATTEN_LINKS '=' TBOOL ';'  */
#line 2816 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    ConfigServerHide.flatten_links = (yyvsp[-1].boolean);
}
#line 6077 "conf_parser.c"
    break;

  case 578: /* serverhide_flatten_links_delay: FLATTEN_LINKS_DELAY '=' uint32_timespec ';'  */
#line 2822 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    ConfigServerHide.flatten_links_delay = (yyvsp[-1].uint32_number);
}
#line 6086 "conf_parser.c"
    break;

  case 579: /* serverhide_flatten_links_file: FLATTEN_LINKS_FILE '=' QSTRING ';'  */
#line 2828 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    io_free(ConfigServerHide.flatten_links_file);
    ConfigServerHide.flatten_links_file = io_strdup(yylval.string);
  }
}
#line 6098 "conf_parser.c"
    break;

  case 580: /* serverhide_disable_remote_commands: DISABLE_REMOTE_COMMANDS '=' TBOOL ';'  */
#line 2837 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    ConfigServerHide.disable_remote_commands = (yyvsp[-1].boolean);
}
#line 6107 "conf_parser.c"
    break;

  case 581: /* serverhide_hide_servers: HIDE_SERVERS '=' TBOOL ';'  */
#line 2843 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    ConfigServerHide.hide_servers = (yyvsp[-1].boolean);
}
#line 6116 "conf_parser.c"
    break;

  case 582: /* serverhide_hide_services: HIDE_SERVICES '=' TBOOL ';'  */
#line 2849 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    ConfigServerHide.hide_services = (yyvsp[-1].boolean);
}
#line 6125 "conf_parser.c"
    break;

  case 583: /* serverhide_hidden_name: HIDDEN_NAME '=' QSTRING ';'  */
#line 2855 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    io_free(ConfigServerHide.hidden_name);
    ConfigServerHide.hidden_name = io_strdup(yylval.string);
  }
}
#line 6137 "conf_parser.c"
    break;

  case 584: /* serverhide_hidden: HIDDEN '=' TBOOL ';'  */
#line 2864 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    ConfigServerHide.hidden = (yyvsp[-1].boolean);
}
#line 6146 "conf_parser.c"
    break;


#line 6150 "conf_parser.c"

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

