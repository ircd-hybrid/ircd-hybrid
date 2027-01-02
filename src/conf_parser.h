/* A Bison parser, made by GNU Bison 3.8.2.  */

/* Bison interface for Yacc-like parsers in C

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

/* DO NOT RELY ON FEATURES THAT ARE NOT DOCUMENTED in the manual,
   especially those whose name start with YY_ or yy_.  They are
   private implementation details that can be changed or removed.  */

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
#include <stddef.h>
#include <stdint.h>

#line 55 "conf_parser.h"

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
    AUTOCONNECT = 263,             /* AUTOCONNECT  */
    AWAY_COUNT = 264,              /* AWAY_COUNT  */
    AWAY_TIME = 265,               /* AWAY_TIME  */
    BYPASS = 266,                  /* BYPASS  */
    BYTES = 267,                   /* BYTES  */
    KBYTES = 268,                  /* KBYTES  */
    KIBYTES = 269,                 /* KIBYTES  */
    MBYTES = 270,                  /* MBYTES  */
    MIBYTES = 271,                 /* MIBYTES  */
    GBYTES = 272,                  /* GBYTES  */
    GIBYTES = 273,                 /* GIBYTES  */
    CALLER_ID_WAIT = 274,          /* CALLER_ID_WAIT  */
    CAN_FLOOD = 275,               /* CAN_FLOOD  */
    CHANNEL = 276,                 /* CHANNEL  */
    CIDR_BITLEN_IPV4 = 277,        /* CIDR_BITLEN_IPV4  */
    CIDR_BITLEN_IPV6 = 278,        /* CIDR_BITLEN_IPV6  */
    CIDR_LEN_IPV4 = 279,           /* CIDR_LEN_IPV4  */
    CIDR_LEN_IPV6 = 280,           /* CIDR_LEN_IPV6  */
    CLASS = 281,                   /* CLASS  */
    CLIENT = 282,                  /* CLIENT  */
    CLOAK = 283,                   /* CLOAK  */
    CLOSE = 284,                   /* CLOSE  */
    CONNECT = 285,                 /* CONNECT  */
    DEFER = 286,                   /* DEFER  */
    DENY = 287,                    /* DENY  */
    DESCRIPTION = 288,             /* DESCRIPTION  */
    DIE = 289,                     /* DIE  */
    DISABLE_DNS = 290,             /* DISABLE_DNS  */
    DISABLE_IDENT = 291,           /* DISABLE_IDENT  */
    DISABLE_FAKE_CHANNELS = 292,   /* DISABLE_FAKE_CHANNELS  */
    DISABLE_REMOTE_COMMANDS = 293, /* DISABLE_REMOTE_COMMANDS  */
    DLINE_MIN_CIDR = 294,          /* DLINE_MIN_CIDR  */
    DLINE_MIN_CIDR6 = 295,         /* DLINE_MIN_CIDR6  */
    EMAIL = 296,                   /* EMAIL  */
    ENABLED = 297,                 /* ENABLED  */
    ENCRYPTED = 298,               /* ENCRYPTED  */
    EXCEED_LIMIT = 299,            /* EXCEED_LIMIT  */
    EXEMPT = 300,                  /* EXEMPT  */
    FLATTEN_LINKS = 301,           /* FLATTEN_LINKS  */
    FLATTEN_LINKS_DELAY = 302,     /* FLATTEN_LINKS_DELAY  */
    FLATTEN_LINKS_FILE = 303,      /* FLATTEN_LINKS_FILE  */
    GECOS = 304,                   /* GECOS  */
    GENERAL = 305,                 /* GENERAL  */
    HIDDEN = 306,                  /* HIDDEN  */
    HIDDEN_NAME = 307,             /* HIDDEN_NAME  */
    HIDE_SERVERS = 308,            /* HIDE_SERVERS  */
    HIDE_SERVICES = 309,           /* HIDE_SERVICES  */
    HOST = 310,                    /* HOST  */
    HUB = 311,                     /* HUB  */
    HUB_MASK = 312,                /* HUB_MASK  */
    INPUT_FLOOD = 313,             /* INPUT_FLOOD  */
    INVISIBLE_ON_CONNECT = 314,    /* INVISIBLE_ON_CONNECT  */
    INVITE_CLIENT_COUNT = 315,     /* INVITE_CLIENT_COUNT  */
    INVITE_CLIENT_TIME = 316,      /* INVITE_CLIENT_TIME  */
    INVITE_DELAY_CHANNEL = 317,    /* INVITE_DELAY_CHANNEL  */
    INVITE_EXPIRE_TIME = 318,      /* INVITE_EXPIRE_TIME  */
    IP = 319,                      /* IP  */
    IRCD_AUTH = 320,               /* IRCD_AUTH  */
    IRCD_FLAGS = 321,              /* IRCD_FLAGS  */
    IRCD_SID = 322,                /* IRCD_SID  */
    JOIN = 323,                    /* JOIN  */
    JOIN_FLOOD_COUNT = 324,        /* JOIN_FLOOD_COUNT  */
    JOIN_FLOOD_TIME = 325,         /* JOIN_FLOOD_TIME  */
    JOIN_PART_SPAM_COUNT = 326,    /* JOIN_PART_SPAM_COUNT  */
    JOIN_PART_SPAM_TIME = 327,     /* JOIN_PART_SPAM_TIME  */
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
    MAX_CLIENTS = 347,             /* MAX_CLIENTS  */
    MAX_INVITES = 348,             /* MAX_INVITES  */
    MAX_KICK_LENGTH = 349,         /* MAX_KICK_LENGTH  */
    MAX_MONITOR = 350,             /* MAX_MONITOR  */
    MAX_NICK_CHANGES = 351,        /* MAX_NICK_CHANGES  */
    MAX_NICK_LENGTH = 352,         /* MAX_NICK_LENGTH  */
    MAX_NICK_TIME = 353,           /* MAX_NICK_TIME  */
    MAX_NUMBER = 354,              /* MAX_NUMBER  */
    MAX_TARGETS = 355,             /* MAX_TARGETS  */
    MAX_TOPIC_LENGTH = 356,        /* MAX_TOPIC_LENGTH  */
    MESSAGE = 357,                 /* MESSAGE  */
    MESSAGE_FLOOD_COUNT = 358,     /* MESSAGE_FLOOD_COUNT  */
    MESSAGE_FLOOD_TIME = 359,      /* MESSAGE_FLOOD_TIME  */
    MIN_NONWILDCARD = 360,         /* MIN_NONWILDCARD  */
    MIN_NONWILDCARD_SIMPLE = 361,  /* MIN_NONWILDCARD_SIMPLE  */
    MODULE = 362,                  /* MODULE  */
    MODULE_BASE_PATH = 363,        /* MODULE_BASE_PATH  */
    MOTD = 364,                    /* MOTD  */
    MOTD_FILE = 365,               /* MOTD_FILE  */
    NAME = 366,                    /* NAME  */
    NEED_IDENT = 367,              /* NEED_IDENT  */
    NEED_PASSWORD = 368,           /* NEED_PASSWORD  */
    NETWORK_DESCRIPTION = 369,     /* NETWORK_DESCRIPTION  */
    NETWORK_NAME = 370,            /* NETWORK_NAME  */
    NICK = 371,                    /* NICK  */
    NO_TILDE = 372,                /* NO_TILDE  */
    NUM_BITS = 373,                /* NUM_BITS  */
    NUMBER_PER_CIDR = 374,         /* NUMBER_PER_CIDR  */
    NUMBER_PER_IP_GLOBAL = 375,    /* NUMBER_PER_IP_GLOBAL  */
    NUMBER_PER_IP_LOCAL = 376,     /* NUMBER_PER_IP_LOCAL  */
    OPER_UMODES = 377,             /* OPER_UMODES  */
    OPERATOR = 378,                /* OPERATOR  */
    OPERS_BYPASS_CALLERID = 379,   /* OPERS_BYPASS_CALLERID  */
    PACE_WAIT = 380,               /* PACE_WAIT  */
    PACE_WAIT_SIMPLE = 381,        /* PACE_WAIT_SIMPLE  */
    PASSWORD = 382,                /* PASSWORD  */
    PING_COOKIE = 383,             /* PING_COOKIE  */
    PING_TIME = 384,               /* PING_TIME  */
    PORT = 385,                    /* PORT  */
    REASON = 386,                  /* REASON  */
    REGISTRATION_TIMEOUT = 387,    /* REGISTRATION_TIMEOUT  */
    REHASH = 388,                  /* REHASH  */
    REMOTE = 389,                  /* REMOTE  */
    REMOTEBAN = 390,               /* REMOTEBAN  */
    REQUIRED = 391,                /* REQUIRED  */
    RESIDENT = 392,                /* RESIDENT  */
    RESV = 393,                    /* RESV  */
    RESV_EXEMPT = 394,             /* RESV_EXEMPT  */
    RETRY_DELAY = 395,             /* RETRY_DELAY  */
    SASL_SERVICE = 396,            /* SASL_SERVICE  */
    SECRET = 397,                  /* SECRET  */
    SECONDS = 398,                 /* SECONDS  */
    MINUTES = 399,                 /* MINUTES  */
    HOURS = 400,                   /* HOURS  */
    DAYS = 401,                    /* DAYS  */
    WEEKS = 402,                   /* WEEKS  */
    SEND_PASSWORD = 403,           /* SEND_PASSWORD  */
    SENDQ = 404,                   /* SENDQ  */
    SERVERHIDE = 405,              /* SERVERHIDE  */
    SERVERINFO = 406,              /* SERVERINFO  */
    SHORT_MOTD = 407,              /* SHORT_MOTD  */
    SPECIALS_IN_IDENT = 408,       /* SPECIALS_IN_IDENT  */
    SPOOF = 409,                   /* SPOOF  */
    SQUIT = 410,                   /* SQUIT  */
    STATS_E_DISABLED = 411,        /* STATS_E_DISABLED  */
    STATS_U_OPER_ONLY = 412,       /* STATS_U_OPER_ONLY  */
    SUFFIX = 413,                  /* SUFFIX  */
    T_ALL = 414,                   /* T_ALL  */
    T_BIND = 415,                  /* T_BIND  */
    T_COMMAND = 416,               /* T_COMMAND  */
    T_CLUSTER = 417,               /* T_CLUSTER  */
    T_DEBUG = 418,                 /* T_DEBUG  */
    T_DLINE = 419,                 /* T_DLINE  */
    T_FILE = 420,                  /* T_FILE  */
    T_GLOBOPS = 421,               /* T_GLOBOPS  */
    T_IPV4 = 422,                  /* T_IPV4  */
    T_IPV6 = 423,                  /* T_IPV6  */
    T_LOCOPS = 424,                /* T_LOCOPS  */
    T_LOG = 425,                   /* T_LOG  */
    T_PREPEND = 426,               /* T_PREPEND  */
    T_PSEUDO = 427,                /* T_PSEUDO  */
    T_RECVQ = 428,                 /* T_RECVQ  */
    T_RESTART = 429,               /* T_RESTART  */
    T_SERVER = 430,                /* T_SERVER  */
    T_SERVICE = 431,               /* T_SERVICE  */
    T_SHARED = 432,                /* T_SHARED  */
    T_SIZE = 433,                  /* T_SIZE  */
    T_TARGET = 434,                /* T_TARGET  */
    T_TLS = 435,                   /* T_TLS  */
    T_UMODES = 436,                /* T_UMODES  */
    T_UNDLINE = 437,               /* T_UNDLINE  */
    T_UNLIMITED = 438,             /* T_UNLIMITED  */
    T_UNRESV = 439,                /* T_UNRESV  */
    T_UNXLINE = 440,               /* T_UNXLINE  */
    T_WEBIRC = 441,                /* T_WEBIRC  */
    TBOOL = 442,                   /* TBOOL  */
    THROTTLE_COUNT = 443,          /* THROTTLE_COUNT  */
    THROTTLE_TIME = 444,           /* THROTTLE_TIME  */
    TIMEOUT = 445,                 /* TIMEOUT  */
    TLS_CERTIFICATE_FILE = 446,    /* TLS_CERTIFICATE_FILE  */
    TLS_CERTIFICATE_FINGERPRINT = 447, /* TLS_CERTIFICATE_FINGERPRINT  */
    TLS_PRIVATE_KEY_FILE = 448,    /* TLS_PRIVATE_KEY_FILE  */
    TLS_CONNECTION_REQUIRED = 449, /* TLS_CONNECTION_REQUIRED  */
    TS_MAX_DELTA = 450,            /* TS_MAX_DELTA  */
    TS_WARN_DELTA = 451,           /* TS_WARN_DELTA  */
    TWODOTS = 452,                 /* TWODOTS  */
    TYPE = 453,                    /* TYPE  */
    UNKLINE = 454,                 /* UNKLINE  */
    USE_LOGGING = 455,             /* USE_LOGGING  */
    USER = 456,                    /* USER  */
    WARN_NO_CONNECT_BLOCK = 457,   /* WARN_NO_CONNECT_BLOCK  */
    WHOIS = 458,                   /* WHOIS  */
    WHOWAS_HISTORY_LENGTH = 459,   /* WHOWAS_HISTORY_LENGTH  */
    XLINE = 460,                   /* XLINE  */
    XLINE_EXEMPT = 461,            /* XLINE_EXEMPT  */
    QSTRING = 462,                 /* QSTRING  */
    DECIMAL = 463,                 /* DECIMAL  */
    NUMBER = 464                   /* NUMBER  */
  };
  typedef enum yytokentype yytoken_kind_t;
#endif

/* Value type.  */
#if ! defined YYSTYPE && ! defined YYSTYPE_IS_DECLARED
union YYSTYPE
{
#line 242 "conf_parser.y"

  bool boolean;
  uintmax_t uintmax_number;
  unsigned int unsigned_number;
  uint32_t uint32_number;
  size_t size_number;
  char *string;

#line 290 "conf_parser.h"

};
typedef union YYSTYPE YYSTYPE;
# define YYSTYPE_IS_TRIVIAL 1
# define YYSTYPE_IS_DECLARED 1
#endif


extern YYSTYPE yylval;


int yyparse (void);


#endif /* !YY_YY_CONF_PARSER_H_INCLUDED  */
