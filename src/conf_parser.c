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
#define YYLAST   1167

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
       0,   441,   441,   442,   445,   446,   447,   448,   449,   450,
     451,   452,   453,   454,   455,   456,   457,   458,   459,   460,
     461,   462,   463,   464,   465,   466,   467,   468,   469,   470,
     474,   485,   496,   507,   518,   529,   538,   540,   540,   549,
     556,   568,   569,   570,   571,   572,   575,   584,   595,   595,
     604,   611,   623,   624,   625,   626,   627,   628,   629,   632,
     647,   662,   674,   680,   682,   687,   690,   695,   698,   707,
     709,   709,   710,   711,   712,   713,   714,   715,   716,   717,
     718,   719,   720,   721,   722,   725,   734,   743,   757,   771,
     781,   795,   804,   810,   834,   857,   866,   876,   878,   878,
     879,   880,   881,   882,   884,   893,   902,   916,   915,   933,
     933,   934,   934,   934,   936,   942,   953,   952,   987,   987,
     988,   988,   988,   988,   988,   990,   996,  1002,  1008,  1031,
    1032,  1032,  1034,  1034,  1035,  1037,  1047,  1047,  1060,  1061,
    1063,  1063,  1064,  1064,  1066,  1074,  1077,  1083,  1082,  1088,
    1092,  1096,  1100,  1104,  1108,  1112,  1116,  1127,  1126,  1188,
    1188,  1189,  1190,  1191,  1192,  1193,  1194,  1195,  1196,  1197,
    1198,  1199,  1201,  1207,  1213,  1219,  1225,  1236,  1242,  1253,
    1259,  1266,  1265,  1271,  1271,  1272,  1276,  1280,  1284,  1288,
    1292,  1296,  1300,  1304,  1308,  1312,  1316,  1320,  1324,  1328,
    1332,  1336,  1340,  1344,  1348,  1352,  1356,  1360,  1364,  1368,
    1372,  1376,  1380,  1391,  1390,  1433,  1433,  1434,  1435,  1436,
    1437,  1438,  1439,  1440,  1441,  1442,  1443,  1444,  1445,  1447,
    1453,  1459,  1465,  1471,  1477,  1483,  1489,  1496,  1502,  1508,
    1518,  1517,  1524,  1523,  1528,  1528,  1529,  1533,  1537,  1541,
    1547,  1547,  1548,  1548,  1548,  1548,  1548,  1550,  1550,  1552,
    1552,  1554,  1558,  1564,  1570,  1581,  1580,  1636,  1636,  1637,
    1638,  1639,  1640,  1641,  1642,  1643,  1645,  1651,  1657,  1663,
    1675,  1674,  1680,  1680,  1682,  1686,  1690,  1694,  1698,  1702,
    1706,  1710,  1714,  1720,  1735,  1734,  1757,  1757,  1758,  1758,
    1758,  1758,  1760,  1766,  1772,  1782,  1784,  1784,  1785,  1785,
    1787,  1804,  1803,  1826,  1826,  1827,  1827,  1827,  1827,  1829,
    1835,  1855,  1854,  1860,  1860,  1861,  1865,  1869,  1873,  1877,
    1881,  1885,  1889,  1893,  1897,  1901,  1912,  1911,  1930,  1930,
    1931,  1931,  1931,  1933,  1940,  1939,  1945,  1945,  1946,  1950,
    1954,  1958,  1962,  1966,  1970,  1974,  1978,  1982,  1993,  1992,
    2048,  2048,  2049,  2050,  2051,  2052,  2053,  2054,  2055,  2056,
    2057,  2058,  2059,  2060,  2061,  2062,  2063,  2064,  2066,  2072,
    2078,  2084,  2090,  2096,  2109,  2122,  2128,  2134,  2138,  2145,
    2144,  2149,  2149,  2150,  2154,  2160,  2171,  2177,  2183,  2194,
    2193,  2218,  2218,  2219,  2219,  2219,  2221,  2241,  2252,  2251,
    2274,  2274,  2275,  2275,  2275,  2277,  2283,  2293,  2295,  2295,
    2296,  2296,  2298,  2312,  2311,  2330,  2330,  2331,  2331,  2331,
    2333,  2339,  2349,  2351,  2351,  2352,  2353,  2354,  2355,  2356,
    2357,  2358,  2359,  2360,  2361,  2362,  2363,  2364,  2365,  2366,
    2367,  2368,  2369,  2370,  2371,  2372,  2373,  2374,  2375,  2376,
    2377,  2378,  2379,  2380,  2381,  2382,  2383,  2384,  2385,  2386,
    2387,  2388,  2389,  2390,  2391,  2394,  2399,  2404,  2409,  2414,
    2419,  2424,  2429,  2434,  2439,  2444,  2449,  2454,  2462,  2467,
    2472,  2477,  2482,  2487,  2492,  2497,  2502,  2507,  2512,  2517,
    2522,  2527,  2532,  2537,  2542,  2547,  2552,  2557,  2566,  2571,
    2576,  2581,  2586,  2591,  2615,  2617,  2617,  2618,  2619,  2620,
    2621,  2622,  2623,  2624,  2626,  2638,  2646,  2654,  2662,  2672,
    2686,  2688,  2688,  2689,  2690,  2691,  2692,  2693,  2694,  2695,
    2696,  2697,  2698,  2699,  2700,  2701,  2702,  2703,  2704,  2705,
    2706,  2707,  2709,  2714,  2719,  2724,  2729,  2734,  2739,  2744,
    2749,  2754,  2759,  2764,  2769,  2787,  2795,  2800,  2805,  2810,
    2818,  2820,  2820,  2821,  2822,  2823,  2824,  2825,  2826,  2827,
    2828,  2829,  2831,  2837,  2843,  2852,  2858,  2864,  2870,  2879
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
    -653,   628,  -653,  -184,  -202,  -200,  -653,  -194,  -653,  -653,
    -181,  -653,  -176,  -653,  -653,  -653,  -155,  -152,  -653,  -653,
    -653,  -153,  -124,  -653,  -104,  -653,   -80,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,   254,   766,   -73,   412,   -63,
     -31,    15,   -19,   392,   -13,    -1,    68,  -653,   -45,  -155,
      69,    71,    73,   475,   530,    77,    34,    93,     7,    94,
      97,    61,   115,   118,    22,  -653,  -653,  -653,  -653,  -653,
     119,   121,   125,   127,   128,   129,   135,   137,   142,   146,
     150,   151,   154,   157,   159,   165,   166,   175,     6,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,   589,  -653,
     179,   184,   187,   191,   192,   194,    29,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,   604,    24,  -653,   196,    16,  -653,
    -653,    45,  -653,   198,   200,   202,   203,   206,   207,   209,
     210,   211,   217,   221,   222,   223,   231,   232,   234,   236,
     237,   238,   241,   250,   253,   255,   259,   260,   261,   262,
     269,   271,   272,   274,   277,   279,   282,   287,   288,   291,
     293,   294,   172,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,   381,    31,   331,   -47,   110,   133,    30,
     374,    39,  -653,   298,   299,   300,   303,   307,   313,   320,
     322,   264,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,   174,   325,   327,   328,   330,   334,   335,   340,   341,
     352,   353,   361,   362,   108,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,   182,   180,
     364,    41,  -653,  -653,  -653,    86,   281,  -653,   366,    18,
    -653,  -653,    56,  -653,   336,   372,   376,   229,  -653,   397,
     185,  -107,  -107,  -107,   382,  -107,   382,  -107,   185,  -107,
    -107,   185,   185,   185,   185,   383,   383,   375,  -653,   385,
     387,   389,   390,   394,   398,   401,   402,   403,   405,   408,
     409,   215,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,   185,   185,   406,   383,   416,   417,
     415,  -653,   421,   414,   422,   423,   424,   425,   426,  -653,
     430,   431,   436,   438,   439,   440,   441,   450,   131,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,   451,   452,    58,  -653,
    -653,  -653,   459,   457,  -653,  -653,   456,   460,    32,  -653,
    -653,  -653,  -107,   185,  -107,  -107,   482,   484,   185,   185,
     487,  -107,   185,   185,   185,   383,   185,   185,  -107,   383,
     382,  -107,   185,   185,   468,   489,  -107,  -107,   492,  -107,
     474,   495,   185,   496,   497,   185,  -107,  -107,  -107,   498,
     185,   477,  -653,   479,   478,   483,  -653,   485,   486,   490,
     219,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,   491,
     494,    63,  -653,  -653,  -653,   481,   501,   502,  -653,   504,
    -653,    28,  -653,  -653,  -653,  -653,  -653,  -653,   432,  -653,
    -653,  -653,   507,   510,   512,    36,  -653,  -653,  -653,   509,
     513,   514,  -653,   515,   517,   518,   519,   520,   521,   523,
     178,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,   529,   528,   531,   535,    13,  -653,  -653,  -653,
    -653,   554,   555,  -107,   500,   561,   546,   569,   570,   548,
    -653,  -653,   573,   556,   574,   558,   382,   383,   562,   563,
     564,   566,   575,   577,   567,  -653,   578,   568,  -653,    92,
    -653,  -653,  -653,  -653,   581,   583,  -653,   576,   587,   580,
     594,   595,   596,    19,  -653,  -653,  -653,  -653,  -653,   602,
     600,  -653,   601,   603,  -653,   605,    55,  -653,  -653,  -653,
    -653,   608,   609,   610,  -653,   611,  -653,   613,   312,   312,
     614,   -83,  -653,   615,   620,  -653,   621,   622,  -653,   623,
     624,   629,   630,   631,   632,   633,   634,   638,  -653,   639,
     640,  -653,  -653,   185,   185,   185,   185,   606,   185,   185,
     185,  -107,   -16,   -16,   641,  -653,   642,   643,   644,   648,
     651,   652,  -653,  -653,   607,    42,   656,   598,   657,   658,
     654,   661,   662,   395,  -107,   663,   664,  -107,   665,   666,
    -653,   667,   668,   669,  -653,   670,  -653,   671,   674,   672,
    -653,   673,   675,   676,   677,   678,   679,   680,   681,   682,
     683,   684,   685,   686,   687,   688,   689,   690,   691,   692,
     693,   694,   695,   696,   697,   698,   699,   700,   701,   702,
     703,   704,   705,   706,   707,   708,   709,   710,   711,   712,
    -653,  -653,   716,   625,   713,   717,   719,   720,   718,  -653,
     722,   723,   721,  -653,  -653,   725,   726,   724,   395,   727,
    -653,   -47,  -653,   728,   731,   729,  -653,  -653,   733,   747,
     730,   734,   736,   737,   738,   759,   740,   741,   739,  -653,
    -653,   743,   744,   745,   746,  -653,   748,   749,   750,   751,
     752,   753,   754,   755,  -653,   756,   757,   758,   760,   761,
     762,   763,   764,   765,   767,   768,   769,  -653,  -653,   773,
     742,   771,  -653,   772,  -653,   227,  -653,   776,   777,   778,
     779,   780,  -653,   781,  -653,  -653,   782,   775,   785,   783,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,   312,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,   784,   786,   787,   788,   789,   790,   791,   792,   793,
    -653,   544,   544,   794,    72,  -653,   795,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,   796,   797,   798,   799,   800,   801,
     802,     5,   803,   804,  -653,   805,   806,   807,   808,   809,
     810,  -653,   811,   812,  -653,  -653,   813,   814,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,   815,   816,
     365,   817,   818,   819,  -653,   820,   821,  -653,   822,   823,
      83,   499,   480,  -653,  -653,  -653,   824,   825,  -653,   826,
     827,   434,   828,   829,   830,   831,   832,   833,   834,  -653,
     835,   836,   837,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,   838,   590,  -653,  -653,   839,   840,
     841,  -653,    37,  -653,  -653,  -653,  -653,   844,   845,   846,
     847,  -653,  -653,   848,   617,   849,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,   544,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -192,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -186,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -149,  -653,   395,   395,
     850,  -653,  -653,  -653,  -653,  -653,   660,  -653,   851,  -653,
     852,   853,  -653,   854,  -653,   855,   856,  -653,  -653,   857,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -140,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,   -97,  -653,  -653,   843,  -136,   859,   862,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,   -49,  -653,  -653,  -653,
       5,  -653,   365,  -653,    83,  -653,  -653,  -653,   646,   565,
     913,   842,   867,   923,   861,   928,  -653,   434,  -653,   590,
     863,   864,   865,   582,  -653,  -653,   617,  -653,  -653,  -653,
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
    -653,  -653,  -653,  -273,  -310,  -321,  -613,  -308,  -309,  -653,
     276,   286,  -633,  -653,   111,   116,  -652,  -653,  -653,   900,
    -653,  -653,   257,  -653,  -653,   858,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
     979,  -653,  -653,  -653,  -653,  -653,  -653,   584,  -653,  -653,
    -653,  -653,  -653,   505,  -653,  -653,  -653,  -653,  -653,  -653,
     860,  -653,  -653,  -653,  -653,    95,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,   571,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,   -87,  -653,  -653,
    -653,   770,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,   -72,  -653,
     612,  -653,  -653,  -653,    14,  -653,  -653,  -653,  -653,  -653,
     626,  -653,  -653,  -653,  -653,  -653,  -653,  -653,   -68,  -653,
    -653,  -653,  -653,   559,  -653,  -653,  -653,  -653,  -653,   868,
    -653,  -653,  -653,  -653,   503,  -653,  -653,  -653,  -653,  -653,
     -89,  -653,  -653,  -653,   532,  -653,  -653,  -653,  -653,   -81,
    -653,  -653,  -653,   714,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,   -60,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,   627,  -653,  -653,  -653,  -653,
    -653,   715,  -653,  -653,  -653,  -653,   946,  -653,  -653,  -653,
    -653,   732,  -653,  -653,  -653,  -653,   903,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,   960,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,   989,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,
    -653,  -653,  -653,  -653,  -653,  -653,  -653,  -653,   869,  -653,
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
     846,   865,   600,   603,   604,   620,   609,    89,   297,   610,
     612,   613,  1026,    55,   522,    56,   146,   146,  1149,   297,
     568,    58,  1150,    80,  1151,   395,    53,    54,  1152,   475,
     129,   492,   468,   405,    61,   289,   639,   492,   978,    63,
     522,   866,   289,    90,   869,   611,   405,  1171,   614,   615,
     616,   617,    67,   130,   131,    81,   582,   582,   523,   395,
      69,  1153,    73,    82,   468,  1154,    91,    92,    93,    94,
    1166,   132,   841,   842,  1167,    95,    96,    97,    98,   147,
     147,   636,   637,   476,   523,    99,   100,   101,   396,   486,
     487,    74,   477,   556,   478,   102,   103,   104,   524,   105,
     106,   598,   599,   671,   684,   673,   674,   107,   688,   261,
    1062,    76,   680,  1168,  1063,   493,   262,  1169,   298,   687,
     689,   493,   396,   690,   524,   598,   814,   695,   696,   298,
     569,   698,   362,    83,   363,    78,   364,   705,   706,   707,
     672,   263,   128,   406,   525,   677,   678,   133,   979,   681,
     682,   683,   144,   685,   686,   397,   406,   365,   479,   691,
     692,  1175,   469,   407,   264,  1176,   583,   583,   236,   701,
     525,   134,   704,   152,   366,   265,   407,   709,   153,   499,
     570,   154,   155,   556,   145,  1027,   367,   135,   368,   397,
     571,   156,   841,   842,   469,   494,   151,   369,   572,  -136,
     266,   494,   233,   557,   500,   267,  -136,   157,   158,   855,
     856,   159,   160,   370,   234,   980,   329,   327,   268,   269,
     453,   501,   270,   271,   754,   758,   770,   403,   978,   580,
     791,   161,   470,   307,   290,   981,   769,   330,   331,   729,
     360,   290,   371,   669,   502,   454,   162,   735,  1128,   163,
     164,   567,   565,   584,   584,    80,   585,   585,  1064,   165,
     166,   372,   455,  1065,   470,   242,   799,   167,   168,   663,
     169,   373,   170,   304,   722,   171,   172,   173,   174,   374,
     841,  1016,   568,   235,   239,   456,   240,    81,   241,   503,
     558,   375,   288,   557,   175,    82,   176,   177,   178,   272,
     179,   273,   243,   781,   180,   504,   332,   303,   296,   302,
     244,   245,   246,   181,   333,   247,   248,   249,   250,   554,
     490,   376,   840,   377,   182,   183,   334,   305,   184,   185,
     306,   309,   475,   310,   335,   336,   337,   311,   979,   312,
     313,   314,   659,   491,   338,   840,   457,   315,   840,   316,
     831,   832,   833,   834,   317,   836,   837,   838,   318,   505,
     186,   187,   319,   320,   339,    83,   321,   188,   189,   322,
     506,   323,   507,   458,   190,   499,   191,   324,   325,   508,
     558,   509,   453,   451,   541,  1044,   476,   326,   340,   748,
     563,   354,   569,   152,   596,   477,   355,   478,   153,   356,
     500,   154,   155,   357,   358,   980,   359,   454,   402,  1045,
     412,   156,   413,   129,   414,   415,  1155,   501,   416,   417,
     459,   418,   419,   420,   455,   981,   634,   157,   158,   421,
     718,   159,   160,   422,   423,   424,   130,   131,  1075,   594,
     502,  1046,   570,   425,   426,  1076,   427,   456,   428,   429,
     430,   161,   571,   431,   132,   806,   807,   808,   809,   810,
     572,   479,   432,  1077,  1078,   433,   162,   434,  1079,   163,
     164,   435,   436,   437,   438,   539,   242,  1047,  1048,   165,
     166,   439,  1049,   440,   441,   503,   442,   167,   168,   443,
     169,   444,   170,  1172,   445,   171,   172,   173,   174,   446,
     447,   504,  1080,   448,  1050,   449,   450,  1081,   457,  1082,
     531,   532,   533,   243,   175,   534,   176,   177,   178,   535,
     179,   244,   245,   246,   180,   536,   247,   248,   249,   250,
     133,   261,   537,   181,   538,   458,  1083,   542,   262,   543,
     544,  1084,   545,   591,   182,   183,   546,   547,   184,   185,
    1085,  1051,   548,   549,   134,   505,  1006,  1007,  1008,  1009,
    1010,  1011,  1012,   263,   550,   551,   506,  1086,   507,  1087,
     135,  1052,  1088,   552,   553,   508,   564,   509,   579,   592,
     186,   187,   459,   593,   595,   621,   264,   188,   189,  1089,
     329,   605,   618,   638,   190,   622,   191,   265,  1090,   623,
    1091,   624,   625,  1092,   864,   362,   626,   363,  1093,   364,
     627,   330,   331,   628,   629,   630,  1094,   631,  1095,  1096,
     632,   633,   266,   640,   641,   642,   644,   267,     2,     3,
     365,   643,     4,  1097,   645,   646,   647,   648,   649,  1098,
     268,   269,   651,   652,   270,   271,   731,   366,   653,     5,
     654,   655,   656,   657,     6,  1193,     7,  1194,     8,   367,
       9,   368,   658,   661,   662,  1112,   665,   666,   667,   675,
     369,   676,   668,    10,   679,   693,   694,    11,    12,   697,
     332,   699,   700,   702,   703,   708,   370,   710,   333,   711,
     712,   724,  1135,    13,  1069,   713,  1068,   715,   716,  1181,
     334,    14,   717,   720,  1180,  1195,   721,   759,   335,   336,
     337,    15,    16,   725,   726,   371,   728,   732,   338,   737,
    1196,   272,   733,   273,   734,   738,   739,   741,  1113,   742,
     743,   744,   745,   746,   372,   747,    17,    18,   339,   750,
     751,   756,   757,   752,   373,  1197,  1198,   753,   760,  1114,
    1136,    19,   374,   761,  1115,  1137,   762,   763,   764,  1116,
     765,   767,   340,   766,   375,   768,    20,    89,   783,   771,
     772,   773,  1117,   774,  1118,  1119,  1138,   777,    21,    22,
     779,  1139,   775,  1199,   776,   858,  1140,  1200,   778,  1120,
      23,   785,   787,   784,   376,  1121,   377,   786,    24,  1141,
      25,  1142,  1143,    90,    26,    27,   788,   789,   790,   793,
     794,   795,   919,   835,   854,   796,  1144,   798,   801,   802,
     803,   804,  1145,   805,   813,   816,    91,    92,    93,    94,
     817,   818,   819,   820,   821,    95,    96,    97,    98,   822,
     823,   824,   825,   826,   827,    99,   100,   101,   828,   829,
     830,   847,   848,   849,   850,   102,   103,   104,   851,   105,
     106,   852,   853,   857,   859,   860,   861,   107,   862,   863,
     867,   868,   870,  1158,   872,   873,   871,   815,   876,   874,
     875,   877,   878,   879,   811,   880,   881,   882,   883,   884,
     885,   886,   887,   888,   889,   890,   891,   892,   893,   894,
     895,   896,   897,   898,   899,   900,   901,   902,   903,   904,
     905,   906,   907,   908,   909,   910,   911,   912,   913,   914,
     915,   916,   917,   918,   921,   920,   922,   923,   924,   925,
     926,   927,   928,   929,   940,   936,   930,   934,   937,   938,
     939,   942,   941,   943,   944,   945,   946,   947,   948,   949,
     950,   951,   952,  1184,   975,  1017,   953,  1013,   954,   955,
     956,   957,   958,   959,   960,   961,   962,   963,   964,   238,
     965,   966,   967,   968,   969,   970,  1183,   971,   972,   973,
     974,   976,   977,   987,   988,   989,   990,   994,   935,   993,
     991,   992,   995,   996,   997,  1186,   998,   999,  1000,  1001,
    1002,  1003,  1004,  1005,  1015,  1018,  1019,  1020,  1021,  1022,
    1023,  1024,  1025,  1030,  1031,  1032,  1033,  1034,  1035,  1036,
    1037,  1038,  1039,  1040,  1041,  1042,  1043,  1055,  1056,  1057,
    1058,  1059,  1060,  1061,  1071,  1072,  1073,  1074,  1101,  1102,
    1103,  1104,  1105,  1106,  1107,  1108,  1109,  1110,  1111,  1124,
    1170,  1182,  1125,  1126,  1130,  1131,  1132,  1133,  1134,  1148,
    1157,  1185,  1187,   308,  1159,  1160,  1161,  1162,  1163,  1164,
    1165,  1173,  1174,  1190,  1191,  1192,  1203,  1129,   792,   736,
    1188,   749,  1179,  1156,  1178,   755,   719,  1202,  1189,   800,
    1177,   782,   660,   730,   404,   452,   361,   328,   723,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   635,     0,   664,     0,     0,     0,     0,     0,     0,
     540,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   555,     0,     0,     0,     0,     0,     0,     0,
     670,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   566,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   581
};

static const yytype_int16 yycheck[] =
{
     633,   653,   311,   312,   313,   326,   316,     1,     1,   317,
     319,   320,     7,   215,     1,   215,     1,     1,   210,     1,
       1,   215,   214,     1,   210,     1,   210,   211,   214,     1,
       1,     1,     1,     1,   215,     1,   357,     1,     1,   215,
       1,   654,     1,    37,   657,   318,     1,   183,   321,   322,
     323,   324,   207,    24,    25,    33,     1,     1,    45,     1,
     212,   210,   215,    41,     1,   214,    60,    61,    62,    63,
     210,    42,   208,   209,   214,    69,    70,    71,    72,    64,
      64,   354,   355,    55,    45,    79,    80,    81,    64,   136,
     137,   215,    64,     1,    66,    89,    90,    91,    85,    93,
      94,   208,   209,   412,   425,   414,   415,   101,   429,     1,
      27,   215,   421,   210,    31,    85,     8,   214,   111,   428,
     430,    85,    64,   431,    85,   208,   209,   436,   437,   111,
     111,   439,     1,   111,     3,   215,     5,   446,   447,   448,
     413,    33,   215,   111,   131,   418,   419,   118,   111,   422,
     423,   424,   215,   426,   427,   131,   111,    26,   130,   432,
     433,   210,   131,   131,    56,   214,   111,   111,   213,   442,
     131,   142,   445,     1,    43,    67,   131,   450,     6,     1,
     161,     9,    10,     1,   215,   180,    55,   158,    57,   131,
     171,    19,   208,   209,   131,   165,   215,    66,   179,   165,
      92,   165,   215,   111,    26,    97,   165,    35,    36,   167,
     168,    39,    40,    82,   215,   178,     1,   211,   110,   111,
       1,    43,   114,   115,   211,   533,   547,   211,     1,   211,
     211,    59,   201,   211,   200,   198,   546,    22,    23,   211,
     211,   200,   111,   211,    66,    26,    74,   211,   211,    77,
      78,   165,   211,   198,   198,     1,   201,   201,   175,    87,
      88,   130,    43,   180,   201,     1,   211,    95,    96,   211,
      98,   140,   100,   212,   211,   103,   104,   105,   106,   148,
     208,   209,     1,   215,   215,    66,   215,    33,   215,   111,
     198,   160,   215,   111,   122,    41,   124,   125,   126,   191,
     128,   193,    38,   211,   132,   127,    91,   210,   215,   215,
      46,    47,    48,   141,    99,    51,    52,    53,    54,   211,
     210,   190,   631,   192,   152,   153,   111,   212,   156,   157,
     212,   212,     1,   212,   119,   120,   121,   212,   111,   212,
     212,   212,   211,   210,   129,   654,   127,   212,   657,   212,
     623,   624,   625,   626,   212,   628,   629,   630,   212,   181,
     188,   189,   212,   212,   149,   111,   212,   195,   196,   212,
     192,   212,   194,   154,   202,     1,   204,   212,   212,   201,
     198,   203,     1,   211,   210,    20,    55,   212,   173,   211,
     210,   212,   111,     1,   209,    64,   212,    66,     6,   212,
      26,     9,    10,   212,   212,   178,   212,    26,   212,    44,
     212,    19,   212,     1,   212,   212,  1068,    43,   212,   212,
     201,   212,   212,   212,    43,   198,   211,    35,    36,   212,
     211,    39,    40,   212,   212,   212,    24,    25,     4,   210,
      66,    76,   161,   212,   212,    11,   212,    66,   212,   212,
     212,    59,   171,   212,    42,   143,   144,   145,   146,   147,
     179,   130,   212,    29,    30,   212,    74,   212,    34,    77,
      78,   212,   212,   212,   212,   211,     1,   112,   113,    87,
      88,   212,   117,   212,   212,   111,   212,    95,    96,   212,
      98,   212,   100,  1126,   212,   103,   104,   105,   106,   212,
     212,   127,    68,   212,   139,   212,   212,    73,   127,    75,
     212,   212,   212,    38,   122,   212,   124,   125,   126,   212,
     128,    46,    47,    48,   132,   212,    51,    52,    53,    54,
     118,     1,   212,   141,   212,   154,   102,   212,     8,   212,
     212,   107,   212,   207,   152,   153,   212,   212,   156,   157,
     116,   186,   212,   212,   142,   181,    12,    13,    14,    15,
      16,    17,    18,    33,   212,   212,   192,   133,   194,   135,
     158,   206,   138,   212,   212,   201,   212,   203,   212,   207,
     188,   189,   201,   207,   187,   210,    56,   195,   196,   155,
       1,   209,   209,   187,   202,   210,   204,    67,   164,   212,
     166,   212,   212,   169,   209,     1,   212,     3,   174,     5,
     212,    22,    23,   212,   212,   212,   182,   212,   184,   185,
     212,   212,    92,   207,   207,   210,   212,    97,     0,     1,
      26,   210,     4,   199,   212,   212,   212,   212,   212,   205,
     110,   111,   212,   212,   114,   115,   214,    43,   212,    21,
     212,   212,   212,   212,    26,    73,    28,    75,    30,    55,
      32,    57,   212,   212,   212,    75,   207,   210,   212,   187,
      66,   187,   212,    45,   187,   207,   187,    49,    50,   187,
      91,   207,   187,   187,   187,   187,    82,   210,    99,   210,
     212,   210,    75,    65,   214,   212,   197,   212,   212,   134,
     111,    73,   212,   212,    58,   123,   212,   207,   119,   120,
     121,    83,    84,   212,   212,   111,   212,   210,   129,   210,
     138,   191,   212,   193,   212,   212,   212,   212,   138,   212,
     212,   212,   212,   212,   130,   212,   108,   109,   149,   210,
     212,   187,   187,   212,   140,   163,   164,   212,   187,   159,
     133,   123,   148,   207,   164,   138,   187,   187,   210,   169,
     187,   187,   173,   207,   160,   207,   138,     1,   187,   207,
     207,   207,   182,   207,   184,   185,   159,   210,   150,   151,
     212,   164,   207,   201,   207,   187,   169,   205,   210,   199,
     162,   215,   212,   210,   190,   205,   192,   210,   170,   182,
     172,   184,   185,    37,   176,   177,   212,   212,   212,   207,
     210,   210,   187,   207,   207,   212,   199,   212,   210,   210,
     210,   210,   205,   210,   210,   210,    60,    61,    62,    63,
     210,   210,   210,   210,   210,    69,    70,    71,    72,   210,
     210,   210,   210,   210,   210,    79,    80,    81,   210,   210,
     210,   210,   210,   210,   210,    89,    90,    91,   210,    93,
      94,   210,   210,   207,   207,   207,   212,   101,   207,   207,
     207,   207,   207,   213,   207,   207,   210,   601,   207,   210,
     210,   207,   210,   210,   598,   210,   210,   210,   210,   210,
     210,   210,   210,   210,   210,   210,   210,   210,   210,   210,
     210,   210,   210,   210,   210,   210,   210,   210,   210,   210,
     210,   210,   210,   210,   210,   210,   210,   210,   210,   210,
     210,   210,   210,   207,   207,   212,   207,   207,   210,   207,
     207,   210,   207,   207,   187,   207,   212,   210,   207,   210,
     207,   207,   212,   207,   207,   207,   187,   207,   207,   210,
     207,   207,   207,    86,   212,   844,   210,   841,   210,   210,
     210,   210,   210,   210,   210,   210,   210,   210,   210,    69,
     210,   210,   210,   210,   210,   210,   134,   210,   210,   210,
     207,   210,   210,   207,   207,   207,   207,   212,   731,   207,
     210,   210,   207,   210,   210,   134,   210,   210,   210,   210,
     210,   210,   210,   210,   210,   210,   210,   210,   210,   210,
     210,   210,   210,   210,   210,   210,   210,   210,   210,   210,
     210,   210,   210,   210,   210,   210,   210,   210,   210,   210,
     210,   210,   210,   210,   210,   210,   210,   210,   210,   210,
     210,   210,   210,   210,   210,   210,   210,   210,   210,   210,
     207,   138,   212,   212,   210,   210,   210,   210,   210,   210,
     210,   138,   134,    84,   213,   213,   213,   213,   213,   213,
     213,   212,   210,   210,   210,   210,   210,   982,   573,   495,
    1167,   510,  1154,  1069,  1152,   526,   460,  1176,  1169,   586,
    1150,   559,   378,   481,   148,   192,   136,   108,   471,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   341,    -1,   398,    -1,    -1,    -1,    -1,    -1,    -1,
     251,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   274,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     408,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   291,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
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
     207,   212,   207,   207,   209,   232,   222,   207,   207,   222,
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
#line 438 "conf_parser.y"
            { io_free(((*yyvaluep).string)); }
#line 2735 "conf_parser.c"
        break;

    case YYSYMBOL_module_string: /* module_string  */
#line 438 "conf_parser.y"
            { io_free(((*yyvaluep).string)); }
#line 2741 "conf_parser.c"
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
#line 475 "conf_parser.y"
{
  if ((yyvsp[0].uintmax_number) > UINT_MAX)
  {
    yyerror("Integer literal out of range");
    YYERROR;
  }

  (yyval.unsigned_number) = (unsigned int)(yyvsp[0].uintmax_number);
}
#line 3022 "conf_parser.c"
    break;

  case 31: /* uint32_number: NUMBER  */
#line 486 "conf_parser.y"
{
  if ((yyvsp[0].uintmax_number) > UINT32_MAX)
  {
    yyerror("Integer literal out of range");
    YYERROR;
  }

  (yyval.uint32_number) = (uint32_t)(yyvsp[0].uintmax_number);
}
#line 3036 "conf_parser.c"
    break;

  case 32: /* size_number: NUMBER  */
#line 497 "conf_parser.y"
{
  if ((yyvsp[0].uintmax_number) > SIZE_MAX)
  {
    yyerror("Integer literal out of range");
    YYERROR;
  }

  (yyval.size_number) = (size_t)(yyvsp[0].uintmax_number);
}
#line 3050 "conf_parser.c"
    break;

  case 33: /* unsigned_timespec: uintmax_timespec  */
#line 508 "conf_parser.y"
{
  if ((yyvsp[0].uintmax_number) > UINT_MAX)
  {
    yyerror("Duration out of range");
    YYERROR;
  }

  (yyval.unsigned_number) = (unsigned int)(yyvsp[0].uintmax_number);
}
#line 3064 "conf_parser.c"
    break;

  case 34: /* uint32_timespec: uintmax_timespec  */
#line 519 "conf_parser.y"
{
  if ((yyvsp[0].uintmax_number) > UINT32_MAX)
  {
    yyerror("Duration out of range");
    YYERROR;
  }

  (yyval.uint32_number) = (uint32_t)(yyvsp[0].uintmax_number);
}
#line 3078 "conf_parser.c"
    break;

  case 35: /* uintmax_timespec: NUMBER  */
#line 530 "conf_parser.y"
{
  if ((yyvsp[0].uintmax_number) != 0)
  {
    yyerror("Nonzero durations require a unit");
    YYERROR;
  }

  (yyval.uintmax_number) = 0;
}
#line 3092 "conf_parser.c"
    break;

  case 38: /* time_components: time_components time_component  */
#line 541 "conf_parser.y"
{
  if (!_conf_parser_quantity_add((yyvsp[-1].uintmax_number), (yyvsp[0].uintmax_number), 1U, &(yyval.uintmax_number)))
  {
    yyerror("Duration out of range");
    YYERROR;
  }
}
#line 3104 "conf_parser.c"
    break;

  case 39: /* time_component: NUMBER time_unit  */
#line 550 "conf_parser.y"
{
  if (!_conf_parser_quantity_add(0, (yyvsp[-1].uintmax_number), (yyvsp[0].uintmax_number), &(yyval.uintmax_number)))
  {
    yyerror("Duration out of range");
    YYERROR;
  }
}
#line 3116 "conf_parser.c"
    break;

  case 40: /* time_component: DECIMAL time_unit  */
#line 557 "conf_parser.y"
{
  const enum conf_quantity_status status = _conf_parser_quantity_from_decimal((yyvsp[-1].string), (yyvsp[0].uintmax_number), &(yyval.uintmax_number));
  io_free((yyvsp[-1].string));

  if (status != CONF_QUANTITY_OK)
  {
    yyerror(status == CONF_QUANTITY_INEXACT ? "Duration component must resolve to whole seconds" : "Duration out of range");
    YYERROR;
  }
}
#line 3131 "conf_parser.c"
    break;

  case 41: /* time_unit: SECONDS  */
#line 568 "conf_parser.y"
                   { (yyval.uintmax_number) = UINTMAX_C(1); }
#line 3137 "conf_parser.c"
    break;

  case 42: /* time_unit: MINUTES  */
#line 569 "conf_parser.y"
                   { (yyval.uintmax_number) = UINTMAX_C(60); }
#line 3143 "conf_parser.c"
    break;

  case 43: /* time_unit: HOURS  */
#line 570 "conf_parser.y"
                   { (yyval.uintmax_number) = UINTMAX_C(60) * 60U; }
#line 3149 "conf_parser.c"
    break;

  case 44: /* time_unit: DAYS  */
#line 571 "conf_parser.y"
                   { (yyval.uintmax_number) = UINTMAX_C(60) * 60U * 24U; }
#line 3155 "conf_parser.c"
    break;

  case 45: /* time_unit: WEEKS  */
#line 572 "conf_parser.y"
                   { (yyval.uintmax_number) = UINTMAX_C(60) * 60U * 24U * 7U; }
#line 3161 "conf_parser.c"
    break;

  case 46: /* unsigned_sizespec: NUMBER  */
#line 576 "conf_parser.y"
{
  if ((yyvsp[0].uintmax_number) != 0)
  {
    yyerror("Nonzero sizes require a unit");
    YYERROR;
  }

  (yyval.unsigned_number) = 0;
}
#line 3175 "conf_parser.c"
    break;

  case 47: /* unsigned_sizespec: size_components  */
#line 585 "conf_parser.y"
{
  if ((yyvsp[0].uintmax_number) > UINT_MAX)
  {
    yyerror("Size out of range");
    YYERROR;
  }

  (yyval.unsigned_number) = (unsigned int)(yyvsp[0].uintmax_number);
}
#line 3189 "conf_parser.c"
    break;

  case 49: /* size_components: size_components size_component  */
#line 596 "conf_parser.y"
{
  if (!_conf_parser_quantity_add((yyvsp[-1].uintmax_number), (yyvsp[0].uintmax_number), 1U, &(yyval.uintmax_number)))
  {
    yyerror("Size out of range");
    YYERROR;
  }
}
#line 3201 "conf_parser.c"
    break;

  case 50: /* size_component: NUMBER size_unit  */
#line 605 "conf_parser.y"
{
  if (!_conf_parser_quantity_add(0, (yyvsp[-1].uintmax_number), (yyvsp[0].uintmax_number), &(yyval.uintmax_number)))
  {
    yyerror("Size out of range");
    YYERROR;
  }
}
#line 3213 "conf_parser.c"
    break;

  case 51: /* size_component: DECIMAL size_unit  */
#line 612 "conf_parser.y"
{
  const enum conf_quantity_status status = _conf_parser_quantity_from_decimal((yyvsp[-1].string), (yyvsp[0].uintmax_number), &(yyval.uintmax_number));
  io_free((yyvsp[-1].string));

  if (status != CONF_QUANTITY_OK)
  {
    yyerror(status == CONF_QUANTITY_INEXACT ? "Size component must resolve to whole bytes" : "Size out of range");
    YYERROR;
  }
}
#line 3228 "conf_parser.c"
    break;

  case 52: /* size_unit: BYTES  */
#line 623 "conf_parser.y"
                   { (yyval.uintmax_number) = UINTMAX_C(1); }
#line 3234 "conf_parser.c"
    break;

  case 53: /* size_unit: KBYTES  */
#line 624 "conf_parser.y"
                   { (yyval.uintmax_number) = UINTMAX_C(1000); }
#line 3240 "conf_parser.c"
    break;

  case 54: /* size_unit: KIBYTES  */
#line 625 "conf_parser.y"
                   { (yyval.uintmax_number) = UINTMAX_C(1024); }
#line 3246 "conf_parser.c"
    break;

  case 55: /* size_unit: MBYTES  */
#line 626 "conf_parser.y"
                   { (yyval.uintmax_number) = UINTMAX_C(1000) * 1000U; }
#line 3252 "conf_parser.c"
    break;

  case 56: /* size_unit: MIBYTES  */
#line 627 "conf_parser.y"
                   { (yyval.uintmax_number) = UINTMAX_C(1024) * 1024U; }
#line 3258 "conf_parser.c"
    break;

  case 57: /* size_unit: GBYTES  */
#line 628 "conf_parser.y"
                   { (yyval.uintmax_number) = UINTMAX_C(1000) * 1000U * 1000U; }
#line 3264 "conf_parser.c"
    break;

  case 58: /* size_unit: GIBYTES  */
#line 629 "conf_parser.y"
                   { (yyval.uintmax_number) = UINTMAX_C(1024) * 1024U * 1024U; }
#line 3270 "conf_parser.c"
    break;

  case 59: /* port_number: NUMBER  */
#line 633 "conf_parser.y"
{
  if ((yyvsp[0].uintmax_number) > UINT16_MAX)
  {
    yyerror("Port out of range");
    YYERROR;
  }

  (yyval.unsigned_number) = (unsigned int)(yyvsp[0].uintmax_number);
}
#line 3284 "conf_parser.c"
    break;

  case 60: /* module_base_path_entry: MODULE_BASE_PATH '=' module_string ';'  */
#line 648 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    struct module_error_info error;
    if (module_config_set_base_path(conf_parser_ctx.module_config, (yyvsp[-1].string), &error) != MODULE_SUCCESS)
      conf_report_module_error(error.message);
  }
  io_free((yyvsp[-1].string));
}
#line 3298 "conf_parser.c"
    break;

  case 61: /* loadmodule_entry: LOADMODULE module_string module_attributes ';'  */
#line 663 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    struct module_error_info error;
    if (module_config_add(conf_parser_ctx.module_config, (yyvsp[-2].string), (module_flags_t)(yyvsp[-1].unsigned_number), &error) != MODULE_SUCCESS)
      conf_report_module_error(error.message);
  }
  io_free((yyvsp[-2].string));
}
#line 3312 "conf_parser.c"
    break;

  case 62: /* module_string: QSTRING  */
#line 675 "conf_parser.y"
{
  (yyval.string) = io_strdup((yyvsp[0].string));
}
#line 3320 "conf_parser.c"
    break;

  case 63: /* module_attributes: %empty  */
#line 680 "conf_parser.y"
{
  (yyval.unsigned_number) = 0;
}
#line 3328 "conf_parser.c"
    break;

  case 64: /* module_attributes: ':' module_attributes_items  */
#line 683 "conf_parser.y"
{
  (yyval.unsigned_number) = (yyvsp[0].unsigned_number);
}
#line 3336 "conf_parser.c"
    break;

  case 65: /* module_attributes_items: module_attributes_items ',' module_attributes_item  */
#line 688 "conf_parser.y"
{
  (yyval.unsigned_number) = (yyvsp[-2].unsigned_number) | (yyvsp[0].unsigned_number);
}
#line 3344 "conf_parser.c"
    break;

  case 66: /* module_attributes_items: module_attributes_item  */
#line 691 "conf_parser.y"
{
  (yyval.unsigned_number) = (yyvsp[0].unsigned_number);
}
#line 3352 "conf_parser.c"
    break;

  case 67: /* module_attributes_item: RESIDENT  */
#line 696 "conf_parser.y"
{
  (yyval.unsigned_number) = MODULE_FLAG_NO_DEACTIVATE;
}
#line 3360 "conf_parser.c"
    break;

  case 68: /* module_attributes_item: REQUIRED  */
#line 699 "conf_parser.y"
{
  (yyval.unsigned_number) = MODULE_FLAG_NO_REMOVE;
}
#line 3368 "conf_parser.c"
    break;

  case 85: /* serverinfo_tls_certificate_file: TLS_CERTIFICATE_FILE '=' QSTRING ';'  */
#line 726 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    io_free(ConfigServerInfo.tls_certificate_file);
    ConfigServerInfo.tls_certificate_file = io_strdup(yylval.string);
  }
}
#line 3380 "conf_parser.c"
    break;

  case 86: /* serverinfo_tls_private_key_file: TLS_PRIVATE_KEY_FILE '=' QSTRING ';'  */
#line 735 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    io_free(ConfigServerInfo.tls_private_key_file);
    ConfigServerInfo.tls_private_key_file = io_strdup(yylval.string);
  }
}
#line 3392 "conf_parser.c"
    break;

  case 87: /* serverinfo_name: NAME '=' QSTRING ';'  */
#line 744 "conf_parser.y"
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
#line 3409 "conf_parser.c"
    break;

  case 88: /* serverinfo_sid: IRCD_SID '=' QSTRING ';'  */
#line 758 "conf_parser.y"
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
#line 3426 "conf_parser.c"
    break;

  case 89: /* serverinfo_description: DESCRIPTION '=' QSTRING ';'  */
#line 772 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    io_free(ConfigServerInfo.description);
    ConfigServerInfo.description = io_strdup(yylval.string);
    strlcpy(me.info, ConfigServerInfo.description, sizeof(me.info));
  }
}
#line 3439 "conf_parser.c"
    break;

  case 90: /* serverinfo_network_name: NETWORK_NAME '=' QSTRING ';'  */
#line 782 "conf_parser.y"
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
#line 3456 "conf_parser.c"
    break;

  case 91: /* serverinfo_network_description: NETWORK_DESCRIPTION '=' QSTRING ';'  */
#line 796 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  io_free(ConfigServerInfo.network_description);
  ConfigServerInfo.network_description = io_strdup(yylval.string);
}
#line 3468 "conf_parser.c"
    break;

  case 92: /* serverinfo_autoconnect: AUTOCONNECT '=' TBOOL ';'  */
#line 805 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    ConfigServerInfo.autoconnect = (yyvsp[-1].boolean);
}
#line 3477 "conf_parser.c"
    break;

  case 93: /* serverinfo_max_clients: MAX_CLIENTS '=' uint32_number ';'  */
#line 811 "conf_parser.y"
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
#line 3504 "conf_parser.c"
    break;

  case 94: /* serverinfo_max_nick_length: MAX_NICK_LENGTH '=' size_number ';'  */
#line 835 "conf_parser.y"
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
#line 3530 "conf_parser.c"
    break;

  case 95: /* serverinfo_motd_file: MOTD_FILE '=' QSTRING ';'  */
#line 858 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    io_free(ConfigServerInfo.motd_file);
    ConfigServerInfo.motd_file = io_strdup(yylval.string);
  }
}
#line 3542 "conf_parser.c"
    break;

  case 96: /* serverinfo_hub: HUB '=' TBOOL ';'  */
#line 867 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    ConfigServerInfo.hub = (yyvsp[-1].boolean);
}
#line 3551 "conf_parser.c"
    break;

  case 104: /* admin_name: NAME '=' QSTRING ';'  */
#line 885 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  io_free(ConfigAdminInfo.name);
  ConfigAdminInfo.name = io_strdup(yylval.string);
}
#line 3563 "conf_parser.c"
    break;

  case 105: /* admin_email: EMAIL '=' QSTRING ';'  */
#line 894 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  io_free(ConfigAdminInfo.email);
  ConfigAdminInfo.email = io_strdup(yylval.string);
}
#line 3575 "conf_parser.c"
    break;

  case 106: /* admin_description: DESCRIPTION '=' QSTRING ';'  */
#line 903 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  io_free(ConfigAdminInfo.description);
  ConfigAdminInfo.description = io_strdup(yylval.string);
}
#line 3587 "conf_parser.c"
    break;

  case 107: /* $@1: %empty  */
#line 916 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    reset_block_state();
}
#line 3596 "conf_parser.c"
    break;

  case 108: /* motd_entry: MOTD $@1 '{' motd_items '}' ';'  */
#line 920 "conf_parser.y"
{
  list_node_t *node;

  if (conf_parser_ctx.pass != 2)
    break;

  if (!block_state.file.buf[0])
    break;

  LIST_FOREACH(node, block_state.mask.list.head)
    motd_add(node->data, block_state.file.buf);
}
#line 3613 "conf_parser.c"
    break;

  case 114: /* motd_mask: MASK '=' QSTRING ';'  */
#line 937 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    list_add(io_strdup(yylval.string), list_make_node(), &block_state.mask.list);
}
#line 3622 "conf_parser.c"
    break;

  case 115: /* motd_file: T_FILE '=' QSTRING ';'  */
#line 943 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.file.buf, yylval.string, sizeof(block_state.file.buf));
}
#line 3631 "conf_parser.c"
    break;

  case 116: /* $@2: %empty  */
#line 953 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    reset_block_state();
}
#line 3640 "conf_parser.c"
    break;

  case 117: /* pseudo_entry: T_PSEUDO $@2 '{' pseudo_items '}' ';'  */
#line 957 "conf_parser.y"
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
#line 3674 "conf_parser.c"
    break;

  case 125: /* pseudo_command: T_COMMAND '=' QSTRING ';'  */
#line 991 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.command.buf, yylval.string, sizeof(block_state.command.buf));
}
#line 3683 "conf_parser.c"
    break;

  case 126: /* pseudo_name: NAME '=' QSTRING ';'  */
#line 997 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.name.buf, yylval.string, sizeof(block_state.name.buf));
}
#line 3692 "conf_parser.c"
    break;

  case 127: /* pseudo_prepend: T_PREPEND '=' QSTRING ';'  */
#line 1003 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.prepend.buf, yylval.string, sizeof(block_state.prepend.buf));
}
#line 3701 "conf_parser.c"
    break;

  case 128: /* pseudo_target: T_TARGET '=' QSTRING ';'  */
#line 1009 "conf_parser.y"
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
#line 3723 "conf_parser.c"
    break;

  case 135: /* logging_use_logging: USE_LOGGING '=' TBOOL ';'  */
#line 1038 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    ConfigLog.use_logging = (yyvsp[-1].boolean);
    log_set_enabled(ConfigLog.use_logging);
  }
}
#line 3735 "conf_parser.c"
    break;

  case 136: /* $@3: %empty  */
#line 1047 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    reset_block_state();
}
#line 3744 "conf_parser.c"
    break;

  case 137: /* logging_file_entry: $@3 T_FILE '{' logging_file_items '}' ';'  */
#line 1051 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  if (block_state.type.value && block_state.file.buf[0])
    log_add(block_state.type.value, false, block_state.size.value,
            block_state.file.buf);
}
#line 3757 "conf_parser.c"
    break;

  case 144: /* logging_file_name: NAME '=' QSTRING ';'  */
#line 1067 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  strlcpy(block_state.file.buf, yylval.string, sizeof(block_state.file.buf));
}
#line 3768 "conf_parser.c"
    break;

  case 145: /* logging_file_size: T_SIZE '=' unsigned_sizespec ';'  */
#line 1075 "conf_parser.y"
{
  block_state.size.value = (yyvsp[-1].unsigned_number);
}
#line 3776 "conf_parser.c"
    break;

  case 146: /* logging_file_size: T_SIZE '=' T_UNLIMITED ';'  */
#line 1078 "conf_parser.y"
{
  block_state.size.value = 0;
}
#line 3784 "conf_parser.c"
    break;

  case 147: /* $@4: %empty  */
#line 1083 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.type.value = 0;
}
#line 3793 "conf_parser.c"
    break;

  case 149: /* logging_file_type_item: USER  */
#line 1089 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.type.value = LOG_TYPE_USER;
}
#line 3802 "conf_parser.c"
    break;

  case 150: /* logging_file_type_item: OPERATOR  */
#line 1093 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.type.value = LOG_TYPE_OPER;
}
#line 3811 "conf_parser.c"
    break;

  case 151: /* logging_file_type_item: XLINE  */
#line 1097 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.type.value = LOG_TYPE_XLINE;
}
#line 3820 "conf_parser.c"
    break;

  case 152: /* logging_file_type_item: RESV  */
#line 1101 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.type.value = LOG_TYPE_RESV;
}
#line 3829 "conf_parser.c"
    break;

  case 153: /* logging_file_type_item: T_DLINE  */
#line 1105 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.type.value = LOG_TYPE_DLINE;
}
#line 3838 "conf_parser.c"
    break;

  case 154: /* logging_file_type_item: KLINE  */
#line 1109 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.type.value = LOG_TYPE_KLINE;
}
#line 3847 "conf_parser.c"
    break;

  case 155: /* logging_file_type_item: KILL  */
#line 1113 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.type.value = LOG_TYPE_KILL;
}
#line 3856 "conf_parser.c"
    break;

  case 156: /* logging_file_type_item: T_DEBUG  */
#line 1117 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.type.value = LOG_TYPE_DEBUG;
}
#line 3865 "conf_parser.c"
    break;

  case 157: /* $@5: %empty  */
#line 1127 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  reset_block_state();
  block_state.flags.value |= OPER_CONF_FLAG_ENCRYPTED_PASSWORD;
}
#line 3877 "conf_parser.c"
    break;

  case 158: /* oper_entry: OPERATOR $@5 '{' oper_items '}' ';'  */
#line 1134 "conf_parser.y"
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
#line 3935 "conf_parser.c"
    break;

  case 172: /* oper_name: NAME '=' QSTRING ';'  */
#line 1202 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.name.buf, yylval.string, sizeof(block_state.name.buf));
}
#line 3944 "conf_parser.c"
    break;

  case 173: /* oper_user: USER '=' QSTRING ';'  */
#line 1208 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    list_add(io_strdup(yylval.string), list_make_node(), &block_state.mask.list);
}
#line 3953 "conf_parser.c"
    break;

  case 174: /* oper_password: PASSWORD '=' QSTRING ';'  */
#line 1214 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.rpass.buf, yylval.string, sizeof(block_state.rpass.buf));
}
#line 3962 "conf_parser.c"
    break;

  case 175: /* oper_whois: WHOIS '=' QSTRING ';'  */
#line 1220 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.whois.buf, yylval.string, sizeof(block_state.whois.buf));
}
#line 3971 "conf_parser.c"
    break;

  case 176: /* oper_encrypted: ENCRYPTED '=' TBOOL ';'  */
#line 1226 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  if ((yyvsp[-1].boolean))
    block_state.flags.value |= OPER_CONF_FLAG_ENCRYPTED_PASSWORD;
  else
    block_state.flags.value &= ~OPER_CONF_FLAG_ENCRYPTED_PASSWORD;
}
#line 3985 "conf_parser.c"
    break;

  case 177: /* oper_tls_certificate_fingerprint: TLS_CERTIFICATE_FINGERPRINT '=' QSTRING ';'  */
#line 1237 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.cert.buf, yylval.string, sizeof(block_state.cert.buf));
}
#line 3994 "conf_parser.c"
    break;

  case 178: /* oper_tls_connection_required: TLS_CONNECTION_REQUIRED '=' TBOOL ';'  */
#line 1243 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  if ((yyvsp[-1].boolean))
    block_state.flags.value |= OPER_CONF_FLAG_REQUIRE_TLS;
  else
    block_state.flags.value &= ~OPER_CONF_FLAG_REQUIRE_TLS;
}
#line 4008 "conf_parser.c"
    break;

  case 179: /* oper_class: CLASS '=' QSTRING ';'  */
#line 1254 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.klass.buf, yylval.string, sizeof(block_state.klass.buf));
}
#line 4017 "conf_parser.c"
    break;

  case 180: /* oper_umodes: T_UMODES '=' QSTRING ';'  */
#line 1260 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.modes.buf, yylval.string, sizeof(block_state.modes.buf));
}
#line 4026 "conf_parser.c"
    break;

  case 181: /* $@6: %empty  */
#line 1266 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value = 0;
}
#line 4035 "conf_parser.c"
    break;

  case 185: /* oper_flags_item: KILL ':' REMOTE  */
#line 1273 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_KILL_REMOTE;
}
#line 4044 "conf_parser.c"
    break;

  case 186: /* oper_flags_item: KILL  */
#line 1277 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_KILL;
}
#line 4053 "conf_parser.c"
    break;

  case 187: /* oper_flags_item: CONNECT ':' REMOTE  */
#line 1281 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_CONNECT_REMOTE;
}
#line 4062 "conf_parser.c"
    break;

  case 188: /* oper_flags_item: CONNECT  */
#line 1285 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_CONNECT;
}
#line 4071 "conf_parser.c"
    break;

  case 189: /* oper_flags_item: SQUIT ':' REMOTE  */
#line 1289 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_SQUIT_REMOTE;
}
#line 4080 "conf_parser.c"
    break;

  case 190: /* oper_flags_item: SQUIT  */
#line 1293 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_SQUIT;
}
#line 4089 "conf_parser.c"
    break;

  case 191: /* oper_flags_item: KLINE  */
#line 1297 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_KLINE;
}
#line 4098 "conf_parser.c"
    break;

  case 192: /* oper_flags_item: UNKLINE  */
#line 1301 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_UNKLINE;
}
#line 4107 "conf_parser.c"
    break;

  case 193: /* oper_flags_item: T_DLINE  */
#line 1305 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_DLINE;
}
#line 4116 "conf_parser.c"
    break;

  case 194: /* oper_flags_item: T_UNDLINE  */
#line 1309 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_UNDLINE;
}
#line 4125 "conf_parser.c"
    break;

  case 195: /* oper_flags_item: XLINE  */
#line 1313 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_XLINE;
}
#line 4134 "conf_parser.c"
    break;

  case 196: /* oper_flags_item: T_UNXLINE  */
#line 1317 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_UNXLINE;
}
#line 4143 "conf_parser.c"
    break;

  case 197: /* oper_flags_item: DIE  */
#line 1321 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_DIE;
}
#line 4152 "conf_parser.c"
    break;

  case 198: /* oper_flags_item: T_RESTART  */
#line 1325 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_RESTART;
}
#line 4161 "conf_parser.c"
    break;

  case 199: /* oper_flags_item: REHASH ':' REMOTE  */
#line 1329 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_REHASH_REMOTE;
}
#line 4170 "conf_parser.c"
    break;

  case 200: /* oper_flags_item: REHASH  */
#line 1333 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_REHASH;
}
#line 4179 "conf_parser.c"
    break;

  case 201: /* oper_flags_item: ADMIN  */
#line 1337 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_ADMIN;
}
#line 4188 "conf_parser.c"
    break;

  case 202: /* oper_flags_item: T_GLOBOPS  */
#line 1341 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_GLOBOPS;
}
#line 4197 "conf_parser.c"
    break;

  case 203: /* oper_flags_item: T_LOCOPS  */
#line 1345 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_LOCOPS;
}
#line 4206 "conf_parser.c"
    break;

  case 204: /* oper_flags_item: REMOTEBAN  */
#line 1349 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_REMOTEBAN;
}
#line 4215 "conf_parser.c"
    break;

  case 205: /* oper_flags_item: MODULE  */
#line 1353 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_MODULE;
}
#line 4224 "conf_parser.c"
    break;

  case 206: /* oper_flags_item: NICK ':' RESV  */
#line 1357 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_NICK_RESV;
}
#line 4233 "conf_parser.c"
    break;

  case 207: /* oper_flags_item: JOIN ':' RESV  */
#line 1361 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_JOIN_RESV;
}
#line 4242 "conf_parser.c"
    break;

  case 208: /* oper_flags_item: RESV  */
#line 1365 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_RESV;
}
#line 4251 "conf_parser.c"
    break;

  case 209: /* oper_flags_item: T_UNRESV  */
#line 1369 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_UNRESV;
}
#line 4260 "conf_parser.c"
    break;

  case 210: /* oper_flags_item: CLOSE  */
#line 1373 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_CLOSE;
}
#line 4269 "conf_parser.c"
    break;

  case 211: /* oper_flags_item: MESSAGE ':' MASS  */
#line 1377 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_MESSAGE_MASS;
}
#line 4278 "conf_parser.c"
    break;

  case 212: /* oper_flags_item: BYPASS ':' INPUT_FLOOD  */
#line 1381 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_BYPASS_INPUT_FLOOD;
}
#line 4287 "conf_parser.c"
    break;

  case 213: /* $@7: %empty  */
#line 1391 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 1)
    break;

  reset_block_state();

  block_state.ping_freq.value = CLASS_DEFAULT_PING_FREQ;
  block_state.max_sendq.value = CLASS_DEFAULT_MAX_SENDQ;
  block_state.max_recvq.value = CLASS_DEFAULT_MAX_RECVQ;
}
#line 4302 "conf_parser.c"
    break;

  case 214: /* class_entry: CLASS $@7 '{' class_items '}' ';'  */
#line 1401 "conf_parser.y"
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
#line 4338 "conf_parser.c"
    break;

  case 229: /* class_name: NAME '=' QSTRING ';'  */
#line 1448 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    strlcpy(block_state.klass.buf, yylval.string, sizeof(block_state.klass.buf));
}
#line 4347 "conf_parser.c"
    break;

  case 230: /* class_ping_time: PING_TIME '=' unsigned_timespec ';'  */
#line 1454 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    block_state.ping_freq.value = (yyvsp[-1].unsigned_number);
}
#line 4356 "conf_parser.c"
    break;

  case 231: /* class_number_per_ip_local: NUMBER_PER_IP_LOCAL '=' unsigned_number ';'  */
#line 1460 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    block_state.max_perip_local.value = (yyvsp[-1].unsigned_number);
}
#line 4365 "conf_parser.c"
    break;

  case 232: /* class_number_per_ip_global: NUMBER_PER_IP_GLOBAL '=' unsigned_number ';'  */
#line 1466 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    block_state.max_perip_global.value = (yyvsp[-1].unsigned_number);
}
#line 4374 "conf_parser.c"
    break;

  case 233: /* class_max_channels: MAX_CHANNELS '=' unsigned_number ';'  */
#line 1472 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    block_state.max_channels.value = (yyvsp[-1].unsigned_number);
}
#line 4383 "conf_parser.c"
    break;

  case 234: /* class_max_number: MAX_NUMBER '=' unsigned_number ';'  */
#line 1478 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    block_state.max_total.value = (yyvsp[-1].unsigned_number);
}
#line 4392 "conf_parser.c"
    break;

  case 235: /* class_sendq: SENDQ '=' unsigned_sizespec ';'  */
#line 1484 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    block_state.max_sendq.value = (yyvsp[-1].unsigned_number);
}
#line 4401 "conf_parser.c"
    break;

  case 236: /* class_recvq: T_RECVQ '=' unsigned_sizespec ';'  */
#line 1490 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    if ((yyvsp[-1].unsigned_number) >= CLIENT_FLOOD_MIN)
      block_state.max_recvq.value = (yyvsp[-1].unsigned_number);
}
#line 4411 "conf_parser.c"
    break;

  case 237: /* class_cidr_bitlen_ipv4: CIDR_BITLEN_IPV4 '=' unsigned_number ';'  */
#line 1497 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    block_state.cidr_bitlen_ipv4.value = (yyvsp[-1].unsigned_number) > 32 ? 32 : (yyvsp[-1].unsigned_number);
}
#line 4420 "conf_parser.c"
    break;

  case 238: /* class_cidr_bitlen_ipv6: CIDR_BITLEN_IPV6 '=' unsigned_number ';'  */
#line 1503 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    block_state.cidr_bitlen_ipv6.value = (yyvsp[-1].unsigned_number) > 128 ? 128 : (yyvsp[-1].unsigned_number);
}
#line 4429 "conf_parser.c"
    break;

  case 239: /* class_number_per_cidr: NUMBER_PER_CIDR '=' unsigned_number ';'  */
#line 1509 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    block_state.number_per_cidr.value = (yyvsp[-1].unsigned_number);
}
#line 4438 "conf_parser.c"
    break;

  case 240: /* $@8: %empty  */
#line 1518 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    reset_block_state();
}
#line 4447 "conf_parser.c"
    break;

  case 242: /* $@9: %empty  */
#line 1524 "conf_parser.y"
{
  block_state.flags.value = 0;
}
#line 4455 "conf_parser.c"
    break;

  case 246: /* listen_flags_item: T_TLS  */
#line 1530 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= LISTENER_TLS;
}
#line 4464 "conf_parser.c"
    break;

  case 247: /* listen_flags_item: T_SERVER  */
#line 1534 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
   block_state.flags.value |= LISTENER_SERVER;
}
#line 4473 "conf_parser.c"
    break;

  case 248: /* listen_flags_item: CLIENT  */
#line 1538 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
   block_state.flags.value |= LISTENER_CLIENT;
}
#line 4482 "conf_parser.c"
    break;

  case 249: /* listen_flags_item: DEFER  */
#line 1542 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
   block_state.flags.value |= LISTENER_DEFER;
}
#line 4491 "conf_parser.c"
    break;

  case 257: /* $@10: %empty  */
#line 1550 "conf_parser.y"
                                 { reset_block_state(); }
#line 4497 "conf_parser.c"
    break;

  case 261: /* port_item: port_number  */
#line 1555 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    _conf_parser_add_listeners((uint16_t)(yyvsp[0].unsigned_number), (uint16_t)(yyvsp[0].unsigned_number), block_state.addr.buf, block_state.flags.value);
}
#line 4506 "conf_parser.c"
    break;

  case 262: /* port_item: port_number TWODOTS port_number  */
#line 1559 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    _conf_parser_add_listeners((uint16_t)(yyvsp[-2].unsigned_number), (uint16_t)(yyvsp[0].unsigned_number), block_state.addr.buf, block_state.flags.value);
}
#line 4515 "conf_parser.c"
    break;

  case 263: /* listen_address: IP '=' QSTRING ';'  */
#line 1565 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.addr.buf, yylval.string, sizeof(block_state.addr.buf));
}
#line 4524 "conf_parser.c"
    break;

  case 264: /* listen_host: HOST '=' QSTRING ';'  */
#line 1571 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.addr.buf, yylval.string, sizeof(block_state.addr.buf));
}
#line 4533 "conf_parser.c"
    break;

  case 265: /* $@11: %empty  */
#line 1581 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    reset_block_state();
}
#line 4542 "conf_parser.c"
    break;

  case 266: /* auth_entry: IRCD_AUTH $@11 '{' auth_items '}' ';'  */
#line 1585 "conf_parser.y"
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
#line 4597 "conf_parser.c"
    break;

  case 276: /* auth_user: USER '=' QSTRING ';'  */
#line 1646 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    list_add(io_strdup(yylval.string), list_make_node(), &block_state.mask.list);
}
#line 4606 "conf_parser.c"
    break;

  case 277: /* auth_passwd: PASSWORD '=' QSTRING ';'  */
#line 1652 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.rpass.buf, yylval.string, sizeof(block_state.rpass.buf));
}
#line 4615 "conf_parser.c"
    break;

  case 278: /* auth_class: CLASS '=' QSTRING ';'  */
#line 1658 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.klass.buf, yylval.string, sizeof(block_state.klass.buf));
}
#line 4624 "conf_parser.c"
    break;

  case 279: /* auth_encrypted: ENCRYPTED '=' TBOOL ';'  */
#line 1664 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    if ((yyvsp[-1].boolean))
      block_state.flags.value |= CONF_AUTH_FLAG_ENCRYPTED_PASSWORD;
    else
      block_state.flags.value &= ~CONF_AUTH_FLAG_ENCRYPTED_PASSWORD;
  }
}
#line 4638 "conf_parser.c"
    break;

  case 280: /* $@12: %empty  */
#line 1675 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value &= CONF_AUTH_FLAG_ENCRYPTED_PASSWORD;
}
#line 4647 "conf_parser.c"
    break;

  case 284: /* auth_flags_item: EXCEED_LIMIT  */
#line 1683 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CONF_AUTH_FLAG_EXEMPT_LIMITS;
}
#line 4656 "conf_parser.c"
    break;

  case 285: /* auth_flags_item: KLINE_EXEMPT  */
#line 1687 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CONF_AUTH_FLAG_EXEMPT_KLINE;
}
#line 4665 "conf_parser.c"
    break;

  case 286: /* auth_flags_item: XLINE_EXEMPT  */
#line 1691 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CONF_AUTH_FLAG_EXEMPT_XLINE;
}
#line 4674 "conf_parser.c"
    break;

  case 287: /* auth_flags_item: NEED_IDENT  */
#line 1695 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CONF_AUTH_FLAG_REQUIRE_IDENT;
}
#line 4683 "conf_parser.c"
    break;

  case 288: /* auth_flags_item: CAN_FLOOD  */
#line 1699 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CONF_AUTH_FLAG_CAN_FLOOD;
}
#line 4692 "conf_parser.c"
    break;

  case 289: /* auth_flags_item: NO_TILDE  */
#line 1703 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CONF_AUTH_FLAG_NO_TILDE;
}
#line 4701 "conf_parser.c"
    break;

  case 290: /* auth_flags_item: RESV_EXEMPT  */
#line 1707 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CONF_AUTH_FLAG_EXEMPT_RESV;
}
#line 4710 "conf_parser.c"
    break;

  case 291: /* auth_flags_item: T_WEBIRC  */
#line 1711 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CONF_AUTH_FLAG_WEBIRC;
}
#line 4719 "conf_parser.c"
    break;

  case 292: /* auth_flags_item: NEED_PASSWORD  */
#line 1715 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CONF_AUTH_FLAG_REJECT_PASSWORD_MISMATCH;
}
#line 4728 "conf_parser.c"
    break;

  case 293: /* auth_spoof: SPOOF '=' QSTRING ';'  */
#line 1721 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  if (hostname_is_valid(yylval.string))
    strlcpy(block_state.name.buf, yylval.string, sizeof(block_state.name.buf));
  else
    conf_report_warning("Invalid auth::spoof; ignoring value");
}
#line 4742 "conf_parser.c"
    break;

  case 294: /* $@13: %empty  */
#line 1735 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  reset_block_state();
  strlcpy(block_state.rpass.buf, IRCD_DEFAULT_REASON, sizeof(block_state.rpass.buf));
}
#line 4754 "conf_parser.c"
    break;

  case 295: /* resv_entry: RESV $@13 '{' resv_items '}' ';'  */
#line 1742 "conf_parser.y"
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
#line 4773 "conf_parser.c"
    break;

  case 302: /* resv_mask: MASK '=' QSTRING ';'  */
#line 1761 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.name.buf, yylval.string, sizeof(block_state.name.buf));
}
#line 4782 "conf_parser.c"
    break;

  case 303: /* resv_reason: REASON '=' QSTRING ';'  */
#line 1767 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.rpass.buf, yylval.string, sizeof(block_state.rpass.buf));
}
#line 4791 "conf_parser.c"
    break;

  case 304: /* resv_exempt: EXEMPT '=' QSTRING ';'  */
#line 1773 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    list_add(io_strdup(yylval.string), list_make_node(), &block_state.mask.list);
}
#line 4800 "conf_parser.c"
    break;

  case 310: /* service_name: NAME '=' QSTRING ';'  */
#line 1788 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  if (server_is_valid_name(yylval.string))
  {
    struct ServiceItem *service = service_make();
    service->name = io_strdup(yylval.string);
  }
}
#line 4815 "conf_parser.c"
    break;

  case 311: /* $@14: %empty  */
#line 1804 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  reset_block_state();

  strlcpy(block_state.name.buf, "*", sizeof(block_state.name.buf));
  strlcpy(block_state.user.buf, "*", sizeof(block_state.user.buf));
  strlcpy(block_state.host.buf, "*", sizeof(block_state.host.buf));
  block_state.flags.value = SHARED_ALL;
}
#line 4831 "conf_parser.c"
    break;

  case 312: /* shared_entry: T_SHARED $@14 '{' shared_items '}' ';'  */
#line 1815 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  struct SharedItem *shared = shared_make();
  shared->type = block_state.flags.value;
  shared->server = io_strdup(block_state.name.buf);
  shared->user = io_strdup(block_state.user.buf);
  shared->host = io_strdup(block_state.host.buf);
}
#line 4846 "conf_parser.c"
    break;

  case 319: /* shared_name: NAME '=' QSTRING ';'  */
#line 1830 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.name.buf, yylval.string, sizeof(block_state.name.buf));
}
#line 4855 "conf_parser.c"
    break;

  case 320: /* shared_user: USER '=' QSTRING ';'  */
#line 1836 "conf_parser.y"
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
#line 4877 "conf_parser.c"
    break;

  case 321: /* $@15: %empty  */
#line 1855 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value = 0;
}
#line 4886 "conf_parser.c"
    break;

  case 325: /* shared_type_item: KLINE  */
#line 1862 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= SHARED_KLINE;
}
#line 4895 "conf_parser.c"
    break;

  case 326: /* shared_type_item: UNKLINE  */
#line 1866 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= SHARED_UNKLINE;
}
#line 4904 "conf_parser.c"
    break;

  case 327: /* shared_type_item: T_DLINE  */
#line 1870 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= SHARED_DLINE;
}
#line 4913 "conf_parser.c"
    break;

  case 328: /* shared_type_item: T_UNDLINE  */
#line 1874 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= SHARED_UNDLINE;
}
#line 4922 "conf_parser.c"
    break;

  case 329: /* shared_type_item: XLINE  */
#line 1878 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= SHARED_XLINE;
}
#line 4931 "conf_parser.c"
    break;

  case 330: /* shared_type_item: T_UNXLINE  */
#line 1882 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= SHARED_UNXLINE;
}
#line 4940 "conf_parser.c"
    break;

  case 331: /* shared_type_item: REHASH  */
#line 1886 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= SHARED_REHASH;
}
#line 4949 "conf_parser.c"
    break;

  case 332: /* shared_type_item: RESV  */
#line 1890 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= SHARED_RESV;
}
#line 4958 "conf_parser.c"
    break;

  case 333: /* shared_type_item: T_UNRESV  */
#line 1894 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= SHARED_UNRESV;
}
#line 4967 "conf_parser.c"
    break;

  case 334: /* shared_type_item: T_LOCOPS  */
#line 1898 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= SHARED_LOCOPS;
}
#line 4976 "conf_parser.c"
    break;

  case 335: /* shared_type_item: T_ALL  */
#line 1902 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value = SHARED_ALL;
}
#line 4985 "conf_parser.c"
    break;

  case 336: /* $@16: %empty  */
#line 1912 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  reset_block_state();

  strlcpy(block_state.name.buf, "*", sizeof(block_state.name.buf));
  block_state.flags.value = CLUSTER_ALL;
}
#line 4999 "conf_parser.c"
    break;

  case 337: /* cluster_entry: T_CLUSTER $@16 '{' cluster_items '}' ';'  */
#line 1921 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  struct ClusterItem *cluster = cluster_make();
  cluster->type = block_state.flags.value;
  cluster->server = io_strdup(block_state.name.buf);
}
#line 5012 "conf_parser.c"
    break;

  case 343: /* cluster_name: NAME '=' QSTRING ';'  */
#line 1934 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.name.buf, yylval.string, sizeof(block_state.name.buf));
}
#line 5021 "conf_parser.c"
    break;

  case 344: /* $@17: %empty  */
#line 1940 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value = 0;
}
#line 5030 "conf_parser.c"
    break;

  case 348: /* cluster_type_item: KLINE  */
#line 1947 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CLUSTER_KLINE;
}
#line 5039 "conf_parser.c"
    break;

  case 349: /* cluster_type_item: UNKLINE  */
#line 1951 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CLUSTER_UNKLINE;
}
#line 5048 "conf_parser.c"
    break;

  case 350: /* cluster_type_item: T_DLINE  */
#line 1955 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CLUSTER_DLINE;
}
#line 5057 "conf_parser.c"
    break;

  case 351: /* cluster_type_item: T_UNDLINE  */
#line 1959 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CLUSTER_UNDLINE;
}
#line 5066 "conf_parser.c"
    break;

  case 352: /* cluster_type_item: XLINE  */
#line 1963 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CLUSTER_XLINE;
}
#line 5075 "conf_parser.c"
    break;

  case 353: /* cluster_type_item: T_UNXLINE  */
#line 1967 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CLUSTER_UNXLINE;
}
#line 5084 "conf_parser.c"
    break;

  case 354: /* cluster_type_item: RESV  */
#line 1971 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CLUSTER_RESV;
}
#line 5093 "conf_parser.c"
    break;

  case 355: /* cluster_type_item: T_UNRESV  */
#line 1975 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CLUSTER_UNRESV;
}
#line 5102 "conf_parser.c"
    break;

  case 356: /* cluster_type_item: T_LOCOPS  */
#line 1979 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CLUSTER_LOCOPS;
}
#line 5111 "conf_parser.c"
    break;

  case 357: /* cluster_type_item: T_ALL  */
#line 1983 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value = CLUSTER_ALL;
}
#line 5120 "conf_parser.c"
    break;

  case 358: /* $@18: %empty  */
#line 1993 "conf_parser.y"
{

  if (conf_parser_ctx.pass != 2)
    break;

  reset_block_state();
  block_state.aftype.value = AF_INET;
  block_state.timeout.value = CONNECT_DEFAULT_TIMEOUT_SEC;
  block_state.retry_delay_sec.value = CONNECT_DEFAULT_RETRY_DELAY_SEC;
}
#line 5135 "conf_parser.c"
    break;

  case 359: /* connect_entry: CONNECT $@18 '{' connect_items '}' ';'  */
#line 2003 "conf_parser.y"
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
#line 5184 "conf_parser.c"
    break;

  case 378: /* connect_name: NAME '=' QSTRING ';'  */
#line 2067 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.name.buf, yylval.string, sizeof(block_state.name.buf));
}
#line 5193 "conf_parser.c"
    break;

  case 379: /* connect_host: HOST '=' QSTRING ';'  */
#line 2073 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.host.buf, yylval.string, sizeof(block_state.host.buf));
}
#line 5202 "conf_parser.c"
    break;

  case 380: /* connect_timeout: TIMEOUT '=' unsigned_timespec ';'  */
#line 2079 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.timeout.value = (yyvsp[-1].unsigned_number);
}
#line 5211 "conf_parser.c"
    break;

  case 381: /* connect_retry_delay: RETRY_DELAY '=' unsigned_timespec ';'  */
#line 2085 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.retry_delay_sec.value = (yyvsp[-1].unsigned_number);
}
#line 5220 "conf_parser.c"
    break;

  case 382: /* connect_bind: T_BIND '=' QSTRING ';'  */
#line 2091 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.bind.buf, yylval.string, sizeof(block_state.bind.buf));
}
#line 5229 "conf_parser.c"
    break;

  case 383: /* connect_send_password: SEND_PASSWORD '=' QSTRING ';'  */
#line 2097 "conf_parser.y"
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
#line 5245 "conf_parser.c"
    break;

  case 384: /* connect_accept_password: ACCEPT_PASSWORD '=' QSTRING ';'  */
#line 2110 "conf_parser.y"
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
#line 5261 "conf_parser.c"
    break;

  case 385: /* connect_tls_certificate_fingerprint: TLS_CERTIFICATE_FINGERPRINT '=' QSTRING ';'  */
#line 2123 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.cert.buf, yylval.string, sizeof(block_state.cert.buf));
}
#line 5270 "conf_parser.c"
    break;

  case 386: /* connect_port: PORT '=' port_number ';'  */
#line 2129 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value = (yyvsp[-1].unsigned_number);
}
#line 5279 "conf_parser.c"
    break;

  case 387: /* connect_aftype: AFTYPE '=' T_IPV4 ';'  */
#line 2135 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.aftype.value = AF_INET;
}
#line 5288 "conf_parser.c"
    break;

  case 388: /* connect_aftype: AFTYPE '=' T_IPV6 ';'  */
#line 2139 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.aftype.value = AF_INET6;
}
#line 5297 "conf_parser.c"
    break;

  case 389: /* $@19: %empty  */
#line 2145 "conf_parser.y"
{
  block_state.flags.value &= CONNECT_FLAG_ENCRYPTED_PASSWORD;
}
#line 5305 "conf_parser.c"
    break;

  case 393: /* connect_flags_item: AUTOCONN  */
#line 2151 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CONNECT_FLAG_ALLOW_AUTO_CONN;
}
#line 5314 "conf_parser.c"
    break;

  case 394: /* connect_flags_item: T_TLS  */
#line 2155 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CONNECT_FLAG_USE_TLS;
}
#line 5323 "conf_parser.c"
    break;

  case 395: /* connect_encrypted: ENCRYPTED '=' TBOOL ';'  */
#line 2161 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    if ((yyvsp[-1].boolean))
      block_state.flags.value |= CONNECT_FLAG_ENCRYPTED_PASSWORD;
    else
      block_state.flags.value &= ~CONNECT_FLAG_ENCRYPTED_PASSWORD;
  }
}
#line 5337 "conf_parser.c"
    break;

  case 396: /* connect_hub_mask: HUB_MASK '=' QSTRING ';'  */
#line 2172 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    list_add(io_strdup(yylval.string), list_make_node(), &block_state.hub.list);
}
#line 5346 "conf_parser.c"
    break;

  case 397: /* connect_leaf_mask: LEAF_MASK '=' QSTRING ';'  */
#line 2178 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    list_add(io_strdup(yylval.string), list_make_node(), &block_state.leaf.list);
}
#line 5355 "conf_parser.c"
    break;

  case 398: /* connect_class: CLASS '=' QSTRING ';'  */
#line 2184 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.klass.buf, yylval.string, sizeof(block_state.klass.buf));
}
#line 5364 "conf_parser.c"
    break;

  case 399: /* $@20: %empty  */
#line 2194 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    reset_block_state();
}
#line 5373 "conf_parser.c"
    break;

  case 400: /* kill_entry: KILL $@20 '{' kill_items '}' ';'  */
#line 2198 "conf_parser.y"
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
#line 5397 "conf_parser.c"
    break;

  case 406: /* kill_user: USER '=' QSTRING ';'  */
#line 2222 "conf_parser.y"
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
#line 5420 "conf_parser.c"
    break;

  case 407: /* kill_reason: REASON '=' QSTRING ';'  */
#line 2242 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.rpass.buf, yylval.string, sizeof(block_state.rpass.buf));
}
#line 5429 "conf_parser.c"
    break;

  case 408: /* $@21: %empty  */
#line 2252 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    reset_block_state();
}
#line 5438 "conf_parser.c"
    break;

  case 409: /* deny_entry: DENY $@21 '{' deny_items '}' ';'  */
#line 2256 "conf_parser.y"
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
#line 5460 "conf_parser.c"
    break;

  case 415: /* deny_ip: IP '=' QSTRING ';'  */
#line 2278 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.addr.buf, yylval.string, sizeof(block_state.addr.buf));
}
#line 5469 "conf_parser.c"
    break;

  case 416: /* deny_reason: REASON '=' QSTRING ';'  */
#line 2284 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.rpass.buf, yylval.string, sizeof(block_state.rpass.buf));
}
#line 5478 "conf_parser.c"
    break;

  case 422: /* exempt_ip: IP '=' QSTRING ';'  */
#line 2299 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  if (conf_exempt_add(yylval.string) == NULL)
    conf_report_error("Unable to add D-line exemption");
}
#line 5490 "conf_parser.c"
    break;

  case 423: /* $@22: %empty  */
#line 2312 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    reset_block_state();
}
#line 5499 "conf_parser.c"
    break;

  case 424: /* gecos_entry: GECOS $@22 '{' gecos_items '}' ';'  */
#line 2316 "conf_parser.y"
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
#line 5517 "conf_parser.c"
    break;

  case 430: /* gecos_name: NAME '=' QSTRING ';'  */
#line 2334 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.name.buf, yylval.string, sizeof(block_state.name.buf));
}
#line 5526 "conf_parser.c"
    break;

  case 431: /* gecos_reason: REASON '=' QSTRING ';'  */
#line 2340 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.rpass.buf, yylval.string, sizeof(block_state.rpass.buf));
}
#line 5535 "conf_parser.c"
    break;

  case 475: /* general_away_count: AWAY_COUNT '=' unsigned_number ';'  */
#line 2395 "conf_parser.y"
{
  ConfigGeneral.away_count = (yyvsp[-1].unsigned_number);
}
#line 5543 "conf_parser.c"
    break;

  case 476: /* general_away_time: AWAY_TIME '=' uintmax_timespec ';'  */
#line 2400 "conf_parser.y"
{
  ConfigGeneral.away_time = (yyvsp[-1].uintmax_number);
}
#line 5551 "conf_parser.c"
    break;

  case 477: /* general_max_monitor: MAX_MONITOR '=' unsigned_number ';'  */
#line 2405 "conf_parser.y"
{
  ConfigGeneral.max_monitor = (yyvsp[-1].unsigned_number);
}
#line 5559 "conf_parser.c"
    break;

  case 478: /* general_whowas_history_length: WHOWAS_HISTORY_LENGTH '=' unsigned_number ';'  */
#line 2410 "conf_parser.y"
{
  ConfigGeneral.whowas_history_length = (yyvsp[-1].unsigned_number);
}
#line 5567 "conf_parser.c"
    break;

  case 479: /* general_dline_min_cidr: DLINE_MIN_CIDR '=' unsigned_number ';'  */
#line 2415 "conf_parser.y"
{
  ConfigGeneral.dline_min_cidr = (yyvsp[-1].unsigned_number);
}
#line 5575 "conf_parser.c"
    break;

  case 480: /* general_dline_min_cidr6: DLINE_MIN_CIDR6 '=' unsigned_number ';'  */
#line 2420 "conf_parser.y"
{
  ConfigGeneral.dline_min_cidr6 = (yyvsp[-1].unsigned_number);
}
#line 5583 "conf_parser.c"
    break;

  case 481: /* general_kline_min_cidr: KLINE_MIN_CIDR '=' unsigned_number ';'  */
#line 2425 "conf_parser.y"
{
  ConfigGeneral.kline_min_cidr = (yyvsp[-1].unsigned_number);
}
#line 5591 "conf_parser.c"
    break;

  case 482: /* general_kline_min_cidr6: KLINE_MIN_CIDR6 '=' unsigned_number ';'  */
#line 2430 "conf_parser.y"
{
  ConfigGeneral.kline_min_cidr6 = (yyvsp[-1].unsigned_number);
}
#line 5599 "conf_parser.c"
    break;

  case 483: /* general_kill_chase_time_limit: KILL_CHASE_TIME_LIMIT '=' uintmax_timespec ';'  */
#line 2435 "conf_parser.y"
{
  ConfigGeneral.kill_chase_time_limit = (yyvsp[-1].uintmax_number);
}
#line 5607 "conf_parser.c"
    break;

  case 484: /* general_max_nick_time: MAX_NICK_TIME '=' uintmax_timespec ';'  */
#line 2440 "conf_parser.y"
{
  ConfigGeneral.max_nick_time = (yyvsp[-1].uintmax_number);
}
#line 5615 "conf_parser.c"
    break;

  case 485: /* general_max_nick_changes: MAX_NICK_CHANGES '=' unsigned_number ';'  */
#line 2445 "conf_parser.y"
{
  ConfigGeneral.max_nick_changes = (yyvsp[-1].unsigned_number);
}
#line 5623 "conf_parser.c"
    break;

  case 486: /* general_max_accept: MAX_ACCEPT '=' unsigned_number ';'  */
#line 2450 "conf_parser.y"
{
  ConfigGeneral.max_accept = (yyvsp[-1].unsigned_number);
}
#line 5631 "conf_parser.c"
    break;

  case 487: /* general_max_away_length: MAX_AWAY_LENGTH '=' size_number ';'  */
#line 2455 "conf_parser.y"
{
  if ((yyvsp[-1].size_number) < 1 || (yyvsp[-1].size_number) > AWAYLEN)
    ConfigGeneral.max_away_length = AWAYLEN;
  else
    ConfigGeneral.max_away_length = (yyvsp[-1].size_number);
}
#line 5642 "conf_parser.c"
    break;

  case 488: /* general_anti_spam_exit_message_time: ANTI_SPAM_EXIT_MESSAGE_TIME '=' uintmax_timespec ';'  */
#line 2463 "conf_parser.y"
{
  ConfigGeneral.anti_spam_exit_message_time = (yyvsp[-1].uintmax_number);
}
#line 5650 "conf_parser.c"
    break;

  case 489: /* general_ts_warn_delta: TS_WARN_DELTA '=' uintmax_timespec ';'  */
#line 2468 "conf_parser.y"
{
  ConfigGeneral.ts_warn_delta = (yyvsp[-1].uintmax_number);
}
#line 5658 "conf_parser.c"
    break;

  case 490: /* general_ts_max_delta: TS_MAX_DELTA '=' uintmax_timespec ';'  */
#line 2473 "conf_parser.y"
{
  ConfigGeneral.ts_max_delta = (yyvsp[-1].uintmax_number);
}
#line 5666 "conf_parser.c"
    break;

  case 491: /* general_invisible_on_connect: INVISIBLE_ON_CONNECT '=' TBOOL ';'  */
#line 2478 "conf_parser.y"
{
  ConfigGeneral.invisible_on_connect = (yyvsp[-1].boolean);
}
#line 5674 "conf_parser.c"
    break;

  case 492: /* general_warn_no_connect_block: WARN_NO_CONNECT_BLOCK '=' TBOOL ';'  */
#line 2483 "conf_parser.y"
{
  ConfigGeneral.warn_no_connect_block = (yyvsp[-1].boolean);
}
#line 5682 "conf_parser.c"
    break;

  case 493: /* general_stats_e_disabled: STATS_E_DISABLED '=' TBOOL ';'  */
#line 2488 "conf_parser.y"
{
  ConfigGeneral.stats_e_disabled = (yyvsp[-1].boolean);
}
#line 5690 "conf_parser.c"
    break;

  case 494: /* general_stats_u_oper_only: STATS_U_OPER_ONLY '=' TBOOL ';'  */
#line 2493 "conf_parser.y"
{
  ConfigGeneral.stats_u_oper_only = (yyvsp[-1].boolean);
}
#line 5698 "conf_parser.c"
    break;

  case 495: /* general_pace_wait: PACE_WAIT '=' uintmax_timespec ';'  */
#line 2498 "conf_parser.y"
{
  ConfigGeneral.pace_wait = (yyvsp[-1].uintmax_number);
}
#line 5706 "conf_parser.c"
    break;

  case 496: /* general_caller_id_wait: CALLER_ID_WAIT '=' uintmax_timespec ';'  */
#line 2503 "conf_parser.y"
{
  ConfigGeneral.caller_id_wait = (yyvsp[-1].uintmax_number);
}
#line 5714 "conf_parser.c"
    break;

  case 497: /* general_opers_bypass_callerid: OPERS_BYPASS_CALLERID '=' TBOOL ';'  */
#line 2508 "conf_parser.y"
{
  ConfigGeneral.opers_bypass_callerid = (yyvsp[-1].boolean);
}
#line 5722 "conf_parser.c"
    break;

  case 498: /* general_pace_wait_simple: PACE_WAIT_SIMPLE '=' uintmax_timespec ';'  */
#line 2513 "conf_parser.y"
{
  ConfigGeneral.pace_wait_simple = (yyvsp[-1].uintmax_number);
}
#line 5730 "conf_parser.c"
    break;

  case 499: /* general_short_motd: SHORT_MOTD '=' TBOOL ';'  */
#line 2518 "conf_parser.y"
{
  ConfigGeneral.short_motd = (yyvsp[-1].boolean);
}
#line 5738 "conf_parser.c"
    break;

  case 500: /* general_specials_in_ident: SPECIALS_IN_IDENT '=' unsigned_number ';'  */
#line 2523 "conf_parser.y"
{
  ConfigGeneral.specials_in_ident = (yyvsp[-1].unsigned_number);
}
#line 5746 "conf_parser.c"
    break;

  case 501: /* general_max_targets: MAX_TARGETS '=' size_number ';'  */
#line 2528 "conf_parser.y"
{
  ConfigGeneral.max_targets = (yyvsp[-1].size_number);
}
#line 5754 "conf_parser.c"
    break;

  case 502: /* general_ping_cookie: PING_COOKIE '=' TBOOL ';'  */
#line 2533 "conf_parser.y"
{
  ConfigGeneral.ping_cookie = (yyvsp[-1].boolean);
}
#line 5762 "conf_parser.c"
    break;

  case 503: /* general_disable_ident: DISABLE_IDENT '=' TBOOL ';'  */
#line 2538 "conf_parser.y"
{
  ConfigGeneral.disable_ident = (yyvsp[-1].boolean);
}
#line 5770 "conf_parser.c"
    break;

  case 504: /* general_disable_dns: DISABLE_DNS '=' TBOOL ';'  */
#line 2543 "conf_parser.y"
{
  ConfigGeneral.disable_dns = (yyvsp[-1].boolean);
}
#line 5778 "conf_parser.c"
    break;

  case 505: /* general_throttle_count: THROTTLE_COUNT '=' unsigned_number ';'  */
#line 2548 "conf_parser.y"
{
  ConfigGeneral.throttle_count = (yyvsp[-1].unsigned_number);
}
#line 5786 "conf_parser.c"
    break;

  case 506: /* general_throttle_time: THROTTLE_TIME '=' uintmax_timespec ';'  */
#line 2553 "conf_parser.y"
{
  ConfigGeneral.throttle_time = (yyvsp[-1].uintmax_number);
}
#line 5794 "conf_parser.c"
    break;

  case 507: /* general_oper_umodes: OPER_UMODES '=' QSTRING ';'  */
#line 2558 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  io_free(ConfigGeneral.oper_umodes);
  ConfigGeneral.oper_umodes = io_strdup(yylval.string);
}
#line 5806 "conf_parser.c"
    break;

  case 508: /* general_min_nonwildcard: MIN_NONWILDCARD '=' unsigned_number ';'  */
#line 2567 "conf_parser.y"
{
  ConfigGeneral.min_nonwildcard = (yyvsp[-1].unsigned_number);
}
#line 5814 "conf_parser.c"
    break;

  case 509: /* general_min_nonwildcard_simple: MIN_NONWILDCARD_SIMPLE '=' unsigned_number ';'  */
#line 2572 "conf_parser.y"
{
  ConfigGeneral.min_nonwildcard_simple = (yyvsp[-1].unsigned_number);
}
#line 5822 "conf_parser.c"
    break;

  case 510: /* general_message_flood_count: MESSAGE_FLOOD_COUNT '=' uint32_number ';'  */
#line 2577 "conf_parser.y"
{
  ConfigGeneral.message_flood_count = (yyvsp[-1].uint32_number);
}
#line 5830 "conf_parser.c"
    break;

  case 511: /* general_message_flood_time: MESSAGE_FLOOD_TIME '=' uint32_timespec ';'  */
#line 2582 "conf_parser.y"
{
  ConfigGeneral.message_flood_time = (yyvsp[-1].uint32_number);
}
#line 5838 "conf_parser.c"
    break;

  case 512: /* general_registration_timeout: REGISTRATION_TIMEOUT '=' uint32_timespec ';'  */
#line 2587 "conf_parser.y"
{
  ConfigGeneral.registration_timeout = (yyvsp[-1].uint32_number);
}
#line 5846 "conf_parser.c"
    break;

  case 513: /* general_sasl_service: SASL_SERVICE '=' QSTRING ';'  */
#line 2592 "conf_parser.y"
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
#line 5869 "conf_parser.c"
    break;

  case 524: /* cloak_enabled: ENABLED '=' TBOOL ';'  */
#line 2627 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  ConfigCloak.enabled = (yyvsp[-1].boolean);
  if (ConfigCloak.enabled)
    cloak_set_enabled();
  else
    cloak_set_disabled();
}
#line 5884 "conf_parser.c"
    break;

  case 525: /* cloak_cidr_len_ipv4: CIDR_LEN_IPV4 '=' unsigned_number ';'  */
#line 2639 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  ConfigCloak.cidr_len_ipv4 = cloak_set_cidr_len_ipv4((yyvsp[-1].unsigned_number));
}
#line 5895 "conf_parser.c"
    break;

  case 526: /* cloak_cidr_len_ipv6: CIDR_LEN_IPV6 '=' unsigned_number ';'  */
#line 2647 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  ConfigCloak.cidr_len_ipv6 = cloak_set_cidr_len_ipv6((yyvsp[-1].unsigned_number));
}
#line 5906 "conf_parser.c"
    break;

  case 527: /* cloak_num_bits: NUM_BITS '=' size_number ';'  */
#line 2655 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  ConfigCloak.num_bits = cloak_set_num_bits((yyvsp[-1].size_number));
}
#line 5917 "conf_parser.c"
    break;

  case 528: /* cloak_secret: SECRET '=' QSTRING ';'  */
#line 2663 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  io_free(ConfigCloak.secret);
  ConfigCloak.secret = io_strdup((yyvsp[-1].string));
  cloak_set_secret((yyvsp[-1].string));
}
#line 5930 "conf_parser.c"
    break;

  case 529: /* cloak_suffix: SUFFIX '=' QSTRING ';'  */
#line 2673 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  io_free(ConfigCloak.suffix);
  ConfigCloak.suffix = io_strdup((yyvsp[-1].string));
  cloak_set_suffix((yyvsp[-1].string));
}
#line 5943 "conf_parser.c"
    break;

  case 552: /* channel_disable_fake_channels: DISABLE_FAKE_CHANNELS '=' TBOOL ';'  */
#line 2710 "conf_parser.y"
{
  ConfigChannel.disable_fake_channels = (yyvsp[-1].boolean);
}
#line 5951 "conf_parser.c"
    break;

  case 553: /* channel_invite_client_count: INVITE_CLIENT_COUNT '=' unsigned_number ';'  */
#line 2715 "conf_parser.y"
{
  ConfigChannel.invite_client_count = (yyvsp[-1].unsigned_number);
}
#line 5959 "conf_parser.c"
    break;

  case 554: /* channel_invite_client_time: INVITE_CLIENT_TIME '=' uintmax_timespec ';'  */
#line 2720 "conf_parser.y"
{
  ConfigChannel.invite_client_time = (yyvsp[-1].uintmax_number);
}
#line 5967 "conf_parser.c"
    break;

  case 555: /* channel_invite_delay_channel: INVITE_DELAY_CHANNEL '=' uintmax_timespec ';'  */
#line 2725 "conf_parser.y"
{
  ConfigChannel.invite_delay_channel = (yyvsp[-1].uintmax_number);
}
#line 5975 "conf_parser.c"
    break;

  case 556: /* channel_invite_expire_time: INVITE_EXPIRE_TIME '=' uintmax_timespec ';'  */
#line 2730 "conf_parser.y"
{
  ConfigChannel.invite_expire_time = (yyvsp[-1].uintmax_number);
}
#line 5983 "conf_parser.c"
    break;

  case 557: /* channel_knock_client_count: KNOCK_CLIENT_COUNT '=' unsigned_number ';'  */
#line 2735 "conf_parser.y"
{
  ConfigChannel.knock_client_count = (yyvsp[-1].unsigned_number);
}
#line 5991 "conf_parser.c"
    break;

  case 558: /* channel_knock_client_time: KNOCK_CLIENT_TIME '=' uintmax_timespec ';'  */
#line 2740 "conf_parser.y"
{
  ConfigChannel.knock_client_time = (yyvsp[-1].uintmax_number);
}
#line 5999 "conf_parser.c"
    break;

  case 559: /* channel_knock_delay_channel: KNOCK_DELAY_CHANNEL '=' uintmax_timespec ';'  */
#line 2745 "conf_parser.y"
{
  ConfigChannel.knock_delay_channel = (yyvsp[-1].uintmax_number);
}
#line 6007 "conf_parser.c"
    break;

  case 560: /* channel_max_channels: MAX_CHANNELS '=' unsigned_number ';'  */
#line 2750 "conf_parser.y"
{
  ConfigChannel.max_channels = (yyvsp[-1].unsigned_number);
}
#line 6015 "conf_parser.c"
    break;

  case 561: /* channel_max_invites: MAX_INVITES '=' unsigned_number ';'  */
#line 2755 "conf_parser.y"
{
  ConfigChannel.max_invites = (yyvsp[-1].unsigned_number);
}
#line 6023 "conf_parser.c"
    break;

  case 562: /* channel_max_bans: MAX_BANS '=' unsigned_number ';'  */
#line 2760 "conf_parser.y"
{
  ConfigChannel.max_bans = (yyvsp[-1].unsigned_number);
}
#line 6031 "conf_parser.c"
    break;

  case 563: /* channel_max_bans_large: MAX_BANS_LARGE '=' unsigned_number ';'  */
#line 2765 "conf_parser.y"
{
  ConfigChannel.max_bans_large = (yyvsp[-1].unsigned_number);
}
#line 6039 "conf_parser.c"
    break;

  case 564: /* channel_max_kick_length: MAX_KICK_LENGTH '=' size_number ';'  */
#line 2770 "conf_parser.y"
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
#line 6060 "conf_parser.c"
    break;

  case 565: /* channel_max_topic_length: MAX_TOPIC_LENGTH '=' size_number ';'  */
#line 2788 "conf_parser.y"
{
  if ((yyvsp[-1].size_number) < 1 || (yyvsp[-1].size_number) > TOPICLEN)
    ConfigChannel.max_topic_length = TOPICLEN;
  else
    ConfigChannel.max_topic_length = (yyvsp[-1].size_number);
}
#line 6071 "conf_parser.c"
    break;

  case 566: /* channel_join_flood_count: JOIN_FLOOD_COUNT '=' uint32_number ';'  */
#line 2796 "conf_parser.y"
{
  ConfigChannel.join_flood_count = (yyvsp[-1].uint32_number);
}
#line 6079 "conf_parser.c"
    break;

  case 567: /* channel_join_flood_time: JOIN_FLOOD_TIME '=' uint32_timespec ';'  */
#line 2801 "conf_parser.y"
{
  ConfigChannel.join_flood_time = (yyvsp[-1].uint32_number);
}
#line 6087 "conf_parser.c"
    break;

  case 568: /* channel_join_part_spam_count: JOIN_PART_SPAM_COUNT '=' uint32_number ';'  */
#line 2806 "conf_parser.y"
{
  ConfigChannel.join_part_spam_count = (yyvsp[-1].uint32_number);
}
#line 6095 "conf_parser.c"
    break;

  case 569: /* channel_join_part_spam_time: JOIN_PART_SPAM_TIME '=' uint32_timespec ';'  */
#line 2811 "conf_parser.y"
{
  ConfigChannel.join_part_spam_time = (yyvsp[-1].uint32_number);
}
#line 6103 "conf_parser.c"
    break;

  case 582: /* serverhide_flatten_links: FLATTEN_LINKS '=' TBOOL ';'  */
#line 2832 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    ConfigServerHide.flatten_links = (yyvsp[-1].boolean);
}
#line 6112 "conf_parser.c"
    break;

  case 583: /* serverhide_flatten_links_delay: FLATTEN_LINKS_DELAY '=' uint32_timespec ';'  */
#line 2838 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    ConfigServerHide.flatten_links_delay = (yyvsp[-1].uint32_number);
}
#line 6121 "conf_parser.c"
    break;

  case 584: /* serverhide_flatten_links_file: FLATTEN_LINKS_FILE '=' QSTRING ';'  */
#line 2844 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    io_free(ConfigServerHide.flatten_links_file);
    ConfigServerHide.flatten_links_file = io_strdup(yylval.string);
  }
}
#line 6133 "conf_parser.c"
    break;

  case 585: /* serverhide_disable_remote_commands: DISABLE_REMOTE_COMMANDS '=' TBOOL ';'  */
#line 2853 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    ConfigServerHide.disable_remote_commands = (yyvsp[-1].boolean);
}
#line 6142 "conf_parser.c"
    break;

  case 586: /* serverhide_hide_servers: HIDE_SERVERS '=' TBOOL ';'  */
#line 2859 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    ConfigServerHide.hide_servers = (yyvsp[-1].boolean);
}
#line 6151 "conf_parser.c"
    break;

  case 587: /* serverhide_hide_services: HIDE_SERVICES '=' TBOOL ';'  */
#line 2865 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    ConfigServerHide.hide_services = (yyvsp[-1].boolean);
}
#line 6160 "conf_parser.c"
    break;

  case 588: /* serverhide_hidden_name: HIDDEN_NAME '=' QSTRING ';'  */
#line 2871 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    io_free(ConfigServerHide.hidden_name);
    ConfigServerHide.hidden_name = io_strdup(yylval.string);
  }
}
#line 6172 "conf_parser.c"
    break;

  case 589: /* serverhide_hidden: HIDDEN '=' TBOOL ';'  */
#line 2880 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    ConfigServerHide.hidden = (yyvsp[-1].boolean);
}
#line 6181 "conf_parser.c"
    break;


#line 6185 "conf_parser.c"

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

