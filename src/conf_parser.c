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
#line 16 "conf_parser.y"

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
_conf_parser_quantity_add(unsigned int total, unsigned int amount, unsigned int unit, unsigned int *result)
{
  if (amount > (UINT_MAX - total) / unit)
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
_conf_parser_quantity_from_decimal(const char *text, unsigned int unit, unsigned int *result)
{
  unsigned int whole = 0;

  const char *fraction = text;
  while (*fraction != '.')
  {
    const unsigned int digit = (unsigned int)(*fraction++ - '0');
    if (whole > (UINT_MAX - digit) / 10U)
      return CONF_QUANTITY_OUT_OF_RANGE;

    whole = whole * 10U + digit;
  }

  ++fraction;

  unsigned int scaled_fraction = 0;

  for (const char *cursor = fraction + strlen(fraction); cursor != fraction;)
  {
    const unsigned int digit = (unsigned int)(*--cursor - '0');
    const unsigned int decimal_tail = digit * (unit % 10U) + scaled_fraction % 10U;
    if (decimal_tail % 10U != 0)
      return CONF_QUANTITY_INEXACT;

    scaled_fraction = digit * (unit / 10U) + scaled_fraction / 10U + decimal_tail / 10U;
  }

  if (!_conf_parser_quantity_add(scaled_fraction, whole, unit, result))
    return CONF_QUANTITY_OUT_OF_RANGE;

  return CONF_QUANTITY_OK;
}


#line 273 "conf_parser.c"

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

/* Use api.header.include to #include this header
   instead of duplicating it here.  */
#ifndef YY_YY_CONF_PARSER_H_INCLUDED
# define YY_YY_CONF_PARSER_H_INCLUDED
/* Debug traces.  */
#ifndef YYDEBUG
# define YYDEBUG 0
#endif
#if YYDEBUG
extern int yydebug;
#endif
/* "%code requires" blocks.  */
#line 12 "conf_parser.y"

#include <stdbool.h>

#line 312 "conf_parser.c"

/* Token kinds.  */
#ifndef YYTOKENTYPE
# define YYTOKENTYPE
  enum yytokentype
  {
    YYEMPTY = -2,
    YYEOF = 0,                     /* "end of file"  */
    YYerror = 256,                 /* error  */
    YYUNDEF = 257,                 /* "invalid token"  */
    ACCEPT_PASSWORD = 258,         /* ACCEPT_PASSWORD  */
    ADMIN = 259,                   /* ADMIN  */
    AFTYPE = 260,                  /* AFTYPE  */
    ANTI_SPAM_EXIT_MESSAGE_TIME = 261, /* ANTI_SPAM_EXIT_MESSAGE_TIME  */
    AUTOCONN = 262,                /* AUTOCONN  */
    AWAY_COUNT = 263,              /* AWAY_COUNT  */
    AWAY_TIME = 264,               /* AWAY_TIME  */
    BYPASS = 265,                  /* BYPASS  */
    BYTES = 266,                   /* BYTES  */
    KBYTES = 267,                  /* KBYTES  */
    KIBYTES = 268,                 /* KIBYTES  */
    MBYTES = 269,                  /* MBYTES  */
    MIBYTES = 270,                 /* MIBYTES  */
    GBYTES = 271,                  /* GBYTES  */
    GIBYTES = 272,                 /* GIBYTES  */
    CALLER_ID_WAIT = 273,          /* CALLER_ID_WAIT  */
    CAN_FLOOD = 274,               /* CAN_FLOOD  */
    CHANNEL = 275,                 /* CHANNEL  */
    CIDR_BITLEN_IPV4 = 276,        /* CIDR_BITLEN_IPV4  */
    CIDR_BITLEN_IPV6 = 277,        /* CIDR_BITLEN_IPV6  */
    CIDR_LEN_IPV4 = 278,           /* CIDR_LEN_IPV4  */
    CIDR_LEN_IPV6 = 279,           /* CIDR_LEN_IPV6  */
    CLASS = 280,                   /* CLASS  */
    CLIENT = 281,                  /* CLIENT  */
    CLOAK = 282,                   /* CLOAK  */
    CLOSE = 283,                   /* CLOSE  */
    CONNECT = 284,                 /* CONNECT  */
    DEFAULT_FLOODCOUNT = 285,      /* DEFAULT_FLOODCOUNT  */
    DEFAULT_FLOODTIME = 286,       /* DEFAULT_FLOODTIME  */
    DEFAULT_JOIN_FLOOD_COUNT = 287, /* DEFAULT_JOIN_FLOOD_COUNT  */
    DEFAULT_JOIN_FLOOD_TIME = 288, /* DEFAULT_JOIN_FLOOD_TIME  */
    DEFAULT_MAX_CLIENTS = 289,     /* DEFAULT_MAX_CLIENTS  */
    DEFER = 290,                   /* DEFER  */
    DENY = 291,                    /* DENY  */
    DESCRIPTION = 292,             /* DESCRIPTION  */
    DIE = 293,                     /* DIE  */
    DISABLE_DNS = 294,             /* DISABLE_DNS  */
    DISABLE_IDENT = 295,           /* DISABLE_IDENT  */
    DISABLE_FAKE_CHANNELS = 296,   /* DISABLE_FAKE_CHANNELS  */
    DISABLE_REMOTE_COMMANDS = 297, /* DISABLE_REMOTE_COMMANDS  */
    DLINE_MIN_CIDR = 298,          /* DLINE_MIN_CIDR  */
    DLINE_MIN_CIDR6 = 299,         /* DLINE_MIN_CIDR6  */
    EMAIL = 300,                   /* EMAIL  */
    ENABLED = 301,                 /* ENABLED  */
    ENCRYPTED = 302,               /* ENCRYPTED  */
    EXCEED_LIMIT = 303,            /* EXCEED_LIMIT  */
    EXEMPT = 304,                  /* EXEMPT  */
    FLATTEN_LINKS = 305,           /* FLATTEN_LINKS  */
    FLATTEN_LINKS_DELAY = 306,     /* FLATTEN_LINKS_DELAY  */
    FLATTEN_LINKS_FILE = 307,      /* FLATTEN_LINKS_FILE  */
    GECOS = 308,                   /* GECOS  */
    GENERAL = 309,                 /* GENERAL  */
    HIDDEN = 310,                  /* HIDDEN  */
    HIDDEN_NAME = 311,             /* HIDDEN_NAME  */
    HIDE_SERVERS = 312,            /* HIDE_SERVERS  */
    HIDE_SERVICES = 313,           /* HIDE_SERVICES  */
    HOST = 314,                    /* HOST  */
    HUB = 315,                     /* HUB  */
    HUB_MASK = 316,                /* HUB_MASK  */
    INPUT_FLOOD = 317,             /* INPUT_FLOOD  */
    INVISIBLE_ON_CONNECT = 318,    /* INVISIBLE_ON_CONNECT  */
    INVITE_CLIENT_COUNT = 319,     /* INVITE_CLIENT_COUNT  */
    INVITE_CLIENT_TIME = 320,      /* INVITE_CLIENT_TIME  */
    INVITE_DELAY_CHANNEL = 321,    /* INVITE_DELAY_CHANNEL  */
    INVITE_EXPIRE_TIME = 322,      /* INVITE_EXPIRE_TIME  */
    IP = 323,                      /* IP  */
    IRCD_AUTH = 324,               /* IRCD_AUTH  */
    IRCD_FLAGS = 325,              /* IRCD_FLAGS  */
    IRCD_SID = 326,                /* IRCD_SID  */
    JOIN = 327,                    /* JOIN  */
    KILL = 328,                    /* KILL  */
    KILL_CHASE_TIME_LIMIT = 329,   /* KILL_CHASE_TIME_LIMIT  */
    KLINE = 330,                   /* KLINE  */
    KLINE_EXEMPT = 331,            /* KLINE_EXEMPT  */
    KLINE_MIN_CIDR = 332,          /* KLINE_MIN_CIDR  */
    KLINE_MIN_CIDR6 = 333,         /* KLINE_MIN_CIDR6  */
    KNOCK_CLIENT_COUNT = 334,      /* KNOCK_CLIENT_COUNT  */
    KNOCK_CLIENT_TIME = 335,       /* KNOCK_CLIENT_TIME  */
    KNOCK_DELAY_CHANNEL = 336,     /* KNOCK_DELAY_CHANNEL  */
    LEAF_MASK = 337,               /* LEAF_MASK  */
    LISTEN = 338,                  /* LISTEN  */
    LOADMODULE = 339,              /* LOADMODULE  */
    MASK = 340,                    /* MASK  */
    MASS = 341,                    /* MASS  */
    MAX_ACCEPT = 342,              /* MAX_ACCEPT  */
    MAX_AWAY_LENGTH = 343,         /* MAX_AWAY_LENGTH  */
    MAX_BANS = 344,                /* MAX_BANS  */
    MAX_BANS_LARGE = 345,          /* MAX_BANS_LARGE  */
    MAX_CHANNELS = 346,            /* MAX_CHANNELS  */
    MAX_INVITES = 347,             /* MAX_INVITES  */
    MAX_KICK_LENGTH = 348,         /* MAX_KICK_LENGTH  */
    MAX_MONITOR = 349,             /* MAX_MONITOR  */
    MAX_NICK_CHANGES = 350,        /* MAX_NICK_CHANGES  */
    MAX_NICK_LENGTH = 351,         /* MAX_NICK_LENGTH  */
    MAX_NICK_TIME = 352,           /* MAX_NICK_TIME  */
    MAX_NUMBER = 353,              /* MAX_NUMBER  */
    MAX_TARGETS = 354,             /* MAX_TARGETS  */
    MAX_TOPIC_LENGTH = 355,        /* MAX_TOPIC_LENGTH  */
    MESSAGE = 356,                 /* MESSAGE  */
    MIN_NONWILDCARD = 357,         /* MIN_NONWILDCARD  */
    MIN_NONWILDCARD_SIMPLE = 358,  /* MIN_NONWILDCARD_SIMPLE  */
    MODULE = 359,                  /* MODULE  */
    MODULE_BASE_PATH = 360,        /* MODULE_BASE_PATH  */
    MOTD = 361,                    /* MOTD  */
    MOTD_FILE = 362,               /* MOTD_FILE  */
    NAME = 363,                    /* NAME  */
    NEED_IDENT = 364,              /* NEED_IDENT  */
    NEED_PASSWORD = 365,           /* NEED_PASSWORD  */
    NETWORK_DESCRIPTION = 366,     /* NETWORK_DESCRIPTION  */
    NETWORK_NAME = 367,            /* NETWORK_NAME  */
    NICK = 368,                    /* NICK  */
    NO_TILDE = 369,                /* NO_TILDE  */
    NUM_BITS = 370,                /* NUM_BITS  */
    NUMBER_PER_CIDR = 371,         /* NUMBER_PER_CIDR  */
    NUMBER_PER_IP_GLOBAL = 372,    /* NUMBER_PER_IP_GLOBAL  */
    NUMBER_PER_IP_LOCAL = 373,     /* NUMBER_PER_IP_LOCAL  */
    OPER_UMODES = 374,             /* OPER_UMODES  */
    OPERATOR = 375,                /* OPERATOR  */
    OPERS_BYPASS_CALLERID = 376,   /* OPERS_BYPASS_CALLERID  */
    PACE_WAIT = 377,               /* PACE_WAIT  */
    PACE_WAIT_SIMPLE = 378,        /* PACE_WAIT_SIMPLE  */
    PASSWORD = 379,                /* PASSWORD  */
    PING_COOKIE = 380,             /* PING_COOKIE  */
    PING_TIME = 381,               /* PING_TIME  */
    PORT = 382,                    /* PORT  */
    REASON = 383,                  /* REASON  */
    REGISTRATION_TIMEOUT = 384,    /* REGISTRATION_TIMEOUT  */
    REHASH = 385,                  /* REHASH  */
    REMOTE = 386,                  /* REMOTE  */
    REMOTEBAN = 387,               /* REMOTEBAN  */
    REQUIRED = 388,                /* REQUIRED  */
    RESIDENT = 389,                /* RESIDENT  */
    RESV = 390,                    /* RESV  */
    RESV_EXEMPT = 391,             /* RESV_EXEMPT  */
    RETRY_DELAY = 392,             /* RETRY_DELAY  */
    SASL_SERVICE = 393,            /* SASL_SERVICE  */
    SECRET = 394,                  /* SECRET  */
    SECONDS = 395,                 /* SECONDS  */
    MINUTES = 396,                 /* MINUTES  */
    HOURS = 397,                   /* HOURS  */
    DAYS = 398,                    /* DAYS  */
    WEEKS = 399,                   /* WEEKS  */
    SEND_PASSWORD = 400,           /* SEND_PASSWORD  */
    SENDQ = 401,                   /* SENDQ  */
    SERVERHIDE = 402,              /* SERVERHIDE  */
    SERVERINFO = 403,              /* SERVERINFO  */
    SHORT_MOTD = 404,              /* SHORT_MOTD  */
    SPECIALS_IN_IDENT = 405,       /* SPECIALS_IN_IDENT  */
    SPOOF = 406,                   /* SPOOF  */
    SQUIT = 407,                   /* SQUIT  */
    STATS_E_DISABLED = 408,        /* STATS_E_DISABLED  */
    STATS_U_OPER_ONLY = 409,       /* STATS_U_OPER_ONLY  */
    SUFFIX = 410,                  /* SUFFIX  */
    T_ALL = 411,                   /* T_ALL  */
    T_BIND = 412,                  /* T_BIND  */
    T_COMMAND = 413,               /* T_COMMAND  */
    T_CLUSTER = 414,               /* T_CLUSTER  */
    T_DEBUG = 415,                 /* T_DEBUG  */
    T_DLINE = 416,                 /* T_DLINE  */
    T_FILE = 417,                  /* T_FILE  */
    T_GLOBOPS = 418,               /* T_GLOBOPS  */
    T_IPV4 = 419,                  /* T_IPV4  */
    T_IPV6 = 420,                  /* T_IPV6  */
    T_LOCOPS = 421,                /* T_LOCOPS  */
    T_LOG = 422,                   /* T_LOG  */
    T_PREPEND = 423,               /* T_PREPEND  */
    T_PSEUDO = 424,                /* T_PSEUDO  */
    T_RECVQ = 425,                 /* T_RECVQ  */
    T_RESTART = 426,               /* T_RESTART  */
    T_SERVER = 427,                /* T_SERVER  */
    T_SERVICE = 428,               /* T_SERVICE  */
    T_SET = 429,                   /* T_SET  */
    T_SHARED = 430,                /* T_SHARED  */
    T_SIZE = 431,                  /* T_SIZE  */
    T_TARGET = 432,                /* T_TARGET  */
    T_TLS = 433,                   /* T_TLS  */
    T_UMODES = 434,                /* T_UMODES  */
    T_UNDLINE = 435,               /* T_UNDLINE  */
    T_UNLIMITED = 436,             /* T_UNLIMITED  */
    T_UNRESV = 437,                /* T_UNRESV  */
    T_UNXLINE = 438,               /* T_UNXLINE  */
    T_WEBIRC = 439,                /* T_WEBIRC  */
    TBOOL = 440,                   /* TBOOL  */
    THROTTLE_COUNT = 441,          /* THROTTLE_COUNT  */
    THROTTLE_TIME = 442,           /* THROTTLE_TIME  */
    TIMEOUT = 443,                 /* TIMEOUT  */
    TLS_CERTIFICATE_FILE = 444,    /* TLS_CERTIFICATE_FILE  */
    TLS_CERTIFICATE_FINGERPRINT = 445, /* TLS_CERTIFICATE_FINGERPRINT  */
    TLS_PRIVATE_KEY_FILE = 446,    /* TLS_PRIVATE_KEY_FILE  */
    TLS_CONNECTION_REQUIRED = 447, /* TLS_CONNECTION_REQUIRED  */
    TS_MAX_DELTA = 448,            /* TS_MAX_DELTA  */
    TS_WARN_DELTA = 449,           /* TS_WARN_DELTA  */
    TWODOTS = 450,                 /* TWODOTS  */
    TYPE = 451,                    /* TYPE  */
    UNKLINE = 452,                 /* UNKLINE  */
    USE_LOGGING = 453,             /* USE_LOGGING  */
    USER = 454,                    /* USER  */
    WARN_NO_CONNECT_BLOCK = 455,   /* WARN_NO_CONNECT_BLOCK  */
    WHOIS = 456,                   /* WHOIS  */
    WHOWAS_HISTORY_LENGTH = 457,   /* WHOWAS_HISTORY_LENGTH  */
    XLINE = 458,                   /* XLINE  */
    XLINE_EXEMPT = 459,            /* XLINE_EXEMPT  */
    QSTRING = 460,                 /* QSTRING  */
    DECIMAL = 461,                 /* DECIMAL  */
    NUMBER = 462                   /* NUMBER  */
  };
  typedef enum yytokentype yytoken_kind_t;
#endif
/* Token kinds.  */
#define YYEMPTY -2
#define YYEOF 0
#define YYerror 256
#define YYUNDEF 257
#define ACCEPT_PASSWORD 258
#define ADMIN 259
#define AFTYPE 260
#define ANTI_SPAM_EXIT_MESSAGE_TIME 261
#define AUTOCONN 262
#define AWAY_COUNT 263
#define AWAY_TIME 264
#define BYPASS 265
#define BYTES 266
#define KBYTES 267
#define KIBYTES 268
#define MBYTES 269
#define MIBYTES 270
#define GBYTES 271
#define GIBYTES 272
#define CALLER_ID_WAIT 273
#define CAN_FLOOD 274
#define CHANNEL 275
#define CIDR_BITLEN_IPV4 276
#define CIDR_BITLEN_IPV6 277
#define CIDR_LEN_IPV4 278
#define CIDR_LEN_IPV6 279
#define CLASS 280
#define CLIENT 281
#define CLOAK 282
#define CLOSE 283
#define CONNECT 284
#define DEFAULT_FLOODCOUNT 285
#define DEFAULT_FLOODTIME 286
#define DEFAULT_JOIN_FLOOD_COUNT 287
#define DEFAULT_JOIN_FLOOD_TIME 288
#define DEFAULT_MAX_CLIENTS 289
#define DEFER 290
#define DENY 291
#define DESCRIPTION 292
#define DIE 293
#define DISABLE_DNS 294
#define DISABLE_IDENT 295
#define DISABLE_FAKE_CHANNELS 296
#define DISABLE_REMOTE_COMMANDS 297
#define DLINE_MIN_CIDR 298
#define DLINE_MIN_CIDR6 299
#define EMAIL 300
#define ENABLED 301
#define ENCRYPTED 302
#define EXCEED_LIMIT 303
#define EXEMPT 304
#define FLATTEN_LINKS 305
#define FLATTEN_LINKS_DELAY 306
#define FLATTEN_LINKS_FILE 307
#define GECOS 308
#define GENERAL 309
#define HIDDEN 310
#define HIDDEN_NAME 311
#define HIDE_SERVERS 312
#define HIDE_SERVICES 313
#define HOST 314
#define HUB 315
#define HUB_MASK 316
#define INPUT_FLOOD 317
#define INVISIBLE_ON_CONNECT 318
#define INVITE_CLIENT_COUNT 319
#define INVITE_CLIENT_TIME 320
#define INVITE_DELAY_CHANNEL 321
#define INVITE_EXPIRE_TIME 322
#define IP 323
#define IRCD_AUTH 324
#define IRCD_FLAGS 325
#define IRCD_SID 326
#define JOIN 327
#define KILL 328
#define KILL_CHASE_TIME_LIMIT 329
#define KLINE 330
#define KLINE_EXEMPT 331
#define KLINE_MIN_CIDR 332
#define KLINE_MIN_CIDR6 333
#define KNOCK_CLIENT_COUNT 334
#define KNOCK_CLIENT_TIME 335
#define KNOCK_DELAY_CHANNEL 336
#define LEAF_MASK 337
#define LISTEN 338
#define LOADMODULE 339
#define MASK 340
#define MASS 341
#define MAX_ACCEPT 342
#define MAX_AWAY_LENGTH 343
#define MAX_BANS 344
#define MAX_BANS_LARGE 345
#define MAX_CHANNELS 346
#define MAX_INVITES 347
#define MAX_KICK_LENGTH 348
#define MAX_MONITOR 349
#define MAX_NICK_CHANGES 350
#define MAX_NICK_LENGTH 351
#define MAX_NICK_TIME 352
#define MAX_NUMBER 353
#define MAX_TARGETS 354
#define MAX_TOPIC_LENGTH 355
#define MESSAGE 356
#define MIN_NONWILDCARD 357
#define MIN_NONWILDCARD_SIMPLE 358
#define MODULE 359
#define MODULE_BASE_PATH 360
#define MOTD 361
#define MOTD_FILE 362
#define NAME 363
#define NEED_IDENT 364
#define NEED_PASSWORD 365
#define NETWORK_DESCRIPTION 366
#define NETWORK_NAME 367
#define NICK 368
#define NO_TILDE 369
#define NUM_BITS 370
#define NUMBER_PER_CIDR 371
#define NUMBER_PER_IP_GLOBAL 372
#define NUMBER_PER_IP_LOCAL 373
#define OPER_UMODES 374
#define OPERATOR 375
#define OPERS_BYPASS_CALLERID 376
#define PACE_WAIT 377
#define PACE_WAIT_SIMPLE 378
#define PASSWORD 379
#define PING_COOKIE 380
#define PING_TIME 381
#define PORT 382
#define REASON 383
#define REGISTRATION_TIMEOUT 384
#define REHASH 385
#define REMOTE 386
#define REMOTEBAN 387
#define REQUIRED 388
#define RESIDENT 389
#define RESV 390
#define RESV_EXEMPT 391
#define RETRY_DELAY 392
#define SASL_SERVICE 393
#define SECRET 394
#define SECONDS 395
#define MINUTES 396
#define HOURS 397
#define DAYS 398
#define WEEKS 399
#define SEND_PASSWORD 400
#define SENDQ 401
#define SERVERHIDE 402
#define SERVERINFO 403
#define SHORT_MOTD 404
#define SPECIALS_IN_IDENT 405
#define SPOOF 406
#define SQUIT 407
#define STATS_E_DISABLED 408
#define STATS_U_OPER_ONLY 409
#define SUFFIX 410
#define T_ALL 411
#define T_BIND 412
#define T_COMMAND 413
#define T_CLUSTER 414
#define T_DEBUG 415
#define T_DLINE 416
#define T_FILE 417
#define T_GLOBOPS 418
#define T_IPV4 419
#define T_IPV6 420
#define T_LOCOPS 421
#define T_LOG 422
#define T_PREPEND 423
#define T_PSEUDO 424
#define T_RECVQ 425
#define T_RESTART 426
#define T_SERVER 427
#define T_SERVICE 428
#define T_SET 429
#define T_SHARED 430
#define T_SIZE 431
#define T_TARGET 432
#define T_TLS 433
#define T_UMODES 434
#define T_UNDLINE 435
#define T_UNLIMITED 436
#define T_UNRESV 437
#define T_UNXLINE 438
#define T_WEBIRC 439
#define TBOOL 440
#define THROTTLE_COUNT 441
#define THROTTLE_TIME 442
#define TIMEOUT 443
#define TLS_CERTIFICATE_FILE 444
#define TLS_CERTIFICATE_FINGERPRINT 445
#define TLS_PRIVATE_KEY_FILE 446
#define TLS_CONNECTION_REQUIRED 447
#define TS_MAX_DELTA 448
#define TS_WARN_DELTA 449
#define TWODOTS 450
#define TYPE 451
#define UNKLINE 452
#define USE_LOGGING 453
#define USER 454
#define WARN_NO_CONNECT_BLOCK 455
#define WHOIS 456
#define WHOWAS_HISTORY_LENGTH 457
#define XLINE 458
#define XLINE_EXEMPT 459
#define QSTRING 460
#define DECIMAL 461
#define NUMBER 462

/* Value type.  */
#if ! defined YYSTYPE && ! defined YYSTYPE_IS_DECLARED
union YYSTYPE
{
#line 218 "conf_parser.y"

  bool boolean;
  unsigned int number;
  char *string;

#line 752 "conf_parser.c"

};
typedef union YYSTYPE YYSTYPE;
# define YYSTYPE_IS_TRIVIAL 1
# define YYSTYPE_IS_DECLARED 1
#endif


extern YYSTYPE yylval;


int yyparse (void);


#endif /* !YY_YY_CONF_PARSER_H_INCLUDED  */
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
  YYSYMBOL_timespec = 217,                 /* timespec  */
  YYSYMBOL_time_components = 218,          /* time_components  */
  YYSYMBOL_time_component = 219,           /* time_component  */
  YYSYMBOL_time_unit = 220,                /* time_unit  */
  YYSYMBOL_sizespec = 221,                 /* sizespec  */
  YYSYMBOL_size_components = 222,          /* size_components  */
  YYSYMBOL_size_component = 223,           /* size_component  */
  YYSYMBOL_size_unit = 224,                /* size_unit  */
  YYSYMBOL_port_number = 225,              /* port_number  */
  YYSYMBOL_module_base_path_entry = 226,   /* module_base_path_entry  */
  YYSYMBOL_loadmodule_entry = 227,         /* loadmodule_entry  */
  YYSYMBOL_module_string = 228,            /* module_string  */
  YYSYMBOL_module_attributes = 229,        /* module_attributes  */
  YYSYMBOL_module_attributes_items = 230,  /* module_attributes_items  */
  YYSYMBOL_module_attributes_item = 231,   /* module_attributes_item  */
  YYSYMBOL_serverinfo_entry = 232,         /* serverinfo_entry  */
  YYSYMBOL_serverinfo_items = 233,         /* serverinfo_items  */
  YYSYMBOL_serverinfo_item = 234,          /* serverinfo_item  */
  YYSYMBOL_serverinfo_tls_certificate_file = 235, /* serverinfo_tls_certificate_file  */
  YYSYMBOL_serverinfo_tls_private_key_file = 236, /* serverinfo_tls_private_key_file  */
  YYSYMBOL_serverinfo_name = 237,          /* serverinfo_name  */
  YYSYMBOL_serverinfo_sid = 238,           /* serverinfo_sid  */
  YYSYMBOL_serverinfo_description = 239,   /* serverinfo_description  */
  YYSYMBOL_serverinfo_network_name = 240,  /* serverinfo_network_name  */
  YYSYMBOL_serverinfo_network_description = 241, /* serverinfo_network_description  */
  YYSYMBOL_serverinfo_default_max_clients = 242, /* serverinfo_default_max_clients  */
  YYSYMBOL_serverinfo_max_nick_length = 243, /* serverinfo_max_nick_length  */
  YYSYMBOL_serverinfo_motd_file = 244,     /* serverinfo_motd_file  */
  YYSYMBOL_serverinfo_hub = 245,           /* serverinfo_hub  */
  YYSYMBOL_admin_entry = 246,              /* admin_entry  */
  YYSYMBOL_admin_items = 247,              /* admin_items  */
  YYSYMBOL_admin_item = 248,               /* admin_item  */
  YYSYMBOL_admin_name = 249,               /* admin_name  */
  YYSYMBOL_admin_email = 250,              /* admin_email  */
  YYSYMBOL_admin_description = 251,        /* admin_description  */
  YYSYMBOL_motd_entry = 252,               /* motd_entry  */
  YYSYMBOL_253_1 = 253,                    /* $@1  */
  YYSYMBOL_motd_items = 254,               /* motd_items  */
  YYSYMBOL_motd_item = 255,                /* motd_item  */
  YYSYMBOL_motd_mask = 256,                /* motd_mask  */
  YYSYMBOL_motd_file = 257,                /* motd_file  */
  YYSYMBOL_pseudo_entry = 258,             /* pseudo_entry  */
  YYSYMBOL_259_2 = 259,                    /* $@2  */
  YYSYMBOL_pseudo_items = 260,             /* pseudo_items  */
  YYSYMBOL_pseudo_item = 261,              /* pseudo_item  */
  YYSYMBOL_pseudo_command = 262,           /* pseudo_command  */
  YYSYMBOL_pseudo_name = 263,              /* pseudo_name  */
  YYSYMBOL_pseudo_prepend = 264,           /* pseudo_prepend  */
  YYSYMBOL_pseudo_target = 265,            /* pseudo_target  */
  YYSYMBOL_logging_entry = 266,            /* logging_entry  */
  YYSYMBOL_logging_items = 267,            /* logging_items  */
  YYSYMBOL_logging_item = 268,             /* logging_item  */
  YYSYMBOL_logging_use_logging = 269,      /* logging_use_logging  */
  YYSYMBOL_logging_file_entry = 270,       /* logging_file_entry  */
  YYSYMBOL_271_3 = 271,                    /* $@3  */
  YYSYMBOL_logging_file_items = 272,       /* logging_file_items  */
  YYSYMBOL_logging_file_item = 273,        /* logging_file_item  */
  YYSYMBOL_logging_file_name = 274,        /* logging_file_name  */
  YYSYMBOL_logging_file_size = 275,        /* logging_file_size  */
  YYSYMBOL_logging_file_type = 276,        /* logging_file_type  */
  YYSYMBOL_277_4 = 277,                    /* $@4  */
  YYSYMBOL_logging_file_type_item = 278,   /* logging_file_type_item  */
  YYSYMBOL_oper_entry = 279,               /* oper_entry  */
  YYSYMBOL_280_5 = 280,                    /* $@5  */
  YYSYMBOL_oper_items = 281,               /* oper_items  */
  YYSYMBOL_oper_item = 282,                /* oper_item  */
  YYSYMBOL_oper_name = 283,                /* oper_name  */
  YYSYMBOL_oper_user = 284,                /* oper_user  */
  YYSYMBOL_oper_password = 285,            /* oper_password  */
  YYSYMBOL_oper_whois = 286,               /* oper_whois  */
  YYSYMBOL_oper_encrypted = 287,           /* oper_encrypted  */
  YYSYMBOL_oper_tls_certificate_fingerprint = 288, /* oper_tls_certificate_fingerprint  */
  YYSYMBOL_oper_tls_connection_required = 289, /* oper_tls_connection_required  */
  YYSYMBOL_oper_class = 290,               /* oper_class  */
  YYSYMBOL_oper_umodes = 291,              /* oper_umodes  */
  YYSYMBOL_oper_flags = 292,               /* oper_flags  */
  YYSYMBOL_293_6 = 293,                    /* $@6  */
  YYSYMBOL_oper_flags_items = 294,         /* oper_flags_items  */
  YYSYMBOL_oper_flags_item = 295,          /* oper_flags_item  */
  YYSYMBOL_class_entry = 296,              /* class_entry  */
  YYSYMBOL_297_7 = 297,                    /* $@7  */
  YYSYMBOL_class_items = 298,              /* class_items  */
  YYSYMBOL_class_item = 299,               /* class_item  */
  YYSYMBOL_class_name = 300,               /* class_name  */
  YYSYMBOL_class_ping_time = 301,          /* class_ping_time  */
  YYSYMBOL_class_number_per_ip_local = 302, /* class_number_per_ip_local  */
  YYSYMBOL_class_number_per_ip_global = 303, /* class_number_per_ip_global  */
  YYSYMBOL_class_max_channels = 304,       /* class_max_channels  */
  YYSYMBOL_class_max_number = 305,         /* class_max_number  */
  YYSYMBOL_class_sendq = 306,              /* class_sendq  */
  YYSYMBOL_class_recvq = 307,              /* class_recvq  */
  YYSYMBOL_class_cidr_bitlen_ipv4 = 308,   /* class_cidr_bitlen_ipv4  */
  YYSYMBOL_class_cidr_bitlen_ipv6 = 309,   /* class_cidr_bitlen_ipv6  */
  YYSYMBOL_class_number_per_cidr = 310,    /* class_number_per_cidr  */
  YYSYMBOL_listen_entry = 311,             /* listen_entry  */
  YYSYMBOL_312_8 = 312,                    /* $@8  */
  YYSYMBOL_listen_flags = 313,             /* listen_flags  */
  YYSYMBOL_314_9 = 314,                    /* $@9  */
  YYSYMBOL_listen_flags_items = 315,       /* listen_flags_items  */
  YYSYMBOL_listen_flags_item = 316,        /* listen_flags_item  */
  YYSYMBOL_listen_items = 317,             /* listen_items  */
  YYSYMBOL_listen_item = 318,              /* listen_item  */
  YYSYMBOL_listen_port = 319,              /* listen_port  */
  YYSYMBOL_320_10 = 320,                   /* $@10  */
  YYSYMBOL_port_items = 321,               /* port_items  */
  YYSYMBOL_port_item = 322,                /* port_item  */
  YYSYMBOL_listen_address = 323,           /* listen_address  */
  YYSYMBOL_listen_host = 324,              /* listen_host  */
  YYSYMBOL_auth_entry = 325,               /* auth_entry  */
  YYSYMBOL_326_11 = 326,                   /* $@11  */
  YYSYMBOL_auth_items = 327,               /* auth_items  */
  YYSYMBOL_auth_item = 328,                /* auth_item  */
  YYSYMBOL_auth_user = 329,                /* auth_user  */
  YYSYMBOL_auth_passwd = 330,              /* auth_passwd  */
  YYSYMBOL_auth_class = 331,               /* auth_class  */
  YYSYMBOL_auth_encrypted = 332,           /* auth_encrypted  */
  YYSYMBOL_auth_flags = 333,               /* auth_flags  */
  YYSYMBOL_334_12 = 334,                   /* $@12  */
  YYSYMBOL_auth_flags_items = 335,         /* auth_flags_items  */
  YYSYMBOL_auth_flags_item = 336,          /* auth_flags_item  */
  YYSYMBOL_auth_spoof = 337,               /* auth_spoof  */
  YYSYMBOL_resv_entry = 338,               /* resv_entry  */
  YYSYMBOL_339_13 = 339,                   /* $@13  */
  YYSYMBOL_resv_items = 340,               /* resv_items  */
  YYSYMBOL_resv_item = 341,                /* resv_item  */
  YYSYMBOL_resv_mask = 342,                /* resv_mask  */
  YYSYMBOL_resv_reason = 343,              /* resv_reason  */
  YYSYMBOL_resv_exempt = 344,              /* resv_exempt  */
  YYSYMBOL_service_entry = 345,            /* service_entry  */
  YYSYMBOL_service_items = 346,            /* service_items  */
  YYSYMBOL_service_item = 347,             /* service_item  */
  YYSYMBOL_service_name = 348,             /* service_name  */
  YYSYMBOL_shared_entry = 349,             /* shared_entry  */
  YYSYMBOL_350_14 = 350,                   /* $@14  */
  YYSYMBOL_shared_items = 351,             /* shared_items  */
  YYSYMBOL_shared_item = 352,              /* shared_item  */
  YYSYMBOL_shared_name = 353,              /* shared_name  */
  YYSYMBOL_shared_user = 354,              /* shared_user  */
  YYSYMBOL_shared_type = 355,              /* shared_type  */
  YYSYMBOL_356_15 = 356,                   /* $@15  */
  YYSYMBOL_shared_types = 357,             /* shared_types  */
  YYSYMBOL_shared_type_item = 358,         /* shared_type_item  */
  YYSYMBOL_cluster_entry = 359,            /* cluster_entry  */
  YYSYMBOL_360_16 = 360,                   /* $@16  */
  YYSYMBOL_cluster_items = 361,            /* cluster_items  */
  YYSYMBOL_cluster_item = 362,             /* cluster_item  */
  YYSYMBOL_cluster_name = 363,             /* cluster_name  */
  YYSYMBOL_cluster_type = 364,             /* cluster_type  */
  YYSYMBOL_365_17 = 365,                   /* $@17  */
  YYSYMBOL_cluster_types = 366,            /* cluster_types  */
  YYSYMBOL_cluster_type_item = 367,        /* cluster_type_item  */
  YYSYMBOL_connect_entry = 368,            /* connect_entry  */
  YYSYMBOL_369_18 = 369,                   /* $@18  */
  YYSYMBOL_connect_items = 370,            /* connect_items  */
  YYSYMBOL_connect_item = 371,             /* connect_item  */
  YYSYMBOL_connect_name = 372,             /* connect_name  */
  YYSYMBOL_connect_host = 373,             /* connect_host  */
  YYSYMBOL_connect_timeout = 374,          /* connect_timeout  */
  YYSYMBOL_connect_retry_delay = 375,      /* connect_retry_delay  */
  YYSYMBOL_connect_bind = 376,             /* connect_bind  */
  YYSYMBOL_connect_send_password = 377,    /* connect_send_password  */
  YYSYMBOL_connect_accept_password = 378,  /* connect_accept_password  */
  YYSYMBOL_connect_tls_certificate_fingerprint = 379, /* connect_tls_certificate_fingerprint  */
  YYSYMBOL_connect_port = 380,             /* connect_port  */
  YYSYMBOL_connect_aftype = 381,           /* connect_aftype  */
  YYSYMBOL_connect_flags = 382,            /* connect_flags  */
  YYSYMBOL_383_19 = 383,                   /* $@19  */
  YYSYMBOL_connect_flags_items = 384,      /* connect_flags_items  */
  YYSYMBOL_connect_flags_item = 385,       /* connect_flags_item  */
  YYSYMBOL_connect_encrypted = 386,        /* connect_encrypted  */
  YYSYMBOL_connect_hub_mask = 387,         /* connect_hub_mask  */
  YYSYMBOL_connect_leaf_mask = 388,        /* connect_leaf_mask  */
  YYSYMBOL_connect_class = 389,            /* connect_class  */
  YYSYMBOL_kill_entry = 390,               /* kill_entry  */
  YYSYMBOL_391_20 = 391,                   /* $@20  */
  YYSYMBOL_kill_items = 392,               /* kill_items  */
  YYSYMBOL_kill_item = 393,                /* kill_item  */
  YYSYMBOL_kill_user = 394,                /* kill_user  */
  YYSYMBOL_kill_reason = 395,              /* kill_reason  */
  YYSYMBOL_deny_entry = 396,               /* deny_entry  */
  YYSYMBOL_397_21 = 397,                   /* $@21  */
  YYSYMBOL_deny_items = 398,               /* deny_items  */
  YYSYMBOL_deny_item = 399,                /* deny_item  */
  YYSYMBOL_deny_ip = 400,                  /* deny_ip  */
  YYSYMBOL_deny_reason = 401,              /* deny_reason  */
  YYSYMBOL_exempt_entry = 402,             /* exempt_entry  */
  YYSYMBOL_exempt_items = 403,             /* exempt_items  */
  YYSYMBOL_exempt_item = 404,              /* exempt_item  */
  YYSYMBOL_exempt_ip = 405,                /* exempt_ip  */
  YYSYMBOL_gecos_entry = 406,              /* gecos_entry  */
  YYSYMBOL_407_22 = 407,                   /* $@22  */
  YYSYMBOL_gecos_items = 408,              /* gecos_items  */
  YYSYMBOL_gecos_item = 409,               /* gecos_item  */
  YYSYMBOL_gecos_name = 410,               /* gecos_name  */
  YYSYMBOL_gecos_reason = 411,             /* gecos_reason  */
  YYSYMBOL_general_entry = 412,            /* general_entry  */
  YYSYMBOL_general_items = 413,            /* general_items  */
  YYSYMBOL_general_item = 414,             /* general_item  */
  YYSYMBOL_general_away_count = 415,       /* general_away_count  */
  YYSYMBOL_general_away_time = 416,        /* general_away_time  */
  YYSYMBOL_general_max_monitor = 417,      /* general_max_monitor  */
  YYSYMBOL_general_whowas_history_length = 418, /* general_whowas_history_length  */
  YYSYMBOL_general_dline_min_cidr = 419,   /* general_dline_min_cidr  */
  YYSYMBOL_general_dline_min_cidr6 = 420,  /* general_dline_min_cidr6  */
  YYSYMBOL_general_kline_min_cidr = 421,   /* general_kline_min_cidr  */
  YYSYMBOL_general_kline_min_cidr6 = 422,  /* general_kline_min_cidr6  */
  YYSYMBOL_general_kill_chase_time_limit = 423, /* general_kill_chase_time_limit  */
  YYSYMBOL_general_max_nick_time = 424,    /* general_max_nick_time  */
  YYSYMBOL_general_max_nick_changes = 425, /* general_max_nick_changes  */
  YYSYMBOL_general_max_accept = 426,       /* general_max_accept  */
  YYSYMBOL_general_max_away_length = 427,  /* general_max_away_length  */
  YYSYMBOL_general_anti_spam_exit_message_time = 428, /* general_anti_spam_exit_message_time  */
  YYSYMBOL_general_ts_warn_delta = 429,    /* general_ts_warn_delta  */
  YYSYMBOL_general_ts_max_delta = 430,     /* general_ts_max_delta  */
  YYSYMBOL_general_invisible_on_connect = 431, /* general_invisible_on_connect  */
  YYSYMBOL_general_warn_no_connect_block = 432, /* general_warn_no_connect_block  */
  YYSYMBOL_general_stats_e_disabled = 433, /* general_stats_e_disabled  */
  YYSYMBOL_general_stats_u_oper_only = 434, /* general_stats_u_oper_only  */
  YYSYMBOL_general_pace_wait = 435,        /* general_pace_wait  */
  YYSYMBOL_general_caller_id_wait = 436,   /* general_caller_id_wait  */
  YYSYMBOL_general_opers_bypass_callerid = 437, /* general_opers_bypass_callerid  */
  YYSYMBOL_general_pace_wait_simple = 438, /* general_pace_wait_simple  */
  YYSYMBOL_general_short_motd = 439,       /* general_short_motd  */
  YYSYMBOL_general_specials_in_ident = 440, /* general_specials_in_ident  */
  YYSYMBOL_general_max_targets = 441,      /* general_max_targets  */
  YYSYMBOL_general_ping_cookie = 442,      /* general_ping_cookie  */
  YYSYMBOL_general_disable_ident = 443,    /* general_disable_ident  */
  YYSYMBOL_general_disable_dns = 444,      /* general_disable_dns  */
  YYSYMBOL_general_throttle_count = 445,   /* general_throttle_count  */
  YYSYMBOL_general_throttle_time = 446,    /* general_throttle_time  */
  YYSYMBOL_general_oper_umodes = 447,      /* general_oper_umodes  */
  YYSYMBOL_general_min_nonwildcard = 448,  /* general_min_nonwildcard  */
  YYSYMBOL_general_min_nonwildcard_simple = 449, /* general_min_nonwildcard_simple  */
  YYSYMBOL_general_default_floodcount = 450, /* general_default_floodcount  */
  YYSYMBOL_general_default_floodtime = 451, /* general_default_floodtime  */
  YYSYMBOL_general_registration_timeout = 452, /* general_registration_timeout  */
  YYSYMBOL_general_sasl_service = 453,     /* general_sasl_service  */
  YYSYMBOL_cloak_entry = 454,              /* cloak_entry  */
  YYSYMBOL_cloak_items = 455,              /* cloak_items  */
  YYSYMBOL_cloak_item = 456,               /* cloak_item  */
  YYSYMBOL_cloak_enabled = 457,            /* cloak_enabled  */
  YYSYMBOL_cloak_cidr_len_ipv4 = 458,      /* cloak_cidr_len_ipv4  */
  YYSYMBOL_cloak_cidr_len_ipv6 = 459,      /* cloak_cidr_len_ipv6  */
  YYSYMBOL_cloak_num_bits = 460,           /* cloak_num_bits  */
  YYSYMBOL_cloak_secret = 461,             /* cloak_secret  */
  YYSYMBOL_cloak_suffix = 462,             /* cloak_suffix  */
  YYSYMBOL_channel_entry = 463,            /* channel_entry  */
  YYSYMBOL_channel_items = 464,            /* channel_items  */
  YYSYMBOL_channel_item = 465,             /* channel_item  */
  YYSYMBOL_channel_disable_fake_channels = 466, /* channel_disable_fake_channels  */
  YYSYMBOL_channel_invite_client_count = 467, /* channel_invite_client_count  */
  YYSYMBOL_channel_invite_client_time = 468, /* channel_invite_client_time  */
  YYSYMBOL_channel_invite_delay_channel = 469, /* channel_invite_delay_channel  */
  YYSYMBOL_channel_invite_expire_time = 470, /* channel_invite_expire_time  */
  YYSYMBOL_channel_knock_client_count = 471, /* channel_knock_client_count  */
  YYSYMBOL_channel_knock_client_time = 472, /* channel_knock_client_time  */
  YYSYMBOL_channel_knock_delay_channel = 473, /* channel_knock_delay_channel  */
  YYSYMBOL_channel_max_channels = 474,     /* channel_max_channels  */
  YYSYMBOL_channel_max_invites = 475,      /* channel_max_invites  */
  YYSYMBOL_channel_max_bans = 476,         /* channel_max_bans  */
  YYSYMBOL_channel_max_bans_large = 477,   /* channel_max_bans_large  */
  YYSYMBOL_channel_max_kick_length = 478,  /* channel_max_kick_length  */
  YYSYMBOL_channel_max_topic_length = 479, /* channel_max_topic_length  */
  YYSYMBOL_channel_default_join_flood_count = 480, /* channel_default_join_flood_count  */
  YYSYMBOL_channel_default_join_flood_time = 481, /* channel_default_join_flood_time  */
  YYSYMBOL_serverhide_entry = 482,         /* serverhide_entry  */
  YYSYMBOL_serverhide_items = 483,         /* serverhide_items  */
  YYSYMBOL_serverhide_item = 484,          /* serverhide_item  */
  YYSYMBOL_serverhide_flatten_links = 485, /* serverhide_flatten_links  */
  YYSYMBOL_serverhide_flatten_links_delay = 486, /* serverhide_flatten_links_delay  */
  YYSYMBOL_serverhide_flatten_links_file = 487, /* serverhide_flatten_links_file  */
  YYSYMBOL_serverhide_disable_remote_commands = 488, /* serverhide_disable_remote_commands  */
  YYSYMBOL_serverhide_hide_servers = 489,  /* serverhide_hide_servers  */
  YYSYMBOL_serverhide_hide_services = 490, /* serverhide_hide_services  */
  YYSYMBOL_serverhide_hidden_name = 491,   /* serverhide_hidden_name  */
  YYSYMBOL_serverhide_hidden = 492         /* serverhide_hidden  */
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
#define YYLAST   1147

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  214
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  279
/* YYNRULES -- Number of rules.  */
#define YYNRULES  579
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  1185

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
       0,   428,   428,   429,   432,   433,   434,   435,   436,   437,
     438,   439,   440,   441,   442,   443,   444,   445,   446,   447,
     448,   449,   450,   451,   452,   453,   454,   455,   456,   457,
     461,   470,   472,   472,   481,   488,   500,   501,   502,   503,
     504,   507,   516,   518,   518,   527,   534,   546,   547,   548,
     549,   550,   551,   552,   555,   570,   585,   597,   603,   605,
     610,   613,   618,   621,   630,   632,   632,   633,   634,   635,
     636,   637,   638,   639,   640,   641,   642,   643,   644,   647,
     656,   665,   679,   693,   703,   717,   726,   749,   772,   781,
     791,   793,   793,   794,   795,   796,   797,   799,   808,   817,
     831,   830,   848,   848,   849,   849,   849,   851,   857,   868,
     867,   902,   902,   903,   903,   903,   903,   903,   905,   911,
     917,   923,   946,   947,   947,   949,   949,   950,   952,   962,
     962,   975,   976,   978,   978,   979,   979,   981,   989,   992,
     998,   997,  1003,  1007,  1011,  1015,  1019,  1023,  1027,  1031,
    1042,  1041,  1103,  1103,  1104,  1105,  1106,  1107,  1108,  1109,
    1110,  1111,  1112,  1113,  1114,  1116,  1122,  1128,  1134,  1140,
    1151,  1157,  1168,  1174,  1181,  1180,  1186,  1186,  1187,  1191,
    1195,  1199,  1203,  1207,  1211,  1215,  1219,  1223,  1227,  1231,
    1235,  1239,  1243,  1247,  1251,  1255,  1259,  1263,  1267,  1271,
    1275,  1279,  1283,  1287,  1291,  1295,  1299,  1310,  1309,  1352,
    1352,  1353,  1354,  1355,  1356,  1357,  1358,  1359,  1360,  1361,
    1362,  1363,  1364,  1366,  1372,  1378,  1384,  1390,  1396,  1402,
    1408,  1415,  1421,  1427,  1437,  1436,  1443,  1442,  1447,  1447,
    1448,  1452,  1456,  1460,  1466,  1466,  1467,  1467,  1467,  1467,
    1467,  1469,  1469,  1471,  1471,  1473,  1477,  1483,  1489,  1500,
    1499,  1555,  1555,  1556,  1557,  1558,  1559,  1560,  1561,  1562,
    1564,  1570,  1576,  1582,  1594,  1593,  1599,  1599,  1601,  1605,
    1609,  1613,  1617,  1621,  1625,  1629,  1633,  1639,  1654,  1653,
    1676,  1676,  1677,  1677,  1677,  1677,  1679,  1685,  1691,  1701,
    1703,  1703,  1704,  1704,  1706,  1723,  1722,  1745,  1745,  1746,
    1746,  1746,  1746,  1748,  1754,  1774,  1773,  1779,  1779,  1780,
    1784,  1788,  1792,  1796,  1800,  1804,  1808,  1812,  1816,  1820,
    1831,  1830,  1849,  1849,  1850,  1850,  1850,  1852,  1859,  1858,
    1864,  1864,  1865,  1869,  1873,  1877,  1881,  1885,  1889,  1893,
    1897,  1901,  1912,  1911,  1967,  1967,  1968,  1969,  1970,  1971,
    1972,  1973,  1974,  1975,  1976,  1977,  1978,  1979,  1980,  1981,
    1982,  1983,  1985,  1991,  1997,  2003,  2009,  2015,  2028,  2041,
    2047,  2053,  2057,  2064,  2063,  2068,  2068,  2069,  2073,  2079,
    2090,  2096,  2102,  2113,  2112,  2137,  2137,  2138,  2138,  2138,
    2140,  2160,  2171,  2170,  2193,  2193,  2194,  2194,  2194,  2196,
    2202,  2212,  2214,  2214,  2215,  2215,  2217,  2231,  2230,  2249,
    2249,  2250,  2250,  2250,  2252,  2258,  2268,  2270,  2270,  2271,
    2272,  2273,  2274,  2275,  2276,  2277,  2278,  2279,  2280,  2281,
    2282,  2283,  2284,  2285,  2286,  2287,  2288,  2289,  2290,  2291,
    2292,  2293,  2294,  2295,  2296,  2297,  2298,  2299,  2300,  2301,
    2302,  2303,  2304,  2305,  2306,  2307,  2308,  2309,  2310,  2313,
    2318,  2323,  2328,  2333,  2338,  2343,  2348,  2353,  2358,  2363,
    2368,  2373,  2381,  2386,  2391,  2396,  2401,  2406,  2411,  2416,
    2421,  2426,  2431,  2436,  2441,  2446,  2451,  2456,  2461,  2466,
    2471,  2476,  2485,  2490,  2495,  2500,  2505,  2510,  2534,  2536,
    2536,  2537,  2538,  2539,  2540,  2541,  2542,  2543,  2545,  2557,
    2566,  2575,  2584,  2594,  2608,  2610,  2610,  2611,  2612,  2613,
    2614,  2615,  2616,  2617,  2618,  2619,  2620,  2621,  2622,  2623,
    2624,  2625,  2626,  2627,  2629,  2634,  2639,  2644,  2649,  2654,
    2659,  2664,  2669,  2674,  2679,  2684,  2689,  2707,  2715,  2720,
    2729,  2731,  2731,  2732,  2733,  2734,  2735,  2736,  2737,  2738,
    2739,  2740,  2742,  2748,  2754,  2763,  2769,  2775,  2781,  2790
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
  "':'", "','", "'{'", "$accept", "conf", "conf_item", "timespec",
  "time_components", "time_component", "time_unit", "sizespec",
  "size_components", "size_component", "size_unit", "port_number",
  "module_base_path_entry", "loadmodule_entry", "module_string",
  "module_attributes", "module_attributes_items", "module_attributes_item",
  "serverinfo_entry", "serverinfo_items", "serverinfo_item",
  "serverinfo_tls_certificate_file", "serverinfo_tls_private_key_file",
  "serverinfo_name", "serverinfo_sid", "serverinfo_description",
  "serverinfo_network_name", "serverinfo_network_description",
  "serverinfo_default_max_clients", "serverinfo_max_nick_length",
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

#define YYPACT_NINF (-638)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-130)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
    -638,   572,  -638,  -179,  -201,  -192,  -638,  -189,  -638,  -638,
    -172,  -638,  -167,  -638,  -638,  -638,  -157,  -191,  -638,  -638,
    -638,  -158,  -133,  -638,  -127,  -638,  -115,  -638,  -638,  -638,
    -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,
    -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,
    -638,  -638,  -638,  -638,  -638,   287,   671,   -88,   492,   -86,
     -84,    10,   -74,   349,   -48,   -42,   -25,  -638,  -116,  -157,
     -20,   -17,    30,   562,   368,    48,    72,    54,     7,    73,
      37,    36,    69,    80,    66,  -638,  -638,  -638,  -638,  -638,
      86,    87,    89,    92,    97,    98,   100,   105,   106,   107,
     115,   126,   128,   136,   137,   138,   118,  -638,  -638,  -638,
    -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,
    -638,  -638,  -638,  -638,   608,  -638,   141,   146,   149,   150,
     158,   160,    15,  -638,  -638,  -638,  -638,  -638,  -638,  -638,
     507,     9,  -638,   162,    44,  -638,  -638,   190,  -638,   164,
     167,   168,   180,   184,   188,   189,   191,   193,   194,   200,
     207,   208,   210,   211,   212,   221,   222,   223,   228,   230,
     231,   232,   237,   240,   244,   245,   248,   251,   253,   255,
     256,   259,   263,   267,   271,   272,   273,   275,    19,  -638,
    -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,
    -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,
    -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,
    -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,   258,
      34,   303,  -102,    77,    95,   257,   305,    51,  -638,   276,
     280,   282,   284,   286,   291,   297,   299,    14,  -638,  -638,
    -638,  -638,  -638,  -638,  -638,  -638,  -638,   133,   301,   304,
     308,   310,   311,   320,   321,   323,   327,   330,   331,   144,
    -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,
    -638,  -638,   165,   157,   334,    32,  -638,  -638,  -638,   102,
     186,  -638,   335,    56,  -638,  -638,   127,  -638,   109,   195,
     262,   227,  -638,   249,  -153,   268,   306,  -153,  -153,  -153,
     340,  -153,  -153,   345,   348,   353,   357,   358,   364,   366,
    -638,   367,   346,   369,   371,   372,   373,   375,   376,   377,
     378,   381,   383,   131,  -638,  -638,  -638,  -638,  -638,  -638,
    -638,  -638,  -638,  -638,  -638,  -638,   391,   395,   393,   396,
     389,   400,   402,  -638,   403,   406,   413,   414,   418,   423,
     426,  -638,   428,   429,   432,   433,   436,   438,   439,   440,
     155,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,
    -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,   447,   448,
      75,  -638,  -638,  -638,   454,   452,  -638,  -638,   453,   455,
      67,  -638,  -638,  -638,  -153,   460,  -153,  -153,   462,  -153,
     477,   488,   468,   469,   494,  -153,   473,   474,   475,   476,
     479,   482,  -153,   484,   487,   489,   493,   499,  -153,  -153,
     508,  -153,   495,   516,   498,   524,   525,   504,  -153,  -153,
    -153,   528,   510,   506,  -638,   513,   517,   518,  -638,   519,
     520,   522,   225,  -638,  -638,  -638,  -638,  -638,  -638,  -638,
    -638,   523,   530,    33,  -638,  -638,  -638,   514,   532,   533,
    -638,   534,  -638,    22,  -638,  -638,  -638,  -638,  -638,  -638,
     503,  -638,  -638,  -638,   515,   536,   538,   104,  -638,  -638,
    -638,   541,   543,   545,  -638,   546,   547,   548,   549,   555,
     556,   557,   130,  -638,  -638,  -638,  -638,  -638,  -638,  -638,
    -638,  -638,  -638,  -638,   560,   559,   563,   564,    35,  -638,
    -638,  -638,  -638,   585,   587,  -153,   570,   591,   574,   592,
     595,   573,  -638,  -638,   511,   577,   598,   579,   578,   581,
     582,   583,   584,   586,   588,   589,  -638,   590,   580,  -638,
      78,  -638,  -638,  -638,  -638,   607,   593,  -638,   183,   594,
     596,   597,   599,   600,    59,  -638,  -638,  -638,  -638,  -638,
     603,   604,  -638,   605,   601,  -638,   606,    82,  -638,  -638,
    -638,  -638,   609,   610,   611,  -638,   612,   243,   243,   613,
    -132,  -638,   614,   615,   616,   617,   618,   619,   620,   621,
     622,   623,   624,   625,   626,   627,  -638,  -638,   629,   630,
     631,   632,   635,   634,   636,   637,  -153,  -118,  -118,   638,
    -638,   639,   640,   641,   642,   643,   644,  -638,  -638,   648,
     -56,   649,   657,   650,   651,   647,   653,   654,   655,  -153,
     656,   658,  -153,   659,   652,  -638,   660,   661,   662,  -638,
     663,  -638,   664,   667,   665,  -638,   666,   668,   669,   670,
     672,   673,   674,   675,   676,   677,   678,   679,   680,   681,
     682,   683,   684,   685,   686,   687,   688,   689,   690,   691,
     692,   693,   694,   695,   696,   697,   698,   699,   700,   701,
     702,   703,   704,   705,   706,  -638,  -638,   710,   731,   707,
     713,   714,   715,   716,  -638,   717,   718,   719,  -638,  -638,
     720,   721,   711,   655,   722,  -638,  -102,  -638,   723,   724,
     725,  -638,  -638,   726,   747,   727,   729,   730,   733,   734,
     751,   735,   736,   737,  -638,  -638,   738,   739,   741,   740,
    -638,   742,   743,   744,   745,   746,   748,   749,   750,  -638,
     752,   753,   754,   755,   756,   757,   758,   759,   760,   761,
     762,  -638,  -638,   766,   732,   764,  -638,   765,  -638,    93,
    -638,   769,   770,   771,   772,   773,  -638,   774,  -638,  -638,
     775,   768,   778,   776,  -638,  -638,  -638,  -638,  -638,  -638,
    -638,  -638,  -638,  -638,  -638,  -638,  -638,   243,  -638,  -638,
    -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,
    -638,  -638,  -638,   777,   779,   780,   781,   782,   783,   784,
     785,   786,   512,   512,   787,   -60,  -638,   788,  -638,  -638,
    -638,  -638,  -638,  -638,  -638,   789,   790,   791,   792,   793,
     794,   795,    -2,   796,   797,  -638,   798,   799,   800,   801,
     802,   803,  -638,   804,   805,  -638,  -638,   806,   807,  -638,
    -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,
    -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,
    -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,
    -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,   808,
     809,   486,   810,   811,   812,  -638,   813,   814,  -638,   815,
     816,   236,   830,   602,  -638,  -638,  -638,   818,   819,  -638,
     820,   821,   387,   822,   823,   824,   825,   826,   827,   828,
    -638,   829,   831,   832,  -638,  -638,  -638,  -638,  -638,  -638,
    -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,
    -638,  -638,  -638,  -638,   833,   471,  -638,  -638,   834,   835,
     836,  -638,    84,  -638,  -638,  -638,  -638,   839,   840,   841,
     842,  -638,  -638,   843,   505,   844,  -638,  -638,  -638,  -638,
    -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,
    -638,  -638,  -638,  -638,  -638,  -638,   512,  -638,  -638,  -638,
    -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -199,  -638,
    -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,
    -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,
    -638,  -638,  -638,  -194,  -638,  -638,  -638,  -638,  -638,  -638,
    -638,  -638,  -638,  -638,  -638,  -638,  -186,  -638,   655,   655,
     845,  -638,  -638,  -638,  -638,  -638,   846,  -638,   847,  -638,
     848,   849,  -638,   850,  -638,   851,   852,  -638,  -638,   853,
    -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,
    -168,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,
    -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,
    -638,  -638,  -638,  -161,  -638,  -638,   838,  -164,   855,   858,
    -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,
    -638,  -638,  -638,  -638,  -638,  -638,  -638,  -121,  -638,  -638,
    -638,    -2,  -638,   486,  -638,   236,  -638,  -638,  -638,   817,
     907,   909,   923,   708,   920,   925,   936,  -638,   387,  -638,
     471,   860,   861,   862,   246,  -638,  -638,   505,  -638,  -638,
    -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,
    -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,
    -638,  -638,   863,  -638,  -638
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int16 yydefact[] =
{
       2,     0,     1,     0,     0,     0,   207,     0,   352,   402,
       0,   417,     0,   259,   393,   234,     0,     0,   100,   150,
     288,     0,     0,   330,     0,   109,     0,   305,     3,     4,
       5,    14,     6,    26,    27,     7,     8,    11,    12,    13,
      16,    17,    18,    19,    20,    21,    22,    23,    25,    24,
      10,     9,    15,    28,    29,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,    57,    58,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,    92,    93,    95,    94,   543,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   526,   542,   529,
     530,   531,   532,   533,   534,   535,   536,   537,   527,   528,
     538,   539,   540,   541,     0,   517,     0,     0,     0,     0,
       0,     0,     0,   510,   511,   512,   513,   514,   515,   516,
       0,     0,   415,     0,     0,   413,   414,     0,   468,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   428,
     429,   430,   465,   434,   460,   461,   462,   463,   438,   431,
     432,   433,   447,   435,   436,   437,   439,   440,   464,   442,
     443,   449,   450,   444,   445,   441,   446,   457,   458,   459,
     455,   456,   448,   453,   454,   451,   452,   466,   467,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   571,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   562,   563,
     564,   565,   566,   567,   568,   570,   569,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
      66,    77,    75,    67,    76,    69,    70,    71,    72,    73,
      74,    68,     0,     0,     0,     0,   124,   125,   126,     0,
       0,   303,     0,     0,   301,   302,     0,    96,     0,     0,
       0,     0,    91,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     525,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   210,   211,   214,   216,   217,   218,
     219,   220,   221,   212,   213,   215,     0,     0,     0,     0,
       0,     0,     0,   509,     0,     0,     0,     0,     0,     0,
       0,   383,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   355,   356,   357,   358,   359,   360,   361,   362,   363,
     365,   364,   366,   370,   367,   368,   369,   408,     0,     0,
       0,   405,   406,   407,     0,     0,   412,   423,     0,     0,
       0,   420,   421,   422,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   427,     0,     0,     0,   274,     0,
       0,     0,     0,   262,   263,   264,   265,   268,   266,   267,
     399,     0,     0,     0,   396,   397,   398,     0,     0,     0,
     236,     0,   247,     0,   245,   246,   248,   249,    63,    62,
      59,    61,    56,    55,     0,     0,     0,     0,   103,   104,
     105,     0,     0,     0,   174,     0,     0,     0,     0,     0,
       0,     0,     0,   153,   154,   155,   156,   157,   160,   161,
     162,   159,   158,   163,     0,     0,     0,     0,     0,   291,
     292,   293,   294,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   561,    78,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,    65,     0,     0,   338,
       0,   333,   334,   335,   127,     0,     0,   123,     0,     0,
       0,     0,     0,     0,     0,   112,   113,   115,   114,   116,
       0,     0,   300,     0,     0,   315,     0,     0,   308,   309,
     310,   311,     0,     0,     0,    90,     0,     0,    30,     0,
      31,    32,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   524,   222,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     209,     0,     0,     0,     0,     0,     0,   508,   371,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   354,     0,     0,     0,   404,
       0,   411,     0,     0,     0,   419,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   426,   269,     0,     0,     0,
       0,     0,     0,     0,   261,     0,     0,     0,   395,   250,
       0,     0,     0,     0,     0,   244,     0,   106,     0,     0,
       0,   102,   164,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   152,   295,     0,     0,     0,     0,
     290,     0,     0,     0,     0,     0,     0,     0,     0,   560,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,    64,   336,     0,     0,     0,   332,     0,   122,     0,
     117,     0,     0,     0,     0,     0,   111,     0,   299,   312,
       0,     0,     0,     0,   307,    99,    98,    97,   558,    36,
      37,    38,    39,    40,    35,    34,   559,     0,    33,   544,
     545,   546,   547,   548,   549,   550,   551,   554,   555,   552,
     553,   556,   557,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,    41,     0,    42,    43,     0,   208,   519,
     520,   518,   521,   522,   523,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,    54,     0,     0,     0,     0,
       0,     0,   353,     0,     0,   403,   416,     0,     0,   418,
     482,   469,   470,   490,   504,   505,   498,   497,   473,   474,
     485,   477,   475,   476,   480,   481,   471,   479,   478,   495,
     502,   503,   501,   491,   489,   492,   496,   506,   507,   493,
     494,   487,   488,   499,   500,   484,   483,   486,   472,     0,
       0,     0,     0,     0,     0,   260,     0,     0,   394,     0,
       0,     0,   255,   251,   254,   235,    60,     0,     0,   101,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     151,     0,     0,     0,   289,   575,   572,   573,   574,   579,
     578,   576,   577,    86,    83,    89,    82,    87,    88,    81,
      85,    84,    79,    80,     0,     0,   331,   128,     0,     0,
       0,   140,     0,   132,   133,   135,   134,     0,     0,     0,
       0,   110,   304,     0,     0,     0,   306,   231,   232,   227,
     228,   223,   233,   226,   225,   224,    47,    48,    49,    50,
      51,    52,    53,    46,    45,   229,     0,    44,   230,   378,
     381,   382,   392,   389,   373,   390,   387,   388,     0,   386,
     391,   372,   380,   375,   377,   376,   374,   379,   409,   410,
     424,   425,   272,   273,   282,   278,   279,   281,   286,   283,
     284,   285,   280,     0,   277,   271,   287,   270,   401,   400,
     258,   257,   242,   243,   241,   240,     0,   239,     0,     0,
       0,   107,   108,   172,   169,   194,     0,   204,   181,   190,
       0,   179,   184,     0,   199,     0,   193,   197,   202,   183,
     186,   195,   196,   191,   198,   187,   203,   189,   185,   188,
       0,   177,   165,   167,   173,   170,   171,   166,   168,   298,
     296,   297,   337,   342,   348,   351,   344,   350,   345,   349,
     347,   343,   346,     0,   341,   136,     0,     0,     0,     0,
     131,   119,   118,   120,   121,   313,   319,   325,   326,   329,
     321,   328,   322,   327,   324,   320,   323,     0,   318,   314,
     384,     0,   275,     0,   237,     0,   256,   253,   252,     0,
       0,     0,     0,     0,     0,     0,     0,   175,     0,   339,
       0,     0,     0,     0,     0,   130,   316,     0,   385,   276,
     238,   206,   180,   201,   178,   205,   200,   192,   182,   176,
     340,   137,   139,   138,   148,   147,   143,   145,   149,   146,
     142,   144,     0,   317,   141
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -638,  -638,  -638,  -305,  -638,   205,   209,  -618,  -638,   -26,
     -22,  -637,  -638,  -638,   878,  -638,  -638,    88,  -638,  -638,
     576,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,
    -638,  -638,  -638,  -638,   865,  -638,  -638,  -638,  -638,  -638,
    -638,   316,  -638,  -638,  -638,  -638,  -638,   241,  -638,  -638,
    -638,  -638,  -638,  -638,   837,  -638,  -638,  -638,  -638,  -147,
    -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,   365,  -638,
    -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,
    -638,  -280,  -638,  -638,  -638,   542,  -638,  -638,  -638,  -638,
    -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,
    -638,  -638,  -180,  -638,   628,  -638,  -638,  -638,   -90,  -638,
    -638,  -638,  -638,  -638,   527,  -638,  -638,  -638,  -638,  -638,
    -638,  -638,   -61,  -638,  -638,  -638,  -638,   558,  -638,  -638,
    -638,  -638,  -638,   854,  -638,  -638,  -638,  -638,   409,  -638,
    -638,  -638,  -638,  -638,   -83,  -638,  -638,  -638,   529,  -638,
    -638,  -638,  -638,   -77,  -638,  -638,  -638,   712,  -638,  -638,
    -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,
    -638,   -54,  -638,  -638,  -638,  -638,  -638,  -638,  -638,   633,
    -638,  -638,  -638,  -638,  -638,   709,  -638,  -638,  -638,  -638,
     931,  -638,  -638,  -638,  -638,   728,  -638,  -638,  -638,  -638,
     890,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,
    -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,
    -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,
    -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,
    -638,  -638,   948,  -638,  -638,  -638,  -638,  -638,  -638,  -638,
    -638,   975,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,
    -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638,
     856,  -638,  -638,  -638,  -638,  -638,  -638,  -638,  -638
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
       0,     1,    28,   589,   590,   591,   795,   824,   825,   826,
     994,   912,    29,    30,    68,   233,   480,   481,    31,   269,
     270,   271,   272,   273,   274,   275,   276,   277,   278,   279,
     280,   281,    32,    84,    85,    86,    87,    88,    33,    70,
     487,   488,   489,   490,    34,    77,   564,   565,   566,   567,
     568,   569,    35,   285,   286,   287,   288,   289,   962,   963,
     964,   965,   966,  1108,  1182,    36,    71,   502,   503,   504,
     505,   506,   507,   508,   509,   510,   511,   512,   513,   725,
    1080,  1081,    37,    57,   333,   334,   335,   336,   337,   338,
     339,   340,   341,   342,   343,   344,   345,    38,    66,   472,
     712,  1046,  1047,   473,   474,   475,  1050,   913,   914,   476,
     477,    39,    64,   452,   453,   454,   455,   456,   457,   458,
     699,  1033,  1034,   459,    40,    72,   518,   519,   520,   521,
     522,    41,   293,   294,   295,    42,    79,   577,   578,   579,
     580,   581,   781,  1127,  1128,    43,    75,   550,   551,   552,
     553,   764,  1103,  1104,    44,    59,   370,   371,   372,   373,
     374,   375,   376,   377,   378,   379,   380,   381,   382,   635,
    1008,  1009,   383,   384,   385,   386,    45,    65,   463,   464,
     465,   466,    46,    60,   390,   391,   392,   393,    47,   144,
     145,   146,    48,    62,   400,   401,   402,   403,    49,   188,
     189,   190,   191,   192,   193,   194,   195,   196,   197,   198,
     199,   200,   201,   202,   203,   204,   205,   206,   207,   208,
     209,   210,   211,   212,   213,   214,   215,   216,   217,   218,
     219,   220,   221,   222,   223,   224,   225,   226,   227,   228,
      50,   132,   133,   134,   135,   136,   137,   138,   139,    51,
     106,   107,   108,   109,   110,   111,   112,   113,   114,   115,
     116,   117,   118,   119,   120,   121,   122,   123,    52,   247,
     248,   249,   250,   251,   252,   253,   254,   255,   256
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
     827,   846,   594,   595,   596,  1006,   598,   599,   291,  1130,
     387,   142,    55,  1131,  1132,   238,   125,  1152,  1133,    69,
     148,    56,  1134,   467,    58,   149,  1135,   150,   151,    53,
      54,   478,   479,   283,   460,   460,   514,   152,   126,   127,
    1147,    61,   822,   823,  1148,   142,    63,  1149,    67,   153,
     154,  1150,   514,   587,   588,    73,   239,   291,   155,   156,
     559,   128,   157,   158,   240,   241,   242,    80,   397,   243,
     244,   245,   246,   283,   587,   797,   387,   388,   143,   547,
      74,   468,   159,   573,   515,   958,    76,  1156,   822,   823,
     469,  1157,   470,   160,   958,   232,   161,   162,    78,   656,
     515,   658,   659,    81,   661,   484,   163,   164,   836,   837,
     667,    82,   143,   165,   166,   292,   167,   674,   168,    89,
     516,   169,   170,   680,   681,   124,   683,   140,   573,   141,
     129,   491,   321,   690,   691,   692,   516,   389,   171,   147,
     172,   173,   174,   388,   175,   257,   822,   996,   176,   471,
      90,    91,   322,   323,   130,   492,   354,   177,   355,    92,
     356,   461,   461,   517,   292,   229,   547,   560,   178,   179,
     131,   230,   180,   181,    83,   398,  1007,   493,   258,   517,
     357,   259,    93,    94,    95,    96,   548,   559,   231,   485,
     574,   397,   959,   235,  -129,   399,   236,    97,    98,    99,
     494,   959,   358,   389,   260,   182,   183,   100,   101,   102,
     103,   104,   184,   185,   359,   261,   360,   561,   105,   186,
     743,   187,   324,   531,   352,   361,   445,   562,   443,   325,
     284,   714,   462,   462,  -129,   574,   563,   362,   495,   326,
     262,   556,   707,   237,   739,   297,   298,   327,   328,   329,
     446,   263,   264,   395,   496,   265,   266,   330,   484,   445,
     960,   282,  1042,   363,   558,   571,   486,   290,   775,   960,
     284,  1043,   447,   548,   549,   301,   654,   331,   575,   299,
     961,   576,   364,   446,   648,   482,   296,   765,    80,   961,
     300,   783,   365,  1109,   560,   448,   303,   304,   398,   305,
     366,   332,   306,   483,   467,   447,   491,   307,   308,   497,
     309,   821,   367,   720,   582,   310,   311,   312,   399,  1174,
     498,  1175,   499,   575,    81,   313,   576,   319,   448,   500,
     492,   501,    82,   267,   847,   268,   314,   850,   315,   733,
     619,   533,   485,   368,   561,   369,   316,   317,   318,   449,
     148,   346,   493,   545,   562,   149,   347,   150,   151,   348,
     349,   549,   468,   563,   644,   554,  1176,   152,   350,   257,
     351,   469,   394,   470,   404,   494,   450,   405,   406,   153,
     154,  1177,   449,   789,   790,   791,   792,   793,   155,   156,
     407,  1055,   157,   158,   408,    83,   769,  1056,   409,   410,
     583,   411,   258,   412,   413,   259,  1178,  1179,  1044,   450,
     414,  1136,   159,   495,  1045,  1057,  1058,   415,   416,   486,
     417,   418,   419,   160,   451,  1059,   161,   162,   260,   496,
     471,   420,   421,   422,   703,   585,   163,   164,   423,   261,
     424,   425,   426,   165,   166,  1180,   167,   427,   168,  1181,
     428,   169,   170,   592,   429,   430,   586,   451,   431,  1060,
    1061,   432,  1062,   433,   262,   434,   435,   584,   171,   436,
     172,   173,   174,   437,   175,   263,   264,   438,   176,   265,
     266,   439,   440,   441,   497,   442,   523,   177,  1063,  1153,
     524,  1064,   525,   125,   526,   498,   527,   499,   178,   179,
    1065,   528,   180,   181,   500,  1024,   501,   529,   354,   530,
     355,   534,   356,   593,   535,   126,   127,  1066,   536,  1067,
     537,   538,  1068,   986,   987,   988,   989,   990,   991,   992,
     539,   540,   357,   541,  1025,   182,   183,   542,   128,  1069,
     543,   544,   184,   185,   555,   570,  1093,   597,  1070,   186,
    1071,   187,   600,  1072,   358,   601,   608,   267,  1073,   268,
     602,  1074,  1026,   238,   603,   604,   359,  1075,   360,  1076,
    1077,   605,     2,     3,   606,   607,     4,   361,   623,   609,
    1116,   610,   611,   612,  1078,   613,   614,   615,   616,   362,
    1079,   617,     5,   618,   625,  1027,  1028,     6,   621,     7,
    1029,     8,   622,   624,   239,   626,  1094,   129,     9,   321,
     627,   628,   240,   241,   242,   363,   629,   243,   244,   245,
     246,    10,  1030,   630,   631,    11,    12,  1095,   632,   322,
     323,   130,  1096,   633,   364,  1117,   634,  1097,   636,   637,
    1118,    13,   638,   639,   365,    14,   640,   131,   641,   642,
     643,  1098,   366,  1099,  1100,    15,    16,   646,   647,   650,
     651,  1119,   662,   652,   367,   653,  1120,   657,  1101,   660,
    1031,  1121,    89,   663,  1102,   664,   665,    17,    18,   666,
     668,   669,   670,   671,   679,  1122,   672,  1123,  1124,   673,
    1032,   675,    19,   682,   676,   368,   677,   369,   678,   324,
     684,   685,  1125,    90,    91,   686,   325,    20,  1126,   687,
     688,   689,    92,   693,   695,   716,   326,   694,   750,    21,
      22,   696,   709,   717,   327,   328,   329,   697,   698,   700,
     701,    23,   702,   705,   330,    93,    94,    95,    96,    24,
     706,    25,   710,   711,   713,    26,   718,    27,   719,   722,
      97,    98,    99,   723,   331,   724,   726,   727,   728,   729,
     100,   101,   102,   103,   104,   730,   731,   732,   735,   736,
     741,   105,   742,   737,   738,   744,   745,   747,   332,   746,
     748,   749,   751,   752,   753,   754,   755,   756,   757,   758,
     763,   759,   767,   760,  1165,   798,   794,   761,   762,   997,
     993,   768,   770,   721,   916,   776,   771,   772,   777,   773,
     774,   780,   778,   779,  1049,  1110,   782,   785,   786,   787,
     788,   796,   799,   800,   801,   802,   803,   804,   805,   806,
     807,   808,   809,   810,   811,   812,   813,   814,   815,   816,
     817,   818,   839,   819,   820,   546,   828,   829,   830,   831,
     832,   833,   834,   835,   838,   840,   841,   842,   843,   844,
     852,   848,   845,   849,   851,   853,   854,   734,  1169,   857,
     855,   856,   858,   859,   860,   620,   861,   862,   863,  1161,
     864,   865,   866,   867,   868,   869,   870,   871,   872,   873,
     874,   875,   876,   877,   878,   879,   880,   881,   882,   883,
     884,   885,   886,   887,   888,   889,   890,   891,   892,   893,
     894,   895,   896,   897,   898,   899,   900,   901,   902,   903,
     904,   911,   906,   907,   905,   909,   910,   908,   917,   918,
     915,   920,   921,   919,   923,   924,   927,   922,   925,   926,
     928,   929,   955,   931,   932,   930,   933,   234,   934,   302,
     935,   936,   937,   938,   939,  1160,   940,   941,   942,  1137,
     943,   944,   945,   946,   947,   948,   949,   950,   951,   952,
     953,   954,   956,   957,   967,   968,   969,   970,   974,   704,
     973,   971,   972,   975,   976,   977,   784,   978,   979,   980,
     981,   982,   983,   984,   985,   995,   998,   999,  1000,  1001,
    1002,  1003,  1004,  1005,  1010,  1011,  1012,  1013,  1014,  1015,
    1016,  1017,  1018,  1019,  1020,  1021,  1022,  1023,  1035,  1036,
    1037,  1038,  1039,  1040,  1041,  1048,  1051,  1052,  1053,  1054,
    1082,  1083,  1084,  1085,  1086,  1087,  1088,  1089,  1162,  1090,
    1091,  1092,  1105,  1151,  1163,  1106,  1107,  1111,  1112,  1113,
    1114,  1115,  1129,  1138,  1164,  1166,  1167,  1139,  1140,  1141,
    1142,  1143,  1144,  1145,  1146,  1154,  1155,  1168,  1171,  1172,
    1173,  1184,  1159,  1170,  1183,   396,   740,  1158,   444,   766,
     353,   320,   645,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   708,     0,     0,   649,
       0,   715,     0,   532,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   557,     0,     0,     0,     0,     0,   655,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   572
};

static const yytype_int16 yycheck[] =
{
     618,   638,   307,   308,   309,     7,   311,   312,     1,   208,
       1,     1,   213,   212,   208,     1,     1,   181,   212,   210,
       1,   213,   208,     1,   213,     6,   212,     8,     9,   208,
     209,   133,   134,     1,     1,     1,     1,    18,    23,    24,
     208,   213,   206,   207,   212,     1,   213,   208,   205,    30,
      31,   212,     1,   206,   207,   213,    42,     1,    39,    40,
       1,    46,    43,    44,    50,    51,    52,     1,     1,    55,
      56,    57,    58,     1,   206,   207,     1,    68,    68,     1,
     213,    59,    63,     1,    49,     1,   213,   208,   206,   207,
      68,   212,    70,    74,     1,   211,    77,    78,   213,   404,
      49,   406,   407,    37,   409,     1,    87,    88,   164,   165,
     415,    45,    68,    94,    95,   108,    97,   422,    99,     1,
      85,   102,   103,   428,   429,   213,   431,   213,     1,   213,
     115,     1,     1,   438,   439,   440,    85,   128,   119,   213,
     121,   122,   123,    68,   125,     1,   206,   207,   129,   127,
      32,    33,    21,    22,   139,    25,     1,   138,     3,    41,
       5,   128,   128,   128,   108,   213,     1,   108,   149,   150,
     155,   213,   153,   154,   108,   108,   178,    47,    34,   128,
      25,    37,    64,    65,    66,    67,   108,     1,   213,    85,
     108,     1,   108,   213,   162,   128,   213,    79,    80,    81,
      70,   108,    47,   128,    60,   186,   187,    89,    90,    91,
      92,    93,   193,   194,    59,    71,    61,   158,   100,   200,
     525,   202,    91,   209,   209,    70,     1,   168,   209,    98,
     198,   209,   199,   199,   162,   108,   177,    82,   108,   108,
      96,   209,   209,   213,   209,   208,   210,   116,   117,   118,
      25,   107,   108,   209,   124,   111,   112,   126,     1,     1,
     176,   213,    26,   108,   162,   209,   162,   213,   209,   176,
     198,    35,    47,   108,   196,   209,   209,   146,   196,   210,
     196,   199,   127,    25,   209,   208,   213,   209,     1,   196,
     210,   209,   137,   209,   108,    70,   210,   210,   108,   210,
     145,   170,   210,   208,     1,    47,     1,   210,   210,   179,
     210,   616,   157,   209,   205,   210,   210,   210,   128,    73,
     190,    75,   192,   196,    37,   210,   199,   209,    70,   199,
      25,   201,    45,   189,   639,   191,   210,   642,   210,   209,
     209,   208,    85,   188,   158,   190,   210,   210,   210,   124,
       1,   210,    47,   209,   168,     6,   210,     8,     9,   210,
     210,   196,    59,   177,   209,   208,   120,    18,   210,     1,
     210,    68,   210,    70,   210,    70,   151,   210,   210,    30,
      31,   135,   124,   140,   141,   142,   143,   144,    39,    40,
     210,     4,    43,    44,   210,   108,   213,    10,   210,   210,
     205,   210,    34,   210,   210,    37,   160,   161,   172,   151,
     210,  1048,    63,   108,   178,    28,    29,   210,   210,   162,
     210,   210,   210,    74,   199,    38,    77,    78,    60,   124,
     127,   210,   210,   210,   209,   208,    87,    88,   210,    71,
     210,   210,   210,    94,    95,   199,    97,   210,    99,   203,
     210,   102,   103,   185,   210,   210,   207,   199,   210,    72,
      73,   210,    75,   210,    96,   210,   210,   205,   119,   210,
     121,   122,   123,   210,   125,   107,   108,   210,   129,   111,
     112,   210,   210,   210,   179,   210,   210,   138,   101,  1107,
     210,   104,   210,     1,   210,   190,   210,   192,   149,   150,
     113,   210,   153,   154,   199,    19,   201,   210,     1,   210,
       3,   210,     5,   207,   210,    23,    24,   130,   210,   132,
     210,   210,   135,    11,    12,    13,    14,    15,    16,    17,
     210,   210,    25,   210,    48,   186,   187,   210,    46,   152,
     210,   210,   193,   194,   210,   210,    75,   207,   161,   200,
     163,   202,   207,   166,    47,   207,   210,   189,   171,   191,
     207,   174,    76,     1,   207,   207,    59,   180,    61,   182,
     183,   207,     0,     1,   208,   208,     4,    70,   185,   210,
      75,   210,   210,   210,   197,   210,   210,   210,   210,    82,
     203,   210,    20,   210,   205,   109,   110,    25,   207,    27,
     114,    29,   207,   207,    42,   205,   135,   115,    36,     1,
     208,   208,    50,    51,    52,   108,   210,    55,    56,    57,
      58,    49,   136,   210,   210,    53,    54,   156,   210,    21,
      22,   139,   161,   210,   127,   130,   210,   166,   210,   210,
     135,    69,   210,   210,   137,    73,   210,   155,   210,   210,
     210,   180,   145,   182,   183,    83,    84,   210,   210,   205,
     208,   156,   185,   210,   157,   210,   161,   207,   197,   207,
     184,   166,     1,   185,   203,   207,   207,   105,   106,   185,
     207,   207,   207,   207,   185,   180,   207,   182,   183,   207,
     204,   207,   120,   185,   207,   188,   207,   190,   205,    91,
     205,   185,   197,    32,    33,   207,    98,   135,   203,   185,
     185,   207,    41,   185,   208,   212,   108,   207,   207,   147,
     148,   208,   208,   208,   116,   117,   118,   210,   210,   210,
     210,   159,   210,   210,   126,    64,    65,    66,    67,   167,
     210,   169,   210,   210,   210,   173,   210,   175,   210,   208,
      79,    80,    81,   210,   146,   210,   210,   210,   210,   210,
      89,    90,    91,    92,    93,   210,   210,   210,   208,   210,
     185,   100,   185,   210,   210,   205,   185,   185,   170,   205,
     185,   208,   205,   185,   205,   207,   205,   205,   205,   205,
     210,   205,   185,   205,    86,   590,   587,   208,   208,   825,
     822,   208,   208,   487,   716,   564,   210,   210,   205,   210,
     210,   210,   208,   208,   212,   962,   210,   208,   208,   208,
     208,   208,   208,   208,   208,   208,   208,   208,   208,   208,
     208,   208,   208,   208,   208,   208,   207,   207,   207,   207,
     205,   207,   185,   207,   207,   269,   208,   208,   208,   208,
     208,   208,   208,   205,   205,   205,   205,   210,   205,   205,
     208,   205,   207,   205,   205,   205,   205,   502,  1148,   205,
     208,   208,   205,   208,   208,   333,   208,   208,   208,    62,
     208,   208,   208,   208,   208,   208,   208,   208,   208,   208,
     208,   208,   208,   208,   208,   208,   208,   208,   208,   208,
     208,   208,   208,   208,   208,   208,   208,   208,   208,   208,
     208,   208,   208,   208,   208,   205,   185,   210,   205,   205,
     205,   210,   205,   205,   208,   205,   205,   208,   205,   205,
     208,   205,   185,   208,   205,   205,   185,   210,   205,   205,
     205,   205,   210,   205,   205,   208,   205,    69,   208,    84,
     208,   208,   208,   208,   208,  1135,   208,   208,   208,  1049,
     208,   208,   208,   208,   208,   208,   208,   208,   208,   208,
     208,   205,   208,   208,   205,   205,   205,   205,   210,   452,
     205,   208,   208,   205,   208,   208,   577,   208,   208,   208,
     208,   208,   208,   208,   208,   208,   208,   208,   208,   208,
     208,   208,   208,   208,   208,   208,   208,   208,   208,   208,
     208,   208,   208,   208,   208,   208,   208,   208,   208,   208,
     208,   208,   208,   208,   208,   195,   208,   208,   208,   208,
     208,   208,   208,   208,   208,   208,   208,   208,   131,   208,
     208,   208,   208,   205,   135,   210,   210,   208,   208,   208,
     208,   208,   208,   208,   131,   135,   131,   211,   211,   211,
     211,   211,   211,   211,   211,   210,   208,   131,   208,   208,
     208,   208,  1133,  1150,  1157,   144,   518,  1131,   188,   550,
     132,   106,   370,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   463,    -1,    -1,   390,
      -1,   473,    -1,   247,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   285,    -1,    -1,    -1,    -1,    -1,   400,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   293
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_int16 yystos[] =
{
       0,   215,     0,     1,     4,    20,    25,    27,    29,    36,
      49,    53,    54,    69,    73,    83,    84,   105,   106,   120,
     135,   147,   148,   159,   167,   169,   173,   175,   216,   226,
     227,   232,   246,   252,   258,   266,   279,   296,   311,   325,
     338,   345,   349,   359,   368,   390,   396,   402,   406,   412,
     454,   463,   482,   208,   209,   213,   213,   297,   213,   369,
     397,   213,   407,   213,   326,   391,   312,   205,   228,   210,
     253,   280,   339,   213,   213,   360,   213,   259,   213,   350,
       1,    37,    45,   108,   247,   248,   249,   250,   251,     1,
      32,    33,    41,    64,    65,    66,    67,    79,    80,    81,
      89,    90,    91,    92,    93,   100,   464,   465,   466,   467,
     468,   469,   470,   471,   472,   473,   474,   475,   476,   477,
     478,   479,   480,   481,   213,     1,    23,    24,    46,   115,
     139,   155,   455,   456,   457,   458,   459,   460,   461,   462,
     213,   213,     1,    68,   403,   404,   405,   213,     1,     6,
       8,     9,    18,    30,    31,    39,    40,    43,    44,    63,
      74,    77,    78,    87,    88,    94,    95,    97,    99,   102,
     103,   119,   121,   122,   123,   125,   129,   138,   149,   150,
     153,   154,   186,   187,   193,   194,   200,   202,   413,   414,
     415,   416,   417,   418,   419,   420,   421,   422,   423,   424,
     425,   426,   427,   428,   429,   430,   431,   432,   433,   434,
     435,   436,   437,   438,   439,   440,   441,   442,   443,   444,
     445,   446,   447,   448,   449,   450,   451,   452,   453,   213,
     213,   213,   211,   229,   228,   213,   213,   213,     1,    42,
      50,    51,    52,    55,    56,    57,    58,   483,   484,   485,
     486,   487,   488,   489,   490,   491,   492,     1,    34,    37,
      60,    71,    96,   107,   108,   111,   112,   189,   191,   233,
     234,   235,   236,   237,   238,   239,   240,   241,   242,   243,
     244,   245,   213,     1,   198,   267,   268,   269,   270,   271,
     213,     1,   108,   346,   347,   348,   213,   208,   210,   210,
     210,   209,   248,   210,   210,   210,   210,   210,   210,   210,
     210,   210,   210,   210,   210,   210,   210,   210,   210,   209,
     465,     1,    21,    22,    91,    98,   108,   116,   117,   118,
     126,   146,   170,   298,   299,   300,   301,   302,   303,   304,
     305,   306,   307,   308,   309,   310,   210,   210,   210,   210,
     210,   210,   209,   456,     1,     3,     5,    25,    47,    59,
      61,    70,    82,   108,   127,   137,   145,   157,   188,   190,
     370,   371,   372,   373,   374,   375,   376,   377,   378,   379,
     380,   381,   382,   386,   387,   388,   389,     1,    68,   128,
     398,   399,   400,   401,   210,   209,   404,     1,   108,   128,
     408,   409,   410,   411,   210,   210,   210,   210,   210,   210,
     210,   210,   210,   210,   210,   210,   210,   210,   210,   210,
     210,   210,   210,   210,   210,   210,   210,   210,   210,   210,
     210,   210,   210,   210,   210,   210,   210,   210,   210,   210,
     210,   210,   210,   209,   414,     1,    25,    47,    70,   124,
     151,   199,   327,   328,   329,   330,   331,   332,   333,   337,
       1,   128,   199,   392,   393,   394,   395,     1,    59,    68,
      70,   127,   313,   317,   318,   319,   323,   324,   133,   134,
     230,   231,   208,   208,     1,    85,   162,   254,   255,   256,
     257,     1,    25,    47,    70,   108,   124,   179,   190,   192,
     199,   201,   281,   282,   283,   284,   285,   286,   287,   288,
     289,   290,   291,   292,     1,    49,    85,   128,   340,   341,
     342,   343,   344,   210,   210,   210,   210,   210,   210,   210,
     210,   209,   484,   208,   210,   210,   210,   210,   210,   210,
     210,   210,   210,   210,   210,   209,   234,     1,   108,   196,
     361,   362,   363,   364,   208,   210,   209,   268,   162,     1,
     108,   158,   168,   177,   260,   261,   262,   263,   264,   265,
     210,   209,   347,     1,   108,   196,   199,   351,   352,   353,
     354,   355,   205,   205,   205,   208,   207,   206,   207,   217,
     218,   219,   185,   207,   217,   217,   217,   207,   217,   217,
     207,   207,   207,   207,   207,   207,   208,   208,   210,   210,
     210,   210,   210,   210,   210,   210,   210,   210,   210,   209,
     299,   207,   207,   185,   207,   205,   205,   208,   208,   210,
     210,   210,   210,   210,   210,   383,   210,   210,   210,   210,
     210,   210,   210,   210,   209,   371,   210,   210,   209,   399,
     205,   208,   210,   210,   209,   409,   217,   207,   217,   217,
     207,   217,   185,   185,   207,   207,   185,   217,   207,   207,
     207,   207,   207,   207,   217,   207,   207,   207,   205,   185,
     217,   217,   185,   217,   205,   185,   207,   185,   185,   207,
     217,   217,   217,   185,   207,   208,   208,   210,   210,   334,
     210,   210,   210,   209,   328,   210,   210,   209,   393,   208,
     210,   210,   314,   210,   209,   318,   212,   208,   210,   210,
     209,   255,   208,   210,   210,   293,   210,   210,   210,   210,
     210,   210,   210,   209,   282,   208,   210,   210,   210,   209,
     341,   185,   185,   217,   205,   185,   205,   185,   185,   208,
     207,   205,   185,   205,   207,   205,   205,   205,   205,   205,
     205,   208,   208,   210,   365,   209,   362,   185,   208,   213,
     208,   210,   210,   210,   210,   209,   261,   205,   208,   208,
     210,   356,   210,   209,   352,   208,   208,   208,   208,   140,
     141,   142,   143,   144,   220,   220,   208,   207,   219,   208,
     208,   208,   208,   208,   208,   208,   208,   208,   208,   208,
     208,   208,   208,   207,   207,   207,   207,   205,   207,   207,
     207,   217,   206,   207,   221,   222,   223,   221,   208,   208,
     208,   208,   208,   208,   208,   205,   164,   165,   205,   185,
     205,   205,   210,   205,   205,   207,   225,   217,   205,   205,
     217,   205,   208,   205,   205,   208,   208,   205,   205,   208,
     208,   208,   208,   208,   208,   208,   208,   208,   208,   208,
     208,   208,   208,   208,   208,   208,   208,   208,   208,   208,
     208,   208,   208,   208,   208,   208,   208,   208,   208,   208,
     208,   208,   208,   208,   208,   208,   208,   208,   208,   205,
     185,   210,   205,   205,   205,   208,   205,   205,   208,   205,
     205,   210,   225,   321,   322,   208,   231,   205,   205,   208,
     205,   185,   210,   205,   205,   205,   205,   185,   205,   205,
     208,   205,   205,   205,   208,   208,   208,   208,   208,   208,
     208,   208,   208,   208,   208,   208,   208,   208,   208,   208,
     208,   208,   208,   208,   205,   210,   208,   208,     1,   108,
     176,   196,   272,   273,   274,   275,   276,   205,   205,   205,
     205,   208,   208,   205,   210,   205,   208,   208,   208,   208,
     208,   208,   208,   208,   208,   208,    11,    12,    13,    14,
      15,    16,    17,   224,   224,   208,   207,   223,   208,   208,
     208,   208,   208,   208,   208,   208,     7,   178,   384,   385,
     208,   208,   208,   208,   208,   208,   208,   208,   208,   208,
     208,   208,   208,   208,    19,    48,    76,   109,   110,   114,
     136,   184,   204,   335,   336,   208,   208,   208,   208,   208,
     208,   208,    26,    35,   172,   178,   315,   316,   195,   212,
     320,   208,   208,   208,   208,     4,    10,    28,    29,    38,
      72,    73,    75,   101,   104,   113,   130,   132,   135,   152,
     161,   163,   166,   171,   174,   180,   182,   183,   197,   203,
     294,   295,   208,   208,   208,   208,   208,   208,   208,   208,
     208,   208,   208,    75,   135,   156,   161,   166,   180,   182,
     183,   197,   203,   366,   367,   208,   210,   210,   277,   209,
     273,   208,   208,   208,   208,   208,    75,   130,   135,   156,
     161,   166,   180,   182,   183,   197,   203,   357,   358,   208,
     208,   212,   208,   212,   208,   212,   225,   322,   208,   211,
     211,   211,   211,   211,   211,   211,   211,   208,   212,   208,
     212,   205,   181,   221,   210,   208,   208,   212,   385,   336,
     316,    62,   131,   135,   131,    86,   135,   131,   131,   295,
     367,   208,   208,   208,    73,    75,   120,   135,   160,   161,
     199,   203,   278,   358,   208
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_int16 yyr1[] =
{
       0,   214,   215,   215,   216,   216,   216,   216,   216,   216,
     216,   216,   216,   216,   216,   216,   216,   216,   216,   216,
     216,   216,   216,   216,   216,   216,   216,   216,   216,   216,
     217,   217,   218,   218,   219,   219,   220,   220,   220,   220,
     220,   221,   221,   222,   222,   223,   223,   224,   224,   224,
     224,   224,   224,   224,   225,   226,   227,   228,   229,   229,
     230,   230,   231,   231,   232,   233,   233,   234,   234,   234,
     234,   234,   234,   234,   234,   234,   234,   234,   234,   235,
     236,   237,   238,   239,   240,   241,   242,   243,   244,   245,
     246,   247,   247,   248,   248,   248,   248,   249,   250,   251,
     253,   252,   254,   254,   255,   255,   255,   256,   257,   259,
     258,   260,   260,   261,   261,   261,   261,   261,   262,   263,
     264,   265,   266,   267,   267,   268,   268,   268,   269,   271,
     270,   272,   272,   273,   273,   273,   273,   274,   275,   275,
     277,   276,   278,   278,   278,   278,   278,   278,   278,   278,
     280,   279,   281,   281,   282,   282,   282,   282,   282,   282,
     282,   282,   282,   282,   282,   283,   284,   285,   286,   287,
     288,   289,   290,   291,   293,   292,   294,   294,   295,   295,
     295,   295,   295,   295,   295,   295,   295,   295,   295,   295,
     295,   295,   295,   295,   295,   295,   295,   295,   295,   295,
     295,   295,   295,   295,   295,   295,   295,   297,   296,   298,
     298,   299,   299,   299,   299,   299,   299,   299,   299,   299,
     299,   299,   299,   300,   301,   302,   303,   304,   305,   306,
     307,   308,   309,   310,   312,   311,   314,   313,   315,   315,
     316,   316,   316,   316,   317,   317,   318,   318,   318,   318,
     318,   320,   319,   321,   321,   322,   322,   323,   324,   326,
     325,   327,   327,   328,   328,   328,   328,   328,   328,   328,
     329,   330,   331,   332,   334,   333,   335,   335,   336,   336,
     336,   336,   336,   336,   336,   336,   336,   337,   339,   338,
     340,   340,   341,   341,   341,   341,   342,   343,   344,   345,
     346,   346,   347,   347,   348,   350,   349,   351,   351,   352,
     352,   352,   352,   353,   354,   356,   355,   357,   357,   358,
     358,   358,   358,   358,   358,   358,   358,   358,   358,   358,
     360,   359,   361,   361,   362,   362,   362,   363,   365,   364,
     366,   366,   367,   367,   367,   367,   367,   367,   367,   367,
     367,   367,   369,   368,   370,   370,   371,   371,   371,   371,
     371,   371,   371,   371,   371,   371,   371,   371,   371,   371,
     371,   371,   372,   373,   374,   375,   376,   377,   378,   379,
     380,   381,   381,   383,   382,   384,   384,   385,   385,   386,
     387,   388,   389,   391,   390,   392,   392,   393,   393,   393,
     394,   395,   397,   396,   398,   398,   399,   399,   399,   400,
     401,   402,   403,   403,   404,   404,   405,   407,   406,   408,
     408,   409,   409,   409,   410,   411,   412,   413,   413,   414,
     414,   414,   414,   414,   414,   414,   414,   414,   414,   414,
     414,   414,   414,   414,   414,   414,   414,   414,   414,   414,
     414,   414,   414,   414,   414,   414,   414,   414,   414,   414,
     414,   414,   414,   414,   414,   414,   414,   414,   414,   415,
     416,   417,   418,   419,   420,   421,   422,   423,   424,   425,
     426,   427,   428,   429,   430,   431,   432,   433,   434,   435,
     436,   437,   438,   439,   440,   441,   442,   443,   444,   445,
     446,   447,   448,   449,   450,   451,   452,   453,   454,   455,
     455,   456,   456,   456,   456,   456,   456,   456,   457,   458,
     459,   460,   461,   462,   463,   464,   464,   465,   465,   465,
     465,   465,   465,   465,   465,   465,   465,   465,   465,   465,
     465,   465,   465,   465,   466,   467,   468,   469,   470,   471,
     472,   473,   474,   475,   476,   477,   478,   479,   480,   481,
     482,   483,   483,   484,   484,   484,   484,   484,   484,   484,
     484,   484,   485,   486,   487,   488,   489,   490,   491,   492
};

/* YYR2[RULE-NUM] -- Number of symbols on the right-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr2[] =
{
       0,     2,     0,     2,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     2,     2,
       1,     1,     1,     2,     2,     2,     1,     1,     1,     1,
       1,     1,     1,     1,     2,     2,     2,     1,     1,     1,
       1,     1,     1,     1,     1,     4,     4,     1,     0,     2,
       3,     1,     1,     1,     5,     2,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     2,     4,
       4,     4,     4,     4,     4,     4,     4,     4,     4,     4,
       5,     2,     1,     1,     1,     1,     2,     4,     4,     4,
       0,     6,     2,     1,     1,     1,     2,     4,     4,     0,
       6,     2,     1,     1,     1,     1,     1,     2,     4,     4,
       4,     4,     5,     2,     1,     1,     1,     2,     4,     0,
       6,     2,     1,     1,     1,     1,     2,     4,     4,     4,
       0,     5,     1,     1,     1,     1,     1,     1,     1,     1,
       0,     6,     2,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     2,     4,     4,     4,     4,     4,
       4,     4,     4,     4,     0,     5,     3,     1,     3,     1,
       3,     1,     3,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     3,     1,     1,     1,     1,     1,     1,     1,
       3,     3,     1,     1,     1,     3,     3,     0,     6,     2,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     2,     4,     4,     4,     4,     4,     4,     4,
       4,     4,     4,     4,     0,     6,     0,     5,     3,     1,
       1,     1,     1,     1,     2,     1,     1,     1,     1,     1,
       2,     0,     5,     3,     1,     1,     3,     4,     4,     0,
       6,     2,     1,     1,     1,     1,     1,     1,     1,     2,
       4,     4,     4,     4,     0,     5,     3,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     4,     0,     6,
       2,     1,     1,     1,     1,     2,     4,     4,     4,     5,
       2,     1,     1,     1,     4,     0,     6,     2,     1,     1,
       1,     1,     2,     4,     4,     0,     5,     3,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       0,     6,     2,     1,     1,     1,     2,     4,     0,     5,
       3,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     0,     6,     2,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     2,     4,     4,     4,     4,     4,     4,     4,     4,
       4,     4,     4,     0,     5,     3,     1,     1,     1,     4,
       4,     4,     4,     0,     6,     2,     1,     1,     1,     1,
       4,     4,     0,     6,     2,     1,     1,     1,     1,     4,
       4,     5,     2,     1,     1,     1,     4,     0,     6,     2,
       1,     1,     1,     1,     4,     4,     5,     2,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     4,
       4,     4,     4,     4,     4,     4,     4,     4,     4,     4,
       4,     4,     4,     4,     4,     4,     4,     4,     4,     4,
       4,     4,     4,     4,     4,     4,     4,     4,     4,     4,
       4,     4,     4,     4,     4,     4,     4,     4,     5,     2,
       1,     1,     1,     1,     1,     1,     1,     1,     4,     4,
       4,     4,     4,     4,     5,     2,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     4,     4,     4,     4,     4,     4,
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
#line 425 "conf_parser.y"
            { io_free(((*yyvaluep).string)); }
#line 3174 "conf_parser.c"
        break;

    case YYSYMBOL_module_string: /* module_string  */
#line 425 "conf_parser.y"
            { io_free(((*yyvaluep).string)); }
#line 3180 "conf_parser.c"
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
  case 30: /* timespec: NUMBER  */
#line 462 "conf_parser.y"
{
  if ((yyvsp[0].number) != 0)
  {
    yyerror("Nonzero durations require a unit");
    YYERROR;
  }

  (yyval.number) = 0;
}
#line 3461 "conf_parser.c"
    break;

  case 33: /* time_components: time_components time_component  */
#line 473 "conf_parser.y"
{
  if (!_conf_parser_quantity_add((yyvsp[-1].number), (yyvsp[0].number), 1U, &(yyval.number)))
  {
    yyerror("Duration out of range");
    YYERROR;
  }
}
#line 3473 "conf_parser.c"
    break;

  case 34: /* time_component: NUMBER time_unit  */
#line 482 "conf_parser.y"
{
  if (!_conf_parser_quantity_add(0, (yyvsp[-1].number), (yyvsp[0].number), &(yyval.number)))
  {
    yyerror("Duration out of range");
    YYERROR;
  }
}
#line 3485 "conf_parser.c"
    break;

  case 35: /* time_component: DECIMAL time_unit  */
#line 489 "conf_parser.y"
{
  const enum conf_quantity_status status = _conf_parser_quantity_from_decimal((yyvsp[-1].string), (yyvsp[0].number), &(yyval.number));
  io_free((yyvsp[-1].string));

  if (status != CONF_QUANTITY_OK)
  {
    yyerror(status == CONF_QUANTITY_INEXACT ? "Duration component must resolve to whole seconds" : "Duration out of range");
    YYERROR;
  }
}
#line 3500 "conf_parser.c"
    break;

  case 36: /* time_unit: SECONDS  */
#line 500 "conf_parser.y"
                   { (yyval.number) = 1U; }
#line 3506 "conf_parser.c"
    break;

  case 37: /* time_unit: MINUTES  */
#line 501 "conf_parser.y"
                   { (yyval.number) = 60U; }
#line 3512 "conf_parser.c"
    break;

  case 38: /* time_unit: HOURS  */
#line 502 "conf_parser.y"
                   { (yyval.number) = 60U * 60U; }
#line 3518 "conf_parser.c"
    break;

  case 39: /* time_unit: DAYS  */
#line 503 "conf_parser.y"
                   { (yyval.number) = 60U * 60U * 24U; }
#line 3524 "conf_parser.c"
    break;

  case 40: /* time_unit: WEEKS  */
#line 504 "conf_parser.y"
                   { (yyval.number) = 60U * 60U * 24U * 7U; }
#line 3530 "conf_parser.c"
    break;

  case 41: /* sizespec: NUMBER  */
#line 508 "conf_parser.y"
{
  if ((yyvsp[0].number) != 0)
  {
    yyerror("Nonzero sizes require a unit");
    YYERROR;
  }

  (yyval.number) = 0;
}
#line 3544 "conf_parser.c"
    break;

  case 44: /* size_components: size_components size_component  */
#line 519 "conf_parser.y"
{
  if (!_conf_parser_quantity_add((yyvsp[-1].number), (yyvsp[0].number), 1U, &(yyval.number)))
  {
    yyerror("Size out of range");
    YYERROR;
  }
}
#line 3556 "conf_parser.c"
    break;

  case 45: /* size_component: NUMBER size_unit  */
#line 528 "conf_parser.y"
{
  if (!_conf_parser_quantity_add(0, (yyvsp[-1].number), (yyvsp[0].number), &(yyval.number)))
  {
    yyerror("Size out of range");
    YYERROR;
  }
}
#line 3568 "conf_parser.c"
    break;

  case 46: /* size_component: DECIMAL size_unit  */
#line 535 "conf_parser.y"
{
  const enum conf_quantity_status status = _conf_parser_quantity_from_decimal((yyvsp[-1].string), (yyvsp[0].number), &(yyval.number));
  io_free((yyvsp[-1].string));

  if (status != CONF_QUANTITY_OK)
  {
    yyerror(status == CONF_QUANTITY_INEXACT ? "Size component must resolve to whole bytes" : "Size out of range");
    YYERROR;
  }
}
#line 3583 "conf_parser.c"
    break;

  case 47: /* size_unit: BYTES  */
#line 546 "conf_parser.y"
                   { (yyval.number) = 1U; }
#line 3589 "conf_parser.c"
    break;

  case 48: /* size_unit: KBYTES  */
#line 547 "conf_parser.y"
                   { (yyval.number) = 1000U; }
#line 3595 "conf_parser.c"
    break;

  case 49: /* size_unit: KIBYTES  */
#line 548 "conf_parser.y"
                   { (yyval.number) = 1024U; }
#line 3601 "conf_parser.c"
    break;

  case 50: /* size_unit: MBYTES  */
#line 549 "conf_parser.y"
                   { (yyval.number) = 1000U * 1000U; }
#line 3607 "conf_parser.c"
    break;

  case 51: /* size_unit: MIBYTES  */
#line 550 "conf_parser.y"
                   { (yyval.number) = 1024U * 1024U; }
#line 3613 "conf_parser.c"
    break;

  case 52: /* size_unit: GBYTES  */
#line 551 "conf_parser.y"
                   { (yyval.number) = 1000U * 1000U * 1000U; }
#line 3619 "conf_parser.c"
    break;

  case 53: /* size_unit: GIBYTES  */
#line 552 "conf_parser.y"
                   { (yyval.number) = 1024U * 1024U * 1024U; }
#line 3625 "conf_parser.c"
    break;

  case 54: /* port_number: NUMBER  */
#line 556 "conf_parser.y"
{
  if ((yyvsp[0].number) > UINT16_MAX)
  {
    yyerror("Port out of range");
    YYERROR;
  }

  (yyval.number) = (yyvsp[0].number);
}
#line 3639 "conf_parser.c"
    break;

  case 55: /* module_base_path_entry: MODULE_BASE_PATH '=' module_string ';'  */
#line 571 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    struct module_error_info error;
    if (module_config_set_base_path(conf_parser_ctx.module_config, (yyvsp[-1].string), &error) != MODULE_SUCCESS)
      conf_report_module_error(error.message);
  }
  io_free((yyvsp[-1].string));
}
#line 3653 "conf_parser.c"
    break;

  case 56: /* loadmodule_entry: LOADMODULE module_string module_attributes ';'  */
#line 586 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    struct module_error_info error;
    if (module_config_add(conf_parser_ctx.module_config, (yyvsp[-2].string), (module_flags_t)(yyvsp[-1].number), &error) != MODULE_SUCCESS)
      conf_report_module_error(error.message);
  }
  io_free((yyvsp[-2].string));
}
#line 3667 "conf_parser.c"
    break;

  case 57: /* module_string: QSTRING  */
#line 598 "conf_parser.y"
{
  (yyval.string) = io_strdup((yyvsp[0].string));
}
#line 3675 "conf_parser.c"
    break;

  case 58: /* module_attributes: %empty  */
#line 603 "conf_parser.y"
{
  (yyval.number) = 0;
}
#line 3683 "conf_parser.c"
    break;

  case 59: /* module_attributes: ':' module_attributes_items  */
#line 606 "conf_parser.y"
{
  (yyval.number) = (yyvsp[0].number);
}
#line 3691 "conf_parser.c"
    break;

  case 60: /* module_attributes_items: module_attributes_items ',' module_attributes_item  */
#line 611 "conf_parser.y"
{
  (yyval.number) = (yyvsp[-2].number) | (yyvsp[0].number);
}
#line 3699 "conf_parser.c"
    break;

  case 61: /* module_attributes_items: module_attributes_item  */
#line 614 "conf_parser.y"
{
  (yyval.number) = (yyvsp[0].number);
}
#line 3707 "conf_parser.c"
    break;

  case 62: /* module_attributes_item: RESIDENT  */
#line 619 "conf_parser.y"
{
  (yyval.number) = MODULE_FLAG_NO_DEACTIVATE;
}
#line 3715 "conf_parser.c"
    break;

  case 63: /* module_attributes_item: REQUIRED  */
#line 622 "conf_parser.y"
{
  (yyval.number) = MODULE_FLAG_NO_REMOVE;
}
#line 3723 "conf_parser.c"
    break;

  case 79: /* serverinfo_tls_certificate_file: TLS_CERTIFICATE_FILE '=' QSTRING ';'  */
#line 648 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    io_free(ConfigServerInfo.tls_certificate_file);
    ConfigServerInfo.tls_certificate_file = io_strdup(yylval.string);
  }
}
#line 3735 "conf_parser.c"
    break;

  case 80: /* serverinfo_tls_private_key_file: TLS_PRIVATE_KEY_FILE '=' QSTRING ';'  */
#line 657 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    io_free(ConfigServerInfo.tls_private_key_file);
    ConfigServerInfo.tls_private_key_file = io_strdup(yylval.string);
  }
}
#line 3747 "conf_parser.c"
    break;

  case 81: /* serverinfo_name: NAME '=' QSTRING ';'  */
#line 666 "conf_parser.y"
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
#line 3764 "conf_parser.c"
    break;

  case 82: /* serverinfo_sid: IRCD_SID '=' QSTRING ';'  */
#line 680 "conf_parser.y"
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
#line 3781 "conf_parser.c"
    break;

  case 83: /* serverinfo_description: DESCRIPTION '=' QSTRING ';'  */
#line 694 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    io_free(ConfigServerInfo.description);
    ConfigServerInfo.description = io_strdup(yylval.string);
    strlcpy(me.info, ConfigServerInfo.description, sizeof(me.info));
  }
}
#line 3794 "conf_parser.c"
    break;

  case 84: /* serverinfo_network_name: NETWORK_NAME '=' QSTRING ';'  */
#line 704 "conf_parser.y"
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
#line 3811 "conf_parser.c"
    break;

  case 85: /* serverinfo_network_description: NETWORK_DESCRIPTION '=' QSTRING ';'  */
#line 718 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  io_free(ConfigServerInfo.network_description);
  ConfigServerInfo.network_description = io_strdup(yylval.string);
}
#line 3823 "conf_parser.c"
    break;

  case 86: /* serverinfo_default_max_clients: DEFAULT_MAX_CLIENTS '=' NUMBER ';'  */
#line 727 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  if ((yyvsp[-1].number) < 1)
  {
    conf_report_warning("default_max_clients too low, setting to 1");
    ConfigServerInfo.default_max_clients = 1;
  }
  else if ((yyvsp[-1].number) > (unsigned int)MAXCLIENTS_MAX)
  {
    char buf[IRCD_BUFSIZE];

    snprintf(buf, sizeof(buf), "default_max_clients too high, setting to %d", MAXCLIENTS_MAX);
    conf_report_warning(buf);

    ConfigServerInfo.default_max_clients = (unsigned int)MAXCLIENTS_MAX;
  }
  else
    ConfigServerInfo.default_max_clients = (yyvsp[-1].number);
}
#line 3849 "conf_parser.c"
    break;

  case 87: /* serverinfo_max_nick_length: MAX_NICK_LENGTH '=' NUMBER ';'  */
#line 750 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  if ((yyvsp[-1].number) < 9)
  {
    conf_report_warning("max_nick_length too low, setting to 9");
    ConfigServerInfo.max_nick_length = 9;
  }
  else if ((yyvsp[-1].number) > NICKLEN)
  {
    char buf[IRCD_BUFSIZE];

    snprintf(buf, sizeof(buf), "max_nick_length too high, setting to %d", NICKLEN);
    conf_report_warning(buf);

    ConfigServerInfo.max_nick_length = NICKLEN;
  }
  else
    ConfigServerInfo.max_nick_length = (yyvsp[-1].number);
}
#line 3875 "conf_parser.c"
    break;

  case 88: /* serverinfo_motd_file: MOTD_FILE '=' QSTRING ';'  */
#line 773 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    io_free(ConfigServerInfo.motd_file);
    ConfigServerInfo.motd_file = io_strdup(yylval.string);
  }
}
#line 3887 "conf_parser.c"
    break;

  case 89: /* serverinfo_hub: HUB '=' TBOOL ';'  */
#line 782 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    ConfigServerInfo.hub = (yyvsp[-1].boolean);
}
#line 3896 "conf_parser.c"
    break;

  case 97: /* admin_name: NAME '=' QSTRING ';'  */
#line 800 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  io_free(ConfigAdminInfo.name);
  ConfigAdminInfo.name = io_strdup(yylval.string);
}
#line 3908 "conf_parser.c"
    break;

  case 98: /* admin_email: EMAIL '=' QSTRING ';'  */
#line 809 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  io_free(ConfigAdminInfo.email);
  ConfigAdminInfo.email = io_strdup(yylval.string);
}
#line 3920 "conf_parser.c"
    break;

  case 99: /* admin_description: DESCRIPTION '=' QSTRING ';'  */
#line 818 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  io_free(ConfigAdminInfo.description);
  ConfigAdminInfo.description = io_strdup(yylval.string);
}
#line 3932 "conf_parser.c"
    break;

  case 100: /* $@1: %empty  */
#line 831 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    reset_block_state();
}
#line 3941 "conf_parser.c"
    break;

  case 101: /* motd_entry: MOTD $@1 '{' motd_items '}' ';'  */
#line 835 "conf_parser.y"
{
  list_node_t *node;

  if (conf_parser_ctx.pass != 2)
    break;

  if (!block_state.file.buf[0])
    break;

  LIST_FOREACH(node, block_state.mask.list.head)
    motd_add(node->data, block_state.file.buf);
}
#line 3958 "conf_parser.c"
    break;

  case 107: /* motd_mask: MASK '=' QSTRING ';'  */
#line 852 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    list_add(io_strdup(yylval.string), list_make_node(), &block_state.mask.list);
}
#line 3967 "conf_parser.c"
    break;

  case 108: /* motd_file: T_FILE '=' QSTRING ';'  */
#line 858 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.file.buf, yylval.string, sizeof(block_state.file.buf));
}
#line 3976 "conf_parser.c"
    break;

  case 109: /* $@2: %empty  */
#line 868 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    reset_block_state();
}
#line 3985 "conf_parser.c"
    break;

  case 110: /* pseudo_entry: T_PSEUDO $@2 '{' pseudo_items '}' ';'  */
#line 872 "conf_parser.y"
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
#line 4019 "conf_parser.c"
    break;

  case 118: /* pseudo_command: T_COMMAND '=' QSTRING ';'  */
#line 906 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.command.buf, yylval.string, sizeof(block_state.command.buf));
}
#line 4028 "conf_parser.c"
    break;

  case 119: /* pseudo_name: NAME '=' QSTRING ';'  */
#line 912 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.name.buf, yylval.string, sizeof(block_state.name.buf));
}
#line 4037 "conf_parser.c"
    break;

  case 120: /* pseudo_prepend: T_PREPEND '=' QSTRING ';'  */
#line 918 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.prepend.buf, yylval.string, sizeof(block_state.prepend.buf));
}
#line 4046 "conf_parser.c"
    break;

  case 121: /* pseudo_target: T_TARGET '=' QSTRING ';'  */
#line 924 "conf_parser.y"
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
#line 4068 "conf_parser.c"
    break;

  case 128: /* logging_use_logging: USE_LOGGING '=' TBOOL ';'  */
#line 953 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    ConfigLog.use_logging = (yyvsp[-1].boolean);
    log_set_enabled(ConfigLog.use_logging);
  }
}
#line 4080 "conf_parser.c"
    break;

  case 129: /* $@3: %empty  */
#line 962 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    reset_block_state();
}
#line 4089 "conf_parser.c"
    break;

  case 130: /* logging_file_entry: $@3 T_FILE '{' logging_file_items '}' ';'  */
#line 966 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  if (block_state.type.value && block_state.file.buf[0])
    log_add(block_state.type.value, false, block_state.size.value,
            block_state.file.buf);
}
#line 4102 "conf_parser.c"
    break;

  case 137: /* logging_file_name: NAME '=' QSTRING ';'  */
#line 982 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  strlcpy(block_state.file.buf, yylval.string, sizeof(block_state.file.buf));
}
#line 4113 "conf_parser.c"
    break;

  case 138: /* logging_file_size: T_SIZE '=' sizespec ';'  */
#line 990 "conf_parser.y"
{
  block_state.size.value = (yyvsp[-1].number);
}
#line 4121 "conf_parser.c"
    break;

  case 139: /* logging_file_size: T_SIZE '=' T_UNLIMITED ';'  */
#line 993 "conf_parser.y"
{
  block_state.size.value = 0;
}
#line 4129 "conf_parser.c"
    break;

  case 140: /* $@4: %empty  */
#line 998 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.type.value = 0;
}
#line 4138 "conf_parser.c"
    break;

  case 142: /* logging_file_type_item: USER  */
#line 1004 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.type.value = LOG_TYPE_USER;
}
#line 4147 "conf_parser.c"
    break;

  case 143: /* logging_file_type_item: OPERATOR  */
#line 1008 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.type.value = LOG_TYPE_OPER;
}
#line 4156 "conf_parser.c"
    break;

  case 144: /* logging_file_type_item: XLINE  */
#line 1012 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.type.value = LOG_TYPE_XLINE;
}
#line 4165 "conf_parser.c"
    break;

  case 145: /* logging_file_type_item: RESV  */
#line 1016 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.type.value = LOG_TYPE_RESV;
}
#line 4174 "conf_parser.c"
    break;

  case 146: /* logging_file_type_item: T_DLINE  */
#line 1020 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.type.value = LOG_TYPE_DLINE;
}
#line 4183 "conf_parser.c"
    break;

  case 147: /* logging_file_type_item: KLINE  */
#line 1024 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.type.value = LOG_TYPE_KLINE;
}
#line 4192 "conf_parser.c"
    break;

  case 148: /* logging_file_type_item: KILL  */
#line 1028 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.type.value = LOG_TYPE_KILL;
}
#line 4201 "conf_parser.c"
    break;

  case 149: /* logging_file_type_item: T_DEBUG  */
#line 1032 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.type.value = LOG_TYPE_DEBUG;
}
#line 4210 "conf_parser.c"
    break;

  case 150: /* $@5: %empty  */
#line 1042 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  reset_block_state();
  block_state.flags.value |= OPER_CONF_FLAG_ENCRYPTED_PASSWORD;
}
#line 4222 "conf_parser.c"
    break;

  case 151: /* oper_entry: OPERATOR $@5 '{' oper_items '}' ';'  */
#line 1049 "conf_parser.y"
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
#line 4280 "conf_parser.c"
    break;

  case 165: /* oper_name: NAME '=' QSTRING ';'  */
#line 1117 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.name.buf, yylval.string, sizeof(block_state.name.buf));
}
#line 4289 "conf_parser.c"
    break;

  case 166: /* oper_user: USER '=' QSTRING ';'  */
#line 1123 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    list_add(io_strdup(yylval.string), list_make_node(), &block_state.mask.list);
}
#line 4298 "conf_parser.c"
    break;

  case 167: /* oper_password: PASSWORD '=' QSTRING ';'  */
#line 1129 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.rpass.buf, yylval.string, sizeof(block_state.rpass.buf));
}
#line 4307 "conf_parser.c"
    break;

  case 168: /* oper_whois: WHOIS '=' QSTRING ';'  */
#line 1135 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.whois.buf, yylval.string, sizeof(block_state.whois.buf));
}
#line 4316 "conf_parser.c"
    break;

  case 169: /* oper_encrypted: ENCRYPTED '=' TBOOL ';'  */
#line 1141 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  if ((yyvsp[-1].boolean))
    block_state.flags.value |= OPER_CONF_FLAG_ENCRYPTED_PASSWORD;
  else
    block_state.flags.value &= ~OPER_CONF_FLAG_ENCRYPTED_PASSWORD;
}
#line 4330 "conf_parser.c"
    break;

  case 170: /* oper_tls_certificate_fingerprint: TLS_CERTIFICATE_FINGERPRINT '=' QSTRING ';'  */
#line 1152 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.cert.buf, yylval.string, sizeof(block_state.cert.buf));
}
#line 4339 "conf_parser.c"
    break;

  case 171: /* oper_tls_connection_required: TLS_CONNECTION_REQUIRED '=' TBOOL ';'  */
#line 1158 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  if ((yyvsp[-1].boolean))
    block_state.flags.value |= OPER_CONF_FLAG_REQUIRE_TLS;
  else
    block_state.flags.value &= ~OPER_CONF_FLAG_REQUIRE_TLS;
}
#line 4353 "conf_parser.c"
    break;

  case 172: /* oper_class: CLASS '=' QSTRING ';'  */
#line 1169 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.klass.buf, yylval.string, sizeof(block_state.klass.buf));
}
#line 4362 "conf_parser.c"
    break;

  case 173: /* oper_umodes: T_UMODES '=' QSTRING ';'  */
#line 1175 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.modes.buf, yylval.string, sizeof(block_state.modes.buf));
}
#line 4371 "conf_parser.c"
    break;

  case 174: /* $@6: %empty  */
#line 1181 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value = 0;
}
#line 4380 "conf_parser.c"
    break;

  case 178: /* oper_flags_item: KILL ':' REMOTE  */
#line 1188 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_KILL_REMOTE;
}
#line 4389 "conf_parser.c"
    break;

  case 179: /* oper_flags_item: KILL  */
#line 1192 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_KILL;
}
#line 4398 "conf_parser.c"
    break;

  case 180: /* oper_flags_item: CONNECT ':' REMOTE  */
#line 1196 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_CONNECT_REMOTE;
}
#line 4407 "conf_parser.c"
    break;

  case 181: /* oper_flags_item: CONNECT  */
#line 1200 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_CONNECT;
}
#line 4416 "conf_parser.c"
    break;

  case 182: /* oper_flags_item: SQUIT ':' REMOTE  */
#line 1204 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_SQUIT_REMOTE;
}
#line 4425 "conf_parser.c"
    break;

  case 183: /* oper_flags_item: SQUIT  */
#line 1208 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_SQUIT;
}
#line 4434 "conf_parser.c"
    break;

  case 184: /* oper_flags_item: KLINE  */
#line 1212 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_KLINE;
}
#line 4443 "conf_parser.c"
    break;

  case 185: /* oper_flags_item: UNKLINE  */
#line 1216 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_UNKLINE;
}
#line 4452 "conf_parser.c"
    break;

  case 186: /* oper_flags_item: T_DLINE  */
#line 1220 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_DLINE;
}
#line 4461 "conf_parser.c"
    break;

  case 187: /* oper_flags_item: T_UNDLINE  */
#line 1224 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_UNDLINE;
}
#line 4470 "conf_parser.c"
    break;

  case 188: /* oper_flags_item: XLINE  */
#line 1228 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_XLINE;
}
#line 4479 "conf_parser.c"
    break;

  case 189: /* oper_flags_item: T_UNXLINE  */
#line 1232 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_UNXLINE;
}
#line 4488 "conf_parser.c"
    break;

  case 190: /* oper_flags_item: DIE  */
#line 1236 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_DIE;
}
#line 4497 "conf_parser.c"
    break;

  case 191: /* oper_flags_item: T_RESTART  */
#line 1240 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_RESTART;
}
#line 4506 "conf_parser.c"
    break;

  case 192: /* oper_flags_item: REHASH ':' REMOTE  */
#line 1244 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_REHASH_REMOTE;
}
#line 4515 "conf_parser.c"
    break;

  case 193: /* oper_flags_item: REHASH  */
#line 1248 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_REHASH;
}
#line 4524 "conf_parser.c"
    break;

  case 194: /* oper_flags_item: ADMIN  */
#line 1252 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_ADMIN;
}
#line 4533 "conf_parser.c"
    break;

  case 195: /* oper_flags_item: T_GLOBOPS  */
#line 1256 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_GLOBOPS;
}
#line 4542 "conf_parser.c"
    break;

  case 196: /* oper_flags_item: T_LOCOPS  */
#line 1260 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_LOCOPS;
}
#line 4551 "conf_parser.c"
    break;

  case 197: /* oper_flags_item: REMOTEBAN  */
#line 1264 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_REMOTEBAN;
}
#line 4560 "conf_parser.c"
    break;

  case 198: /* oper_flags_item: T_SET  */
#line 1268 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_SET;
}
#line 4569 "conf_parser.c"
    break;

  case 199: /* oper_flags_item: MODULE  */
#line 1272 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_MODULE;
}
#line 4578 "conf_parser.c"
    break;

  case 200: /* oper_flags_item: NICK ':' RESV  */
#line 1276 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_NICK_RESV;
}
#line 4587 "conf_parser.c"
    break;

  case 201: /* oper_flags_item: JOIN ':' RESV  */
#line 1280 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_JOIN_RESV;
}
#line 4596 "conf_parser.c"
    break;

  case 202: /* oper_flags_item: RESV  */
#line 1284 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_RESV;
}
#line 4605 "conf_parser.c"
    break;

  case 203: /* oper_flags_item: T_UNRESV  */
#line 1288 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_UNRESV;
}
#line 4614 "conf_parser.c"
    break;

  case 204: /* oper_flags_item: CLOSE  */
#line 1292 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_CLOSE;
}
#line 4623 "conf_parser.c"
    break;

  case 205: /* oper_flags_item: MESSAGE ':' MASS  */
#line 1296 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_MESSAGE_MASS;
}
#line 4632 "conf_parser.c"
    break;

  case 206: /* oper_flags_item: BYPASS ':' INPUT_FLOOD  */
#line 1300 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value |= OPER_FLAG_BYPASS_INPUT_FLOOD;
}
#line 4641 "conf_parser.c"
    break;

  case 207: /* $@7: %empty  */
#line 1310 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 1)
    break;

  reset_block_state();

  block_state.ping_freq.value = CLASS_DEFAULT_PING_FREQ;
  block_state.max_sendq.value = CLASS_DEFAULT_MAX_SENDQ;
  block_state.max_recvq.value = CLASS_DEFAULT_MAX_RECVQ;
}
#line 4656 "conf_parser.c"
    break;

  case 208: /* class_entry: CLASS $@7 '{' class_items '}' ';'  */
#line 1320 "conf_parser.y"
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
#line 4692 "conf_parser.c"
    break;

  case 223: /* class_name: NAME '=' QSTRING ';'  */
#line 1367 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    strlcpy(block_state.klass.buf, yylval.string, sizeof(block_state.klass.buf));
}
#line 4701 "conf_parser.c"
    break;

  case 224: /* class_ping_time: PING_TIME '=' timespec ';'  */
#line 1373 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    block_state.ping_freq.value = (yyvsp[-1].number);
}
#line 4710 "conf_parser.c"
    break;

  case 225: /* class_number_per_ip_local: NUMBER_PER_IP_LOCAL '=' NUMBER ';'  */
#line 1379 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    block_state.max_perip_local.value = (yyvsp[-1].number);
}
#line 4719 "conf_parser.c"
    break;

  case 226: /* class_number_per_ip_global: NUMBER_PER_IP_GLOBAL '=' NUMBER ';'  */
#line 1385 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    block_state.max_perip_global.value = (yyvsp[-1].number);
}
#line 4728 "conf_parser.c"
    break;

  case 227: /* class_max_channels: MAX_CHANNELS '=' NUMBER ';'  */
#line 1391 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    block_state.max_channels.value = (yyvsp[-1].number);
}
#line 4737 "conf_parser.c"
    break;

  case 228: /* class_max_number: MAX_NUMBER '=' NUMBER ';'  */
#line 1397 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    block_state.max_total.value = (yyvsp[-1].number);
}
#line 4746 "conf_parser.c"
    break;

  case 229: /* class_sendq: SENDQ '=' sizespec ';'  */
#line 1403 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    block_state.max_sendq.value = (yyvsp[-1].number);
}
#line 4755 "conf_parser.c"
    break;

  case 230: /* class_recvq: T_RECVQ '=' sizespec ';'  */
#line 1409 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    if ((yyvsp[-1].number) >= CLIENT_FLOOD_MIN)
      block_state.max_recvq.value = (yyvsp[-1].number);
}
#line 4765 "conf_parser.c"
    break;

  case 231: /* class_cidr_bitlen_ipv4: CIDR_BITLEN_IPV4 '=' NUMBER ';'  */
#line 1416 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    block_state.cidr_bitlen_ipv4.value = (yyvsp[-1].number) > 32 ? 32 : (yyvsp[-1].number);
}
#line 4774 "conf_parser.c"
    break;

  case 232: /* class_cidr_bitlen_ipv6: CIDR_BITLEN_IPV6 '=' NUMBER ';'  */
#line 1422 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    block_state.cidr_bitlen_ipv6.value = (yyvsp[-1].number) > 128 ? 128 : (yyvsp[-1].number);
}
#line 4783 "conf_parser.c"
    break;

  case 233: /* class_number_per_cidr: NUMBER_PER_CIDR '=' NUMBER ';'  */
#line 1428 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 1)
    block_state.number_per_cidr.value = (yyvsp[-1].number);
}
#line 4792 "conf_parser.c"
    break;

  case 234: /* $@8: %empty  */
#line 1437 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    reset_block_state();
}
#line 4801 "conf_parser.c"
    break;

  case 236: /* $@9: %empty  */
#line 1443 "conf_parser.y"
{
  block_state.flags.value = 0;
}
#line 4809 "conf_parser.c"
    break;

  case 240: /* listen_flags_item: T_TLS  */
#line 1449 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= LISTENER_TLS;
}
#line 4818 "conf_parser.c"
    break;

  case 241: /* listen_flags_item: T_SERVER  */
#line 1453 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
   block_state.flags.value |= LISTENER_SERVER;
}
#line 4827 "conf_parser.c"
    break;

  case 242: /* listen_flags_item: CLIENT  */
#line 1457 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
   block_state.flags.value |= LISTENER_CLIENT;
}
#line 4836 "conf_parser.c"
    break;

  case 243: /* listen_flags_item: DEFER  */
#line 1461 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
   block_state.flags.value |= LISTENER_DEFER;
}
#line 4845 "conf_parser.c"
    break;

  case 251: /* $@10: %empty  */
#line 1469 "conf_parser.y"
                                 { reset_block_state(); }
#line 4851 "conf_parser.c"
    break;

  case 255: /* port_item: port_number  */
#line 1474 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    _conf_parser_add_listeners((uint16_t)(yyvsp[0].number), (uint16_t)(yyvsp[0].number), block_state.addr.buf, block_state.flags.value);
}
#line 4860 "conf_parser.c"
    break;

  case 256: /* port_item: port_number TWODOTS port_number  */
#line 1478 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    _conf_parser_add_listeners((uint16_t)(yyvsp[-2].number), (uint16_t)(yyvsp[0].number), block_state.addr.buf, block_state.flags.value);
}
#line 4869 "conf_parser.c"
    break;

  case 257: /* listen_address: IP '=' QSTRING ';'  */
#line 1484 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.addr.buf, yylval.string, sizeof(block_state.addr.buf));
}
#line 4878 "conf_parser.c"
    break;

  case 258: /* listen_host: HOST '=' QSTRING ';'  */
#line 1490 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.addr.buf, yylval.string, sizeof(block_state.addr.buf));
}
#line 4887 "conf_parser.c"
    break;

  case 259: /* $@11: %empty  */
#line 1500 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    reset_block_state();
}
#line 4896 "conf_parser.c"
    break;

  case 260: /* auth_entry: IRCD_AUTH $@11 '{' auth_items '}' ';'  */
#line 1504 "conf_parser.y"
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
#line 4951 "conf_parser.c"
    break;

  case 270: /* auth_user: USER '=' QSTRING ';'  */
#line 1565 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    list_add(io_strdup(yylval.string), list_make_node(), &block_state.mask.list);
}
#line 4960 "conf_parser.c"
    break;

  case 271: /* auth_passwd: PASSWORD '=' QSTRING ';'  */
#line 1571 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.rpass.buf, yylval.string, sizeof(block_state.rpass.buf));
}
#line 4969 "conf_parser.c"
    break;

  case 272: /* auth_class: CLASS '=' QSTRING ';'  */
#line 1577 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.klass.buf, yylval.string, sizeof(block_state.klass.buf));
}
#line 4978 "conf_parser.c"
    break;

  case 273: /* auth_encrypted: ENCRYPTED '=' TBOOL ';'  */
#line 1583 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    if ((yyvsp[-1].boolean))
      block_state.flags.value |= CONF_AUTH_FLAG_ENCRYPTED_PASSWORD;
    else
      block_state.flags.value &= ~CONF_AUTH_FLAG_ENCRYPTED_PASSWORD;
  }
}
#line 4992 "conf_parser.c"
    break;

  case 274: /* $@12: %empty  */
#line 1594 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value &= CONF_AUTH_FLAG_ENCRYPTED_PASSWORD;
}
#line 5001 "conf_parser.c"
    break;

  case 278: /* auth_flags_item: EXCEED_LIMIT  */
#line 1602 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CONF_AUTH_FLAG_EXEMPT_LIMITS;
}
#line 5010 "conf_parser.c"
    break;

  case 279: /* auth_flags_item: KLINE_EXEMPT  */
#line 1606 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CONF_AUTH_FLAG_EXEMPT_KLINE;
}
#line 5019 "conf_parser.c"
    break;

  case 280: /* auth_flags_item: XLINE_EXEMPT  */
#line 1610 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CONF_AUTH_FLAG_EXEMPT_XLINE;
}
#line 5028 "conf_parser.c"
    break;

  case 281: /* auth_flags_item: NEED_IDENT  */
#line 1614 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CONF_AUTH_FLAG_REQUIRE_IDENT;
}
#line 5037 "conf_parser.c"
    break;

  case 282: /* auth_flags_item: CAN_FLOOD  */
#line 1618 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CONF_AUTH_FLAG_CAN_FLOOD;
}
#line 5046 "conf_parser.c"
    break;

  case 283: /* auth_flags_item: NO_TILDE  */
#line 1622 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CONF_AUTH_FLAG_NO_TILDE;
}
#line 5055 "conf_parser.c"
    break;

  case 284: /* auth_flags_item: RESV_EXEMPT  */
#line 1626 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CONF_AUTH_FLAG_EXEMPT_RESV;
}
#line 5064 "conf_parser.c"
    break;

  case 285: /* auth_flags_item: T_WEBIRC  */
#line 1630 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CONF_AUTH_FLAG_WEBIRC;
}
#line 5073 "conf_parser.c"
    break;

  case 286: /* auth_flags_item: NEED_PASSWORD  */
#line 1634 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CONF_AUTH_FLAG_REJECT_PASSWORD_MISMATCH;
}
#line 5082 "conf_parser.c"
    break;

  case 287: /* auth_spoof: SPOOF '=' QSTRING ';'  */
#line 1640 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  if (hostname_is_valid(yylval.string))
    strlcpy(block_state.name.buf, yylval.string, sizeof(block_state.name.buf));
  else
    conf_report_warning("Invalid auth::spoof; ignoring value");
}
#line 5096 "conf_parser.c"
    break;

  case 288: /* $@13: %empty  */
#line 1654 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  reset_block_state();
  strlcpy(block_state.rpass.buf, IRCD_DEFAULT_REASON, sizeof(block_state.rpass.buf));
}
#line 5108 "conf_parser.c"
    break;

  case 289: /* resv_entry: RESV $@13 '{' resv_items '}' ';'  */
#line 1661 "conf_parser.y"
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
#line 5127 "conf_parser.c"
    break;

  case 296: /* resv_mask: MASK '=' QSTRING ';'  */
#line 1680 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.name.buf, yylval.string, sizeof(block_state.name.buf));
}
#line 5136 "conf_parser.c"
    break;

  case 297: /* resv_reason: REASON '=' QSTRING ';'  */
#line 1686 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.rpass.buf, yylval.string, sizeof(block_state.rpass.buf));
}
#line 5145 "conf_parser.c"
    break;

  case 298: /* resv_exempt: EXEMPT '=' QSTRING ';'  */
#line 1692 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    list_add(io_strdup(yylval.string), list_make_node(), &block_state.mask.list);
}
#line 5154 "conf_parser.c"
    break;

  case 304: /* service_name: NAME '=' QSTRING ';'  */
#line 1707 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  if (server_is_valid_name(yylval.string))
  {
    struct ServiceItem *service = service_make();
    service->name = io_strdup(yylval.string);
  }
}
#line 5169 "conf_parser.c"
    break;

  case 305: /* $@14: %empty  */
#line 1723 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  reset_block_state();

  strlcpy(block_state.name.buf, "*", sizeof(block_state.name.buf));
  strlcpy(block_state.user.buf, "*", sizeof(block_state.user.buf));
  strlcpy(block_state.host.buf, "*", sizeof(block_state.host.buf));
  block_state.flags.value = SHARED_ALL;
}
#line 5185 "conf_parser.c"
    break;

  case 306: /* shared_entry: T_SHARED $@14 '{' shared_items '}' ';'  */
#line 1734 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  struct SharedItem *shared = shared_make();
  shared->type = block_state.flags.value;
  shared->server = io_strdup(block_state.name.buf);
  shared->user = io_strdup(block_state.user.buf);
  shared->host = io_strdup(block_state.host.buf);
}
#line 5200 "conf_parser.c"
    break;

  case 313: /* shared_name: NAME '=' QSTRING ';'  */
#line 1749 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.name.buf, yylval.string, sizeof(block_state.name.buf));
}
#line 5209 "conf_parser.c"
    break;

  case 314: /* shared_user: USER '=' QSTRING ';'  */
#line 1755 "conf_parser.y"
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
#line 5231 "conf_parser.c"
    break;

  case 315: /* $@15: %empty  */
#line 1774 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value = 0;
}
#line 5240 "conf_parser.c"
    break;

  case 319: /* shared_type_item: KLINE  */
#line 1781 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= SHARED_KLINE;
}
#line 5249 "conf_parser.c"
    break;

  case 320: /* shared_type_item: UNKLINE  */
#line 1785 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= SHARED_UNKLINE;
}
#line 5258 "conf_parser.c"
    break;

  case 321: /* shared_type_item: T_DLINE  */
#line 1789 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= SHARED_DLINE;
}
#line 5267 "conf_parser.c"
    break;

  case 322: /* shared_type_item: T_UNDLINE  */
#line 1793 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= SHARED_UNDLINE;
}
#line 5276 "conf_parser.c"
    break;

  case 323: /* shared_type_item: XLINE  */
#line 1797 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= SHARED_XLINE;
}
#line 5285 "conf_parser.c"
    break;

  case 324: /* shared_type_item: T_UNXLINE  */
#line 1801 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= SHARED_UNXLINE;
}
#line 5294 "conf_parser.c"
    break;

  case 325: /* shared_type_item: REHASH  */
#line 1805 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= SHARED_REHASH;
}
#line 5303 "conf_parser.c"
    break;

  case 326: /* shared_type_item: RESV  */
#line 1809 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= SHARED_RESV;
}
#line 5312 "conf_parser.c"
    break;

  case 327: /* shared_type_item: T_UNRESV  */
#line 1813 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= SHARED_UNRESV;
}
#line 5321 "conf_parser.c"
    break;

  case 328: /* shared_type_item: T_LOCOPS  */
#line 1817 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= SHARED_LOCOPS;
}
#line 5330 "conf_parser.c"
    break;

  case 329: /* shared_type_item: T_ALL  */
#line 1821 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value = SHARED_ALL;
}
#line 5339 "conf_parser.c"
    break;

  case 330: /* $@16: %empty  */
#line 1831 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  reset_block_state();

  strlcpy(block_state.name.buf, "*", sizeof(block_state.name.buf));
  block_state.flags.value = CLUSTER_ALL;
}
#line 5353 "conf_parser.c"
    break;

  case 331: /* cluster_entry: T_CLUSTER $@16 '{' cluster_items '}' ';'  */
#line 1840 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  struct ClusterItem *cluster = cluster_make();
  cluster->type = block_state.flags.value;
  cluster->server = io_strdup(block_state.name.buf);
}
#line 5366 "conf_parser.c"
    break;

  case 337: /* cluster_name: NAME '=' QSTRING ';'  */
#line 1853 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.name.buf, yylval.string, sizeof(block_state.name.buf));
}
#line 5375 "conf_parser.c"
    break;

  case 338: /* $@17: %empty  */
#line 1859 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value = 0;
}
#line 5384 "conf_parser.c"
    break;

  case 342: /* cluster_type_item: KLINE  */
#line 1866 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CLUSTER_KLINE;
}
#line 5393 "conf_parser.c"
    break;

  case 343: /* cluster_type_item: UNKLINE  */
#line 1870 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CLUSTER_UNKLINE;
}
#line 5402 "conf_parser.c"
    break;

  case 344: /* cluster_type_item: T_DLINE  */
#line 1874 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CLUSTER_DLINE;
}
#line 5411 "conf_parser.c"
    break;

  case 345: /* cluster_type_item: T_UNDLINE  */
#line 1878 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CLUSTER_UNDLINE;
}
#line 5420 "conf_parser.c"
    break;

  case 346: /* cluster_type_item: XLINE  */
#line 1882 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CLUSTER_XLINE;
}
#line 5429 "conf_parser.c"
    break;

  case 347: /* cluster_type_item: T_UNXLINE  */
#line 1886 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CLUSTER_UNXLINE;
}
#line 5438 "conf_parser.c"
    break;

  case 348: /* cluster_type_item: RESV  */
#line 1890 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CLUSTER_RESV;
}
#line 5447 "conf_parser.c"
    break;

  case 349: /* cluster_type_item: T_UNRESV  */
#line 1894 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CLUSTER_UNRESV;
}
#line 5456 "conf_parser.c"
    break;

  case 350: /* cluster_type_item: T_LOCOPS  */
#line 1898 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CLUSTER_LOCOPS;
}
#line 5465 "conf_parser.c"
    break;

  case 351: /* cluster_type_item: T_ALL  */
#line 1902 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value = CLUSTER_ALL;
}
#line 5474 "conf_parser.c"
    break;

  case 352: /* $@18: %empty  */
#line 1912 "conf_parser.y"
{

  if (conf_parser_ctx.pass != 2)
    break;

  reset_block_state();
  block_state.aftype.value = AF_INET;
  block_state.timeout.value = CONNECT_DEFAULT_TIMEOUT_SEC;
  block_state.retry_delay_sec.value = CONNECT_DEFAULT_RETRY_DELAY_SEC;
}
#line 5489 "conf_parser.c"
    break;

  case 353: /* connect_entry: CONNECT $@18 '{' connect_items '}' ';'  */
#line 1922 "conf_parser.y"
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
#line 5538 "conf_parser.c"
    break;

  case 372: /* connect_name: NAME '=' QSTRING ';'  */
#line 1986 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.name.buf, yylval.string, sizeof(block_state.name.buf));
}
#line 5547 "conf_parser.c"
    break;

  case 373: /* connect_host: HOST '=' QSTRING ';'  */
#line 1992 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.host.buf, yylval.string, sizeof(block_state.host.buf));
}
#line 5556 "conf_parser.c"
    break;

  case 374: /* connect_timeout: TIMEOUT '=' timespec ';'  */
#line 1998 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.timeout.value = (yyvsp[-1].number);
}
#line 5565 "conf_parser.c"
    break;

  case 375: /* connect_retry_delay: RETRY_DELAY '=' timespec ';'  */
#line 2004 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.retry_delay_sec.value = (yyvsp[-1].number);
}
#line 5574 "conf_parser.c"
    break;

  case 376: /* connect_bind: T_BIND '=' QSTRING ';'  */
#line 2010 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.bind.buf, yylval.string, sizeof(block_state.bind.buf));
}
#line 5583 "conf_parser.c"
    break;

  case 377: /* connect_send_password: SEND_PASSWORD '=' QSTRING ';'  */
#line 2016 "conf_parser.y"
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
#line 5599 "conf_parser.c"
    break;

  case 378: /* connect_accept_password: ACCEPT_PASSWORD '=' QSTRING ';'  */
#line 2029 "conf_parser.y"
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
#line 5615 "conf_parser.c"
    break;

  case 379: /* connect_tls_certificate_fingerprint: TLS_CERTIFICATE_FINGERPRINT '=' QSTRING ';'  */
#line 2042 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.cert.buf, yylval.string, sizeof(block_state.cert.buf));
}
#line 5624 "conf_parser.c"
    break;

  case 380: /* connect_port: PORT '=' port_number ';'  */
#line 2048 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.port.value = (yyvsp[-1].number);
}
#line 5633 "conf_parser.c"
    break;

  case 381: /* connect_aftype: AFTYPE '=' T_IPV4 ';'  */
#line 2054 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.aftype.value = AF_INET;
}
#line 5642 "conf_parser.c"
    break;

  case 382: /* connect_aftype: AFTYPE '=' T_IPV6 ';'  */
#line 2058 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.aftype.value = AF_INET6;
}
#line 5651 "conf_parser.c"
    break;

  case 383: /* $@19: %empty  */
#line 2064 "conf_parser.y"
{
  block_state.flags.value &= CONNECT_FLAG_ENCRYPTED_PASSWORD;
}
#line 5659 "conf_parser.c"
    break;

  case 387: /* connect_flags_item: AUTOCONN  */
#line 2070 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CONNECT_FLAG_ALLOW_AUTO_CONN;
}
#line 5668 "conf_parser.c"
    break;

  case 388: /* connect_flags_item: T_TLS  */
#line 2074 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    block_state.flags.value |= CONNECT_FLAG_USE_TLS;
}
#line 5677 "conf_parser.c"
    break;

  case 389: /* connect_encrypted: ENCRYPTED '=' TBOOL ';'  */
#line 2080 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    if ((yyvsp[-1].boolean))
      block_state.flags.value |= CONNECT_FLAG_ENCRYPTED_PASSWORD;
    else
      block_state.flags.value &= ~CONNECT_FLAG_ENCRYPTED_PASSWORD;
  }
}
#line 5691 "conf_parser.c"
    break;

  case 390: /* connect_hub_mask: HUB_MASK '=' QSTRING ';'  */
#line 2091 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    list_add(io_strdup(yylval.string), list_make_node(), &block_state.hub.list);
}
#line 5700 "conf_parser.c"
    break;

  case 391: /* connect_leaf_mask: LEAF_MASK '=' QSTRING ';'  */
#line 2097 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    list_add(io_strdup(yylval.string), list_make_node(), &block_state.leaf.list);
}
#line 5709 "conf_parser.c"
    break;

  case 392: /* connect_class: CLASS '=' QSTRING ';'  */
#line 2103 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.klass.buf, yylval.string, sizeof(block_state.klass.buf));
}
#line 5718 "conf_parser.c"
    break;

  case 393: /* $@20: %empty  */
#line 2113 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    reset_block_state();
}
#line 5727 "conf_parser.c"
    break;

  case 394: /* kill_entry: KILL $@20 '{' kill_items '}' ';'  */
#line 2117 "conf_parser.y"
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
#line 5751 "conf_parser.c"
    break;

  case 400: /* kill_user: USER '=' QSTRING ';'  */
#line 2141 "conf_parser.y"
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
#line 5774 "conf_parser.c"
    break;

  case 401: /* kill_reason: REASON '=' QSTRING ';'  */
#line 2161 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.rpass.buf, yylval.string, sizeof(block_state.rpass.buf));
}
#line 5783 "conf_parser.c"
    break;

  case 402: /* $@21: %empty  */
#line 2171 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    reset_block_state();
}
#line 5792 "conf_parser.c"
    break;

  case 403: /* deny_entry: DENY $@21 '{' deny_items '}' ';'  */
#line 2175 "conf_parser.y"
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
#line 5814 "conf_parser.c"
    break;

  case 409: /* deny_ip: IP '=' QSTRING ';'  */
#line 2197 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.addr.buf, yylval.string, sizeof(block_state.addr.buf));
}
#line 5823 "conf_parser.c"
    break;

  case 410: /* deny_reason: REASON '=' QSTRING ';'  */
#line 2203 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.rpass.buf, yylval.string, sizeof(block_state.rpass.buf));
}
#line 5832 "conf_parser.c"
    break;

  case 416: /* exempt_ip: IP '=' QSTRING ';'  */
#line 2218 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  if (conf_exempt_add(yylval.string) == NULL)
    conf_report_error("Unable to add D-line exemption");
}
#line 5844 "conf_parser.c"
    break;

  case 417: /* $@22: %empty  */
#line 2231 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    reset_block_state();
}
#line 5853 "conf_parser.c"
    break;

  case 418: /* gecos_entry: GECOS $@22 '{' gecos_items '}' ';'  */
#line 2235 "conf_parser.y"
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
#line 5871 "conf_parser.c"
    break;

  case 424: /* gecos_name: NAME '=' QSTRING ';'  */
#line 2253 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.name.buf, yylval.string, sizeof(block_state.name.buf));
}
#line 5880 "conf_parser.c"
    break;

  case 425: /* gecos_reason: REASON '=' QSTRING ';'  */
#line 2259 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    strlcpy(block_state.rpass.buf, yylval.string, sizeof(block_state.rpass.buf));
}
#line 5889 "conf_parser.c"
    break;

  case 469: /* general_away_count: AWAY_COUNT '=' NUMBER ';'  */
#line 2314 "conf_parser.y"
{
  ConfigGeneral.away_count = (yyvsp[-1].number);
}
#line 5897 "conf_parser.c"
    break;

  case 470: /* general_away_time: AWAY_TIME '=' timespec ';'  */
#line 2319 "conf_parser.y"
{
  ConfigGeneral.away_time = (yyvsp[-1].number);
}
#line 5905 "conf_parser.c"
    break;

  case 471: /* general_max_monitor: MAX_MONITOR '=' NUMBER ';'  */
#line 2324 "conf_parser.y"
{
  ConfigGeneral.max_monitor = (yyvsp[-1].number);
}
#line 5913 "conf_parser.c"
    break;

  case 472: /* general_whowas_history_length: WHOWAS_HISTORY_LENGTH '=' NUMBER ';'  */
#line 2329 "conf_parser.y"
{
  ConfigGeneral.whowas_history_length = (yyvsp[-1].number);
}
#line 5921 "conf_parser.c"
    break;

  case 473: /* general_dline_min_cidr: DLINE_MIN_CIDR '=' NUMBER ';'  */
#line 2334 "conf_parser.y"
{
  ConfigGeneral.dline_min_cidr = (yyvsp[-1].number);
}
#line 5929 "conf_parser.c"
    break;

  case 474: /* general_dline_min_cidr6: DLINE_MIN_CIDR6 '=' NUMBER ';'  */
#line 2339 "conf_parser.y"
{
  ConfigGeneral.dline_min_cidr6 = (yyvsp[-1].number);
}
#line 5937 "conf_parser.c"
    break;

  case 475: /* general_kline_min_cidr: KLINE_MIN_CIDR '=' NUMBER ';'  */
#line 2344 "conf_parser.y"
{
  ConfigGeneral.kline_min_cidr = (yyvsp[-1].number);
}
#line 5945 "conf_parser.c"
    break;

  case 476: /* general_kline_min_cidr6: KLINE_MIN_CIDR6 '=' NUMBER ';'  */
#line 2349 "conf_parser.y"
{
  ConfigGeneral.kline_min_cidr6 = (yyvsp[-1].number);
}
#line 5953 "conf_parser.c"
    break;

  case 477: /* general_kill_chase_time_limit: KILL_CHASE_TIME_LIMIT '=' timespec ';'  */
#line 2354 "conf_parser.y"
{
  ConfigGeneral.kill_chase_time_limit = (yyvsp[-1].number);
}
#line 5961 "conf_parser.c"
    break;

  case 478: /* general_max_nick_time: MAX_NICK_TIME '=' timespec ';'  */
#line 2359 "conf_parser.y"
{
  ConfigGeneral.max_nick_time = (yyvsp[-1].number);
}
#line 5969 "conf_parser.c"
    break;

  case 479: /* general_max_nick_changes: MAX_NICK_CHANGES '=' NUMBER ';'  */
#line 2364 "conf_parser.y"
{
  ConfigGeneral.max_nick_changes = (yyvsp[-1].number);
}
#line 5977 "conf_parser.c"
    break;

  case 480: /* general_max_accept: MAX_ACCEPT '=' NUMBER ';'  */
#line 2369 "conf_parser.y"
{
  ConfigGeneral.max_accept = (yyvsp[-1].number);
}
#line 5985 "conf_parser.c"
    break;

  case 481: /* general_max_away_length: MAX_AWAY_LENGTH '=' NUMBER ';'  */
#line 2374 "conf_parser.y"
{
  if ((yyvsp[-1].number) < 1 || (yyvsp[-1].number) > AWAYLEN)
    ConfigGeneral.max_away_length = AWAYLEN;
  else
    ConfigGeneral.max_away_length = (yyvsp[-1].number);
}
#line 5996 "conf_parser.c"
    break;

  case 482: /* general_anti_spam_exit_message_time: ANTI_SPAM_EXIT_MESSAGE_TIME '=' timespec ';'  */
#line 2382 "conf_parser.y"
{
  ConfigGeneral.anti_spam_exit_message_time = (yyvsp[-1].number);
}
#line 6004 "conf_parser.c"
    break;

  case 483: /* general_ts_warn_delta: TS_WARN_DELTA '=' timespec ';'  */
#line 2387 "conf_parser.y"
{
  ConfigGeneral.ts_warn_delta = (yyvsp[-1].number);
}
#line 6012 "conf_parser.c"
    break;

  case 484: /* general_ts_max_delta: TS_MAX_DELTA '=' timespec ';'  */
#line 2392 "conf_parser.y"
{
  ConfigGeneral.ts_max_delta = (yyvsp[-1].number);
}
#line 6020 "conf_parser.c"
    break;

  case 485: /* general_invisible_on_connect: INVISIBLE_ON_CONNECT '=' TBOOL ';'  */
#line 2397 "conf_parser.y"
{
  ConfigGeneral.invisible_on_connect = (yyvsp[-1].boolean);
}
#line 6028 "conf_parser.c"
    break;

  case 486: /* general_warn_no_connect_block: WARN_NO_CONNECT_BLOCK '=' TBOOL ';'  */
#line 2402 "conf_parser.y"
{
  ConfigGeneral.warn_no_connect_block = (yyvsp[-1].boolean);
}
#line 6036 "conf_parser.c"
    break;

  case 487: /* general_stats_e_disabled: STATS_E_DISABLED '=' TBOOL ';'  */
#line 2407 "conf_parser.y"
{
  ConfigGeneral.stats_e_disabled = (yyvsp[-1].boolean);
}
#line 6044 "conf_parser.c"
    break;

  case 488: /* general_stats_u_oper_only: STATS_U_OPER_ONLY '=' TBOOL ';'  */
#line 2412 "conf_parser.y"
{
  ConfigGeneral.stats_u_oper_only = (yyvsp[-1].boolean);
}
#line 6052 "conf_parser.c"
    break;

  case 489: /* general_pace_wait: PACE_WAIT '=' timespec ';'  */
#line 2417 "conf_parser.y"
{
  ConfigGeneral.pace_wait = (yyvsp[-1].number);
}
#line 6060 "conf_parser.c"
    break;

  case 490: /* general_caller_id_wait: CALLER_ID_WAIT '=' timespec ';'  */
#line 2422 "conf_parser.y"
{
  ConfigGeneral.caller_id_wait = (yyvsp[-1].number);
}
#line 6068 "conf_parser.c"
    break;

  case 491: /* general_opers_bypass_callerid: OPERS_BYPASS_CALLERID '=' TBOOL ';'  */
#line 2427 "conf_parser.y"
{
  ConfigGeneral.opers_bypass_callerid = (yyvsp[-1].boolean);
}
#line 6076 "conf_parser.c"
    break;

  case 492: /* general_pace_wait_simple: PACE_WAIT_SIMPLE '=' timespec ';'  */
#line 2432 "conf_parser.y"
{
  ConfigGeneral.pace_wait_simple = (yyvsp[-1].number);
}
#line 6084 "conf_parser.c"
    break;

  case 493: /* general_short_motd: SHORT_MOTD '=' TBOOL ';'  */
#line 2437 "conf_parser.y"
{
  ConfigGeneral.short_motd = (yyvsp[-1].boolean);
}
#line 6092 "conf_parser.c"
    break;

  case 494: /* general_specials_in_ident: SPECIALS_IN_IDENT '=' NUMBER ';'  */
#line 2442 "conf_parser.y"
{
  ConfigGeneral.specials_in_ident = (yyvsp[-1].number);
}
#line 6100 "conf_parser.c"
    break;

  case 495: /* general_max_targets: MAX_TARGETS '=' NUMBER ';'  */
#line 2447 "conf_parser.y"
{
  ConfigGeneral.max_targets = (yyvsp[-1].number);
}
#line 6108 "conf_parser.c"
    break;

  case 496: /* general_ping_cookie: PING_COOKIE '=' TBOOL ';'  */
#line 2452 "conf_parser.y"
{
  ConfigGeneral.ping_cookie = (yyvsp[-1].boolean);
}
#line 6116 "conf_parser.c"
    break;

  case 497: /* general_disable_ident: DISABLE_IDENT '=' TBOOL ';'  */
#line 2457 "conf_parser.y"
{
  ConfigGeneral.disable_ident = (yyvsp[-1].boolean);
}
#line 6124 "conf_parser.c"
    break;

  case 498: /* general_disable_dns: DISABLE_DNS '=' TBOOL ';'  */
#line 2462 "conf_parser.y"
{
  ConfigGeneral.disable_dns = (yyvsp[-1].boolean);
}
#line 6132 "conf_parser.c"
    break;

  case 499: /* general_throttle_count: THROTTLE_COUNT '=' NUMBER ';'  */
#line 2467 "conf_parser.y"
{
  ConfigGeneral.throttle_count = (yyvsp[-1].number);
}
#line 6140 "conf_parser.c"
    break;

  case 500: /* general_throttle_time: THROTTLE_TIME '=' timespec ';'  */
#line 2472 "conf_parser.y"
{
  ConfigGeneral.throttle_time = (yyvsp[-1].number);
}
#line 6148 "conf_parser.c"
    break;

  case 501: /* general_oper_umodes: OPER_UMODES '=' QSTRING ';'  */
#line 2477 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  io_free(ConfigGeneral.oper_umodes);
  ConfigGeneral.oper_umodes = io_strdup(yylval.string);
}
#line 6160 "conf_parser.c"
    break;

  case 502: /* general_min_nonwildcard: MIN_NONWILDCARD '=' NUMBER ';'  */
#line 2486 "conf_parser.y"
{
  ConfigGeneral.min_nonwildcard = (yyvsp[-1].number);
}
#line 6168 "conf_parser.c"
    break;

  case 503: /* general_min_nonwildcard_simple: MIN_NONWILDCARD_SIMPLE '=' NUMBER ';'  */
#line 2491 "conf_parser.y"
{
  ConfigGeneral.min_nonwildcard_simple = (yyvsp[-1].number);
}
#line 6176 "conf_parser.c"
    break;

  case 504: /* general_default_floodcount: DEFAULT_FLOODCOUNT '=' NUMBER ';'  */
#line 2496 "conf_parser.y"
{
  ConfigGeneral.default_floodcount = (yyvsp[-1].number);
}
#line 6184 "conf_parser.c"
    break;

  case 505: /* general_default_floodtime: DEFAULT_FLOODTIME '=' timespec ';'  */
#line 2501 "conf_parser.y"
{
  ConfigGeneral.default_floodtime = (yyvsp[-1].number);
}
#line 6192 "conf_parser.c"
    break;

  case 506: /* general_registration_timeout: REGISTRATION_TIMEOUT '=' timespec ';'  */
#line 2506 "conf_parser.y"
{
  ConfigGeneral.registration_timeout = (yyvsp[-1].number);
}
#line 6200 "conf_parser.c"
    break;

  case 507: /* general_sasl_service: SASL_SERVICE '=' QSTRING ';'  */
#line 2511 "conf_parser.y"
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
#line 6223 "conf_parser.c"
    break;

  case 518: /* cloak_enabled: ENABLED '=' TBOOL ';'  */
#line 2546 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  ConfigCloak.enabled = (yyvsp[-1].boolean);
  if (ConfigCloak.enabled)
    cloak_set_enabled();
  else
    cloak_set_disabled();
}
#line 6238 "conf_parser.c"
    break;

  case 519: /* cloak_cidr_len_ipv4: CIDR_LEN_IPV4 '=' NUMBER ';'  */
#line 2558 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  ConfigCloak.cidr_len_ipv4 = (yyvsp[-1].number);
  cloak_set_cidr_len_ipv4((yyvsp[-1].number));
}
#line 6250 "conf_parser.c"
    break;

  case 520: /* cloak_cidr_len_ipv6: CIDR_LEN_IPV6 '=' NUMBER ';'  */
#line 2567 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  ConfigCloak.cidr_len_ipv6 = (yyvsp[-1].number);
  cloak_set_cidr_len_ipv6((yyvsp[-1].number));
}
#line 6262 "conf_parser.c"
    break;

  case 521: /* cloak_num_bits: NUM_BITS '=' NUMBER ';'  */
#line 2576 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  ConfigCloak.num_bits = (yyvsp[-1].number);
  cloak_set_num_bits((yyvsp[-1].number));
}
#line 6274 "conf_parser.c"
    break;

  case 522: /* cloak_secret: SECRET '=' QSTRING ';'  */
#line 2585 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  io_free(ConfigCloak.secret);
  ConfigCloak.secret = io_strdup((yyvsp[-1].string));
  cloak_set_secret((yyvsp[-1].string));
}
#line 6287 "conf_parser.c"
    break;

  case 523: /* cloak_suffix: SUFFIX '=' QSTRING ';'  */
#line 2595 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  io_free(ConfigCloak.suffix);
  ConfigCloak.suffix = io_strdup((yyvsp[-1].string));
  cloak_set_suffix((yyvsp[-1].string));
}
#line 6300 "conf_parser.c"
    break;

  case 544: /* channel_disable_fake_channels: DISABLE_FAKE_CHANNELS '=' TBOOL ';'  */
#line 2630 "conf_parser.y"
{
  ConfigChannel.disable_fake_channels = (yyvsp[-1].boolean);
}
#line 6308 "conf_parser.c"
    break;

  case 545: /* channel_invite_client_count: INVITE_CLIENT_COUNT '=' NUMBER ';'  */
#line 2635 "conf_parser.y"
{
  ConfigChannel.invite_client_count = (yyvsp[-1].number);
}
#line 6316 "conf_parser.c"
    break;

  case 546: /* channel_invite_client_time: INVITE_CLIENT_TIME '=' timespec ';'  */
#line 2640 "conf_parser.y"
{
  ConfigChannel.invite_client_time = (yyvsp[-1].number);
}
#line 6324 "conf_parser.c"
    break;

  case 547: /* channel_invite_delay_channel: INVITE_DELAY_CHANNEL '=' timespec ';'  */
#line 2645 "conf_parser.y"
{
  ConfigChannel.invite_delay_channel = (yyvsp[-1].number);
}
#line 6332 "conf_parser.c"
    break;

  case 548: /* channel_invite_expire_time: INVITE_EXPIRE_TIME '=' timespec ';'  */
#line 2650 "conf_parser.y"
{
  ConfigChannel.invite_expire_time = (yyvsp[-1].number);
}
#line 6340 "conf_parser.c"
    break;

  case 549: /* channel_knock_client_count: KNOCK_CLIENT_COUNT '=' NUMBER ';'  */
#line 2655 "conf_parser.y"
{
  ConfigChannel.knock_client_count = (yyvsp[-1].number);
}
#line 6348 "conf_parser.c"
    break;

  case 550: /* channel_knock_client_time: KNOCK_CLIENT_TIME '=' timespec ';'  */
#line 2660 "conf_parser.y"
{
  ConfigChannel.knock_client_time = (yyvsp[-1].number);
}
#line 6356 "conf_parser.c"
    break;

  case 551: /* channel_knock_delay_channel: KNOCK_DELAY_CHANNEL '=' timespec ';'  */
#line 2665 "conf_parser.y"
{
  ConfigChannel.knock_delay_channel = (yyvsp[-1].number);
}
#line 6364 "conf_parser.c"
    break;

  case 552: /* channel_max_channels: MAX_CHANNELS '=' NUMBER ';'  */
#line 2670 "conf_parser.y"
{
  ConfigChannel.max_channels = (yyvsp[-1].number);
}
#line 6372 "conf_parser.c"
    break;

  case 553: /* channel_max_invites: MAX_INVITES '=' NUMBER ';'  */
#line 2675 "conf_parser.y"
{
  ConfigChannel.max_invites = (yyvsp[-1].number);
}
#line 6380 "conf_parser.c"
    break;

  case 554: /* channel_max_bans: MAX_BANS '=' NUMBER ';'  */
#line 2680 "conf_parser.y"
{
  ConfigChannel.max_bans = (yyvsp[-1].number);
}
#line 6388 "conf_parser.c"
    break;

  case 555: /* channel_max_bans_large: MAX_BANS_LARGE '=' NUMBER ';'  */
#line 2685 "conf_parser.y"
{
  ConfigChannel.max_bans_large = (yyvsp[-1].number);
}
#line 6396 "conf_parser.c"
    break;

  case 556: /* channel_max_kick_length: MAX_KICK_LENGTH '=' NUMBER ';'  */
#line 2690 "conf_parser.y"
{
  if (conf_parser_ctx.pass != 2)
    break;

  if ((yyvsp[-1].number) < 1 || (yyvsp[-1].number) > KICKLEN)
  {
    char buf[IRCD_BUFSIZE];

    snprintf(buf, sizeof(buf), "max_kick_length out of range, setting to %d", KICKLEN);
    conf_report_warning(buf);

    ConfigChannel.max_kick_length = KICKLEN;
  }
  else
    ConfigChannel.max_kick_length = (yyvsp[-1].number);
}
#line 6417 "conf_parser.c"
    break;

  case 557: /* channel_max_topic_length: MAX_TOPIC_LENGTH '=' NUMBER ';'  */
#line 2708 "conf_parser.y"
{
  if ((yyvsp[-1].number) < 1 || (yyvsp[-1].number) > TOPICLEN)
    ConfigChannel.max_topic_length = TOPICLEN;
  else
    ConfigChannel.max_topic_length = (yyvsp[-1].number);
}
#line 6428 "conf_parser.c"
    break;

  case 558: /* channel_default_join_flood_count: DEFAULT_JOIN_FLOOD_COUNT '=' NUMBER ';'  */
#line 2716 "conf_parser.y"
{
  ConfigChannel.default_join_flood_count = (yyvsp[-1].number);
}
#line 6436 "conf_parser.c"
    break;

  case 559: /* channel_default_join_flood_time: DEFAULT_JOIN_FLOOD_TIME '=' timespec ';'  */
#line 2721 "conf_parser.y"
{
  ConfigChannel.default_join_flood_time = (yyvsp[-1].number);
}
#line 6444 "conf_parser.c"
    break;

  case 572: /* serverhide_flatten_links: FLATTEN_LINKS '=' TBOOL ';'  */
#line 2743 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    ConfigServerHide.flatten_links = (yyvsp[-1].boolean);
}
#line 6453 "conf_parser.c"
    break;

  case 573: /* serverhide_flatten_links_delay: FLATTEN_LINKS_DELAY '=' timespec ';'  */
#line 2749 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    ConfigServerHide.flatten_links_delay = (yyvsp[-1].number);
}
#line 6462 "conf_parser.c"
    break;

  case 574: /* serverhide_flatten_links_file: FLATTEN_LINKS_FILE '=' QSTRING ';'  */
#line 2755 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    io_free(ConfigServerHide.flatten_links_file);
    ConfigServerHide.flatten_links_file = io_strdup(yylval.string);
  }
}
#line 6474 "conf_parser.c"
    break;

  case 575: /* serverhide_disable_remote_commands: DISABLE_REMOTE_COMMANDS '=' TBOOL ';'  */
#line 2764 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    ConfigServerHide.disable_remote_commands = (yyvsp[-1].boolean);
}
#line 6483 "conf_parser.c"
    break;

  case 576: /* serverhide_hide_servers: HIDE_SERVERS '=' TBOOL ';'  */
#line 2770 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    ConfigServerHide.hide_servers = (yyvsp[-1].boolean);
}
#line 6492 "conf_parser.c"
    break;

  case 577: /* serverhide_hide_services: HIDE_SERVICES '=' TBOOL ';'  */
#line 2776 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    ConfigServerHide.hide_services = (yyvsp[-1].boolean);
}
#line 6501 "conf_parser.c"
    break;

  case 578: /* serverhide_hidden_name: HIDDEN_NAME '=' QSTRING ';'  */
#line 2782 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
  {
    io_free(ConfigServerHide.hidden_name);
    ConfigServerHide.hidden_name = io_strdup(yylval.string);
  }
}
#line 6513 "conf_parser.c"
    break;

  case 579: /* serverhide_hidden: HIDDEN '=' TBOOL ';'  */
#line 2791 "conf_parser.y"
{
  if (conf_parser_ctx.pass == 2)
    ConfigServerHide.hidden = (yyvsp[-1].boolean);
}
#line 6522 "conf_parser.c"
    break;


#line 6526 "conf_parser.c"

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

