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
#line 53 "engines/director/lingo/lingo-gr.y"

#define FORBIDDEN_SYMBOL_EXCEPTION_FILE
#define FORBIDDEN_SYMBOL_EXCEPTION_fprintf
#define FORBIDDEN_SYMBOL_EXCEPTION_fwrite
#define FORBIDDEN_SYMBOL_EXCEPTION_fread
#define FORBIDDEN_SYMBOL_EXCEPTION_stdin
#define FORBIDDEN_SYMBOL_EXCEPTION_stdout
#define FORBIDDEN_SYMBOL_EXCEPTION_stderr
#define FORBIDDEN_SYMBOL_EXCEPTION_exit
#define FORBIDDEN_SYMBOL_EXCEPTION_getc

#include "common/endian.h"
#include "common/hash-str.h"
#include "common/rect.h"

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-ast.h"
#include "director/lingo/lingo-code.h"
#include "director/lingo/lingo-codegen.h"
#include "director/lingo/lingo-gr.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-the.h"

extern int yylex();

using namespace Director;

// if we have the trim garbage flag on, and we encounter
// an unwelcome surprise in an expression, use everything up until
// the first failing token.
#define TRIM_GARBAGE(src, target) \
	if (g_lingo->_compiler->_trimGarbage) { \
		if (g_lingo->_compiler->_quietErrors) \
			debugC(1, kDebugCompile, "Trimming garbage and continuing."); \
		else \
			warning("Trimming garbage and continuing.");	\
		src = target;	\
		yyerrok; \
	} else { \
		src = nullptr; \
		YYABORT; \
	}	\


static void yyerror(const char *s) {
	LingoCompiler *compiler = g_lingo->_compiler;
	compiler->_hadError = true;
	// value() and do retry on the text cut before this error, and the
	// caller reports it if that fails too: stay quiet
	if (compiler->_quietErrors && compiler->_trimGarbage) {
		debugC(1, kDebugCompile, "LINGO: %s at line %d col %d, trimming the rest", s, compiler->_linenumber, compiler->_colnumber);
		return;
	}
	warning("%s  LINGO: %s at line %d col %d in %s id: %d",
		(g_director->_noFatalLingoError ? "####" : "######################"), s, compiler->_linenumber, compiler->_colnumber, scriptType2str(compiler->_assemblyContext->_scriptType),
		compiler->_assemblyContext->_id);
	if (compiler->_lines[2] != compiler->_lines[1])
		warning("# %3d: %s", compiler->_linenumber - 2, Common::String(compiler->_lines[2], compiler->_lines[1] - 1).c_str());

	if (compiler->_lines[1] != compiler->_lines[0])
		warning("# %3d: %s", compiler->_linenumber - 1, Common::String(compiler->_lines[1], compiler->_lines[0] - 1).c_str());

	const char *ptr = compiler->_lines[0];

	while (*ptr && *ptr != '\n')
		ptr++;

	warning("# %3d: %s", compiler->_linenumber, Common::String(compiler->_lines[0], ptr).c_str());

	Common::String arrow;
	for (uint i = 0; i < compiler->_colnumber; i++)
		arrow += ' ';

	warning("#      %s^ about here", arrow.c_str());
}

static NodeList *singleArg(Node *arg) {
	NodeList *args = new NodeList;
	args->push_back(arg);
	return args;
}

static void checkEnd(Common::String *token, Common::String *expect, bool required) {
	if (required) {
		if (token->compareToIgnoreCase(*expect)) {
			Common::String err = Common::String::format("end mismatch. Expected %s but got %s", expect->c_str(), token->c_str());
			yyerror(err.c_str());
		}
	}
}


#line 165 "engines/director/lingo/lingo-gr.cpp"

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

#include "lingo-gr.h"
/* Symbol kind.  */
enum yysymbol_kind_t
{
  YYSYMBOL_YYEMPTY = -2,
  YYSYMBOL_YYEOF = 0,                      /* "end of file"  */
  YYSYMBOL_YYerror = 1,                    /* error  */
  YYSYMBOL_YYUNDEF = 2,                    /* "invalid token"  */
  YYSYMBOL_tUNARY = 3,                     /* tUNARY  */
  YYSYMBOL_tINT = 4,                       /* tINT  */
  YYSYMBOL_tFLOAT = 5,                     /* tFLOAT  */
  YYSYMBOL_tVARID = 6,                     /* tVARID  */
  YYSYMBOL_tSTRING = 7,                    /* tSTRING  */
  YYSYMBOL_tSYMBOL = 8,                    /* tSYMBOL  */
  YYSYMBOL_tDOTID = 9,                     /* tDOTID  */
  YYSYMBOL_tENDCLAUSE = 10,                /* tENDCLAUSE  */
  YYSYMBOL_tCAST = 11,                     /* tCAST  */
  YYSYMBOL_tFIELD = 12,                    /* tFIELD  */
  YYSYMBOL_tSCRIPT = 13,                   /* tSCRIPT  */
  YYSYMBOL_tWINDOW = 14,                   /* tWINDOW  */
  YYSYMBOL_tMEMBER = 15,                   /* tMEMBER  */
  YYSYMBOL_tCASTLIB = 16,                  /* tCASTLIB  */
  YYSYMBOL_tDELETE = 17,                   /* tDELETE  */
  YYSYMBOL_tDOWN = 18,                     /* tDOWN  */
  YYSYMBOL_tELSE = 19,                     /* tELSE  */
  YYSYMBOL_tEXIT = 20,                     /* tEXIT  */
  YYSYMBOL_tFRAME = 21,                    /* tFRAME  */
  YYSYMBOL_tGLOBAL = 22,                   /* tGLOBAL  */
  YYSYMBOL_tGO = 23,                       /* tGO  */
  YYSYMBOL_tHILITE = 24,                   /* tHILITE  */
  YYSYMBOL_tIF = 25,                       /* tIF  */
  YYSYMBOL_tIN = 26,                       /* tIN  */
  YYSYMBOL_tINTO = 27,                     /* tINTO  */
  YYSYMBOL_tMACRO = 28,                    /* tMACRO  */
  YYSYMBOL_tRETURN = 29,                   /* tRETURN  */
  YYSYMBOL_tMOVIE = 30,                    /* tMOVIE  */
  YYSYMBOL_tNEXT = 31,                     /* tNEXT  */
  YYSYMBOL_tOF = 32,                       /* tOF  */
  YYSYMBOL_tPREVIOUS = 33,                 /* tPREVIOUS  */
  YYSYMBOL_tPUT = 34,                      /* tPUT  */
  YYSYMBOL_tREPEAT = 35,                   /* tREPEAT  */
  YYSYMBOL_tSET = 36,                      /* tSET  */
  YYSYMBOL_tTHEN = 37,                     /* tTHEN  */
  YYSYMBOL_tTO = 38,                       /* tTO  */
  YYSYMBOL_tWHEN = 39,                     /* tWHEN  */
  YYSYMBOL_tWITH = 40,                     /* tWITH  */
  YYSYMBOL_tWHILE = 41,                    /* tWHILE  */
  YYSYMBOL_tFACTORY = 42,                  /* tFACTORY  */
  YYSYMBOL_tOPEN = 43,                     /* tOPEN  */
  YYSYMBOL_tPLAY = 44,                     /* tPLAY  */
  YYSYMBOL_tINSTANCE = 45,                 /* tINSTANCE  */
  YYSYMBOL_tGE = 46,                       /* tGE  */
  YYSYMBOL_tLE = 47,                       /* tLE  */
  YYSYMBOL_tEQ = 48,                       /* tEQ  */
  YYSYMBOL_tNEQ = 49,                      /* tNEQ  */
  YYSYMBOL_tAND = 50,                      /* tAND  */
  YYSYMBOL_tOR = 51,                       /* tOR  */
  YYSYMBOL_tNOT = 52,                      /* tNOT  */
  YYSYMBOL_tMOD = 53,                      /* tMOD  */
  YYSYMBOL_tAFTER = 54,                    /* tAFTER  */
  YYSYMBOL_tBEFORE = 55,                   /* tBEFORE  */
  YYSYMBOL_tCONCAT = 56,                   /* tCONCAT  */
  YYSYMBOL_tCONTAINS = 57,                 /* tCONTAINS  */
  YYSYMBOL_tSTARTS = 58,                   /* tSTARTS  */
  YYSYMBOL_tCHAR = 59,                     /* tCHAR  */
  YYSYMBOL_tCHARS = 60,                    /* tCHARS  */
  YYSYMBOL_tITEM = 61,                     /* tITEM  */
  YYSYMBOL_tITEMS = 62,                    /* tITEMS  */
  YYSYMBOL_tLINE = 63,                     /* tLINE  */
  YYSYMBOL_tLINES = 64,                    /* tLINES  */
  YYSYMBOL_tWORD = 65,                     /* tWORD  */
  YYSYMBOL_tWORDS = 66,                    /* tWORDS  */
  YYSYMBOL_tABBREVIATED = 67,              /* tABBREVIATED  */
  YYSYMBOL_tABBREV = 68,                   /* tABBREV  */
  YYSYMBOL_tABBR = 69,                     /* tABBR  */
  YYSYMBOL_tLONG = 70,                     /* tLONG  */
  YYSYMBOL_tSHORT = 71,                    /* tSHORT  */
  YYSYMBOL_tDATE = 72,                     /* tDATE  */
  YYSYMBOL_tLAST = 73,                     /* tLAST  */
  YYSYMBOL_tMENU = 74,                     /* tMENU  */
  YYSYMBOL_tMENUS = 75,                    /* tMENUS  */
  YYSYMBOL_tMENUITEM = 76,                 /* tMENUITEM  */
  YYSYMBOL_tMENUITEMS = 77,                /* tMENUITEMS  */
  YYSYMBOL_tNUMBER = 78,                   /* tNUMBER  */
  YYSYMBOL_tTHE = 79,                      /* tTHE  */
  YYSYMBOL_tTIME = 80,                     /* tTIME  */
  YYSYMBOL_tXTRAS = 81,                    /* tXTRAS  */
  YYSYMBOL_tCASTLIBS = 82,                 /* tCASTLIBS  */
  YYSYMBOL_tSOUND = 83,                    /* tSOUND  */
  YYSYMBOL_tSPRITE = 84,                   /* tSPRITE  */
  YYSYMBOL_tINTERSECTS = 85,               /* tINTERSECTS  */
  YYSYMBOL_tWITHIN = 86,                   /* tWITHIN  */
  YYSYMBOL_tTELL = 87,                     /* tTELL  */
  YYSYMBOL_tPROPERTY = 88,                 /* tPROPERTY  */
  YYSYMBOL_tON = 89,                       /* tON  */
  YYSYMBOL_tMETHOD = 90,                   /* tMETHOD  */
  YYSYMBOL_tENDIF = 91,                    /* tENDIF  */
  YYSYMBOL_tENDREPEAT = 92,                /* tENDREPEAT  */
  YYSYMBOL_tENDTELL = 93,                  /* tENDTELL  */
  YYSYMBOL_tASSERTERROR = 94,              /* tASSERTERROR  */
  YYSYMBOL_tINDEX = 95,                    /* tINDEX  */
  YYSYMBOL_tRANGE = 96,                    /* tRANGE  */
  YYSYMBOL_97_ = 97,                       /* '<'  */
  YYSYMBOL_98_ = 98,                       /* '>'  */
  YYSYMBOL_99_ = 99,                       /* '&'  */
  YYSYMBOL_100_ = 100,                     /* '+'  */
  YYSYMBOL_101_ = 101,                     /* '-'  */
  YYSYMBOL_102_ = 102,                     /* '*'  */
  YYSYMBOL_103_ = 103,                     /* '/'  */
  YYSYMBOL_104_n_ = 104,                   /* '\n'  */
  YYSYMBOL_105_ = 105,                     /* ','  */
  YYSYMBOL_106_ = 106,                     /* '('  */
  YYSYMBOL_107_ = 107,                     /* ')'  */
  YYSYMBOL_108_ = 108,                     /* ']'  */
  YYSYMBOL_109_ = 109,                     /* '['  */
  YYSYMBOL_110_ = 110,                     /* ':'  */
  YYSYMBOL_YYACCEPT = 111,                 /* $accept  */
  YYSYMBOL_script = 112,                   /* script  */
  YYSYMBOL_scriptpartlist = 113,           /* scriptpartlist  */
  YYSYMBOL_scriptpart = 114,               /* scriptpart  */
  YYSYMBOL_macro = 115,                    /* macro  */
  YYSYMBOL_factory = 116,                  /* factory  */
  YYSYMBOL_method = 117,                   /* method  */
  YYSYMBOL_methodlist = 118,               /* methodlist  */
  YYSYMBOL_nonemptymethodlist = 119,       /* nonemptymethodlist  */
  YYSYMBOL_methodlistline = 120,           /* methodlistline  */
  YYSYMBOL_handler = 121,                  /* handler  */
  YYSYMBOL_endargdef = 122,                /* endargdef  */
  YYSYMBOL_CMDID = 123,                    /* CMDID  */
  YYSYMBOL_ID = 124,                       /* ID  */
  YYSYMBOL_idlist = 125,                   /* idlist  */
  YYSYMBOL_nonemptyidlist = 126,           /* nonemptyidlist  */
  YYSYMBOL_stmt = 127,                     /* stmt  */
  YYSYMBOL_stmt_insideif = 128,            /* stmt_insideif  */
  YYSYMBOL_stmtoneliner = 129,             /* stmtoneliner  */
  YYSYMBOL_proc = 130,                     /* proc  */
  YYSYMBOL_cmdargs = 131,                  /* cmdargs  */
  YYSYMBOL_cmdarglist = 132,               /* cmdarglist  */
  YYSYMBOL_trailingcomma = 133,            /* trailingcomma  */
  YYSYMBOL_frameargs = 134,                /* frameargs  */
  YYSYMBOL_asgn = 135,                     /* asgn  */
  YYSYMBOL_to = 136,                       /* to  */
  YYSYMBOL_definevars = 137,               /* definevars  */
  YYSYMBOL_ifstmt = 138,                   /* ifstmt  */
  YYSYMBOL_ifelsestmt = 139,               /* ifelsestmt  */
  YYSYMBOL_endif = 140,                    /* endif  */
  YYSYMBOL_loop = 141,                     /* loop  */
  YYSYMBOL_tell = 142,                     /* tell  */
  YYSYMBOL_when = 143,                     /* when  */
  YYSYMBOL_stmtlist = 144,                 /* stmtlist  */
  YYSYMBOL_nonemptystmtlist = 145,         /* nonemptystmtlist  */
  YYSYMBOL_stmtlistline = 146,             /* stmtlistline  */
  YYSYMBOL_stmtlist_insideif = 147,        /* stmtlist_insideif  */
  YYSYMBOL_nonemptystmtlist_insideif = 148, /* nonemptystmtlist_insideif  */
  YYSYMBOL_stmtlistline_insideif = 149,    /* stmtlistline_insideif  */
  YYSYMBOL_simpleexpr_nounarymath = 150,   /* simpleexpr_nounarymath  */
  YYSYMBOL_call = 151,                     /* call  */
  YYSYMBOL_dotted = 152,                   /* dotted  */
  YYSYMBOL_dotobj = 153,                   /* dotobj  */
  YYSYMBOL_index = 154,                    /* index  */
  YYSYMBOL_subscript = 155,                /* subscript  */
  YYSYMBOL_stmtdotobj = 156,               /* stmtdotobj  */
  YYSYMBOL_stmtindex = 157,                /* stmtindex  */
  YYSYMBOL_parenobj = 158,                 /* parenobj  */
  YYSYMBOL_var = 159,                      /* var  */
  YYSYMBOL_varorchunk = 160,               /* varorchunk  */
  YYSYMBOL_varorthe = 161,                 /* varorthe  */
  YYSYMBOL_chunk = 162,                    /* chunk  */
  YYSYMBOL_chunktype = 163,                /* chunktype  */
  YYSYMBOL_object = 164,                   /* object  */
  YYSYMBOL_refargs = 165,                  /* refargs  */
  YYSYMBOL_the = 166,                      /* the  */
  YYSYMBOL_theobj = 167,                   /* theobj  */
  YYSYMBOL_menu = 168,                     /* menu  */
  YYSYMBOL_thedatetime = 169,              /* thedatetime  */
  YYSYMBOL_thenumberof = 170,              /* thenumberof  */
  YYSYMBOL_inof = 171,                     /* inof  */
  YYSYMBOL_writablethe = 172,              /* writablethe  */
  YYSYMBOL_writabletheobj = 173,           /* writabletheobj  */
  YYSYMBOL_list = 174,                     /* list  */
  YYSYMBOL_proplist = 175,                 /* proplist  */
  YYSYMBOL_proppair = 176,                 /* proppair  */
  YYSYMBOL_unarymath = 177,                /* unarymath  */
  YYSYMBOL_simpleexpr = 178,               /* simpleexpr  */
  YYSYMBOL_expr = 179,                     /* expr  */
  YYSYMBOL_expr_nounarymath = 180,         /* expr_nounarymath  */
  YYSYMBOL_expr_noeq = 181,                /* expr_noeq  */
  YYSYMBOL_sprite = 182,                   /* sprite  */
  YYSYMBOL_spriteref = 183,                /* spriteref  */
  YYSYMBOL_exprlist = 184,                 /* exprlist  */
  YYSYMBOL_nonemptyexprlist = 185          /* nonemptyexprlist  */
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
#define YYFINAL  216
/* YYLAST -- Last index in YYTABLE.  */
#define YYLAST   6957

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  111
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  75
/* YYNRULES -- Number of rules.  */
#define YYNRULES  424
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  855

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   351


/* YYTRANSLATE(TOKEN-NUM) -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex, with out-of-bounds checking.  */
#define YYTRANSLATE(YYX)                                \
  (0 <= (YYX) && (YYX) <= YYMAXUTOK                     \
   ? YY_CAST (yysymbol_kind_t, yytranslate[YYX])        \
   : YYSYMBOL_YYUNDEF)

/* YYTRANSLATE[TOKEN-NUM] -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex.  */
static const yytype_int8 yytranslate[] =
{
       0,     2,     2,     2,     2,     2,     2,     2,     2,     2,
     104,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,    99,     2,
     106,   107,   102,   100,   105,   101,     2,   103,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,   110,     2,
      97,     2,    98,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,   109,     2,   108,     2,     2,     2,     2,     2,     2,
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
      95,    96
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,   243,   243,   245,   251,   258,   259,   260,   261,   262,
     263,   292,   293,   298,   299,   302,   303,   306,   307,   310,
     316,   323,   324,   325,   330,   334,   338,   340,   344,   345,
     346,   353,   354,   355,   356,   357,   358,   359,   360,   361,
     362,   363,   364,   365,   366,   367,   368,   369,   370,   371,
     372,   373,   374,   375,   376,   377,   378,   379,   380,   381,
     382,   383,   384,   385,   386,   387,   388,   389,   390,   391,
     392,   393,   394,   395,   396,   397,   398,   399,   400,   401,
     404,   405,   406,   407,   408,   409,   410,   411,   412,   413,
     414,   415,   416,   417,   418,   419,   420,   421,   422,   423,
     426,   427,   428,   431,   435,   445,   446,   449,   450,   451,
     452,   453,   454,   457,   458,   459,   462,   463,   464,   465,
     466,   467,   468,   469,   470,   471,   472,   473,   474,   475,
     476,   481,   482,   483,   484,   485,   486,   487,   488,   489,
     490,   491,   492,   493,   494,   495,   496,   497,   498,   499,
     500,   503,   506,   511,   513,   516,   521,   525,   531,   541,
     546,   551,   554,   559,   559,   565,   570,   576,   582,   588,
     596,   597,   598,   599,   600,   601,   602,   603,   606,   607,
     608,   609,   610,   611,   612,   615,   615,   617,   618,   619,
     620,   621,   622,   625,   629,   631,   635,   641,   645,   649,
     653,   660,   662,   664,   666,   668,   670,   672,   674,   676,
     680,   684,   686,   690,   692,   693,   697,   703,   710,   711,
     714,   715,   719,   725,   732,   733,   739,   740,   741,   742,
     743,   744,   745,   746,   747,   753,   758,   759,   760,   761,
     762,   763,   766,   767,   771,   772,   773,   776,   777,   778,
     779,   780,   781,   782,   783,   786,   787,   788,   789,   794,
     795,   796,   799,   800,   806,   807,   808,   811,   812,   813,
     816,   817,   818,   819,   824,   826,   828,   829,   830,   833,
     834,   835,   836,   839,   840,   845,   846,   851,   852,   853,
     855,   857,   859,   861,   863,   865,   867,   869,   872,   873,
     874,   875,   878,   879,   880,   883,   888,   891,   896,   902,
     903,   904,   905,   906,   909,   910,   911,   912,   913,   916,
     918,   919,   920,   921,   922,   923,   924,   925,   926,   927,
     931,   932,   933,   934,   935,   936,   937,   938,   941,   941,
     943,   944,   947,   948,   949,   950,   951,   954,   955,   956,
     962,   966,   969,   974,   975,   976,   977,   978,   981,   982,
     985,   986,   990,   991,   992,   993,   994,   995,   996,   997,
     998,   999,  1000,  1001,  1002,  1003,  1004,  1005,  1006,  1007,
    1008,  1015,  1016,  1017,  1018,  1019,  1020,  1021,  1022,  1023,
    1024,  1025,  1026,  1027,  1028,  1029,  1030,  1031,  1032,  1033,
    1036,  1037,  1038,  1039,  1040,  1041,  1042,  1043,  1044,  1045,
    1046,  1047,  1048,  1049,  1050,  1051,  1052,  1053,  1056,  1057,
    1062,  1065,  1066,  1069,  1073
};
#endif

/** Accessing symbol of state STATE.  */
#define YY_ACCESSING_SYMBOL(State) YY_CAST (yysymbol_kind_t, yystos[State])

#if 1
/* The user-facing name of the symbol whose (internal) number is
   YYSYMBOL.  No bounds checking.  */
static const char *yysymbol_name (yysymbol_kind_t yysymbol) YY_ATTRIBUTE_UNUSED;

static const char *
yysymbol_name (yysymbol_kind_t yysymbol)
{
  static const char *const yy_sname[] =
  {
  "end of file", "error", "invalid token", "tUNARY", "tINT", "tFLOAT",
  "tVARID", "tSTRING", "tSYMBOL", "tDOTID", "tENDCLAUSE", "tCAST",
  "tFIELD", "tSCRIPT", "tWINDOW", "tMEMBER", "tCASTLIB", "tDELETE",
  "tDOWN", "tELSE", "tEXIT", "tFRAME", "tGLOBAL", "tGO", "tHILITE", "tIF",
  "tIN", "tINTO", "tMACRO", "tRETURN", "tMOVIE", "tNEXT", "tOF",
  "tPREVIOUS", "tPUT", "tREPEAT", "tSET", "tTHEN", "tTO", "tWHEN", "tWITH",
  "tWHILE", "tFACTORY", "tOPEN", "tPLAY", "tINSTANCE", "tGE", "tLE", "tEQ",
  "tNEQ", "tAND", "tOR", "tNOT", "tMOD", "tAFTER", "tBEFORE", "tCONCAT",
  "tCONTAINS", "tSTARTS", "tCHAR", "tCHARS", "tITEM", "tITEMS", "tLINE",
  "tLINES", "tWORD", "tWORDS", "tABBREVIATED", "tABBREV", "tABBR", "tLONG",
  "tSHORT", "tDATE", "tLAST", "tMENU", "tMENUS", "tMENUITEM", "tMENUITEMS",
  "tNUMBER", "tTHE", "tTIME", "tXTRAS", "tCASTLIBS", "tSOUND", "tSPRITE",
  "tINTERSECTS", "tWITHIN", "tTELL", "tPROPERTY", "tON", "tMETHOD",
  "tENDIF", "tENDREPEAT", "tENDTELL", "tASSERTERROR", "tINDEX", "tRANGE",
  "'<'", "'>'", "'&'", "'+'", "'-'", "'*'", "'/'", "'\\n'", "','", "'('",
  "')'", "']'", "'['", "':'", "$accept", "script", "scriptpartlist",
  "scriptpart", "macro", "factory", "method", "methodlist",
  "nonemptymethodlist", "methodlistline", "handler", "endargdef", "CMDID",
  "ID", "idlist", "nonemptyidlist", "stmt", "stmt_insideif",
  "stmtoneliner", "proc", "cmdargs", "cmdarglist", "trailingcomma",
  "frameargs", "asgn", "to", "definevars", "ifstmt", "ifelsestmt", "endif",
  "loop", "tell", "when", "stmtlist", "nonemptystmtlist", "stmtlistline",
  "stmtlist_insideif", "nonemptystmtlist_insideif",
  "stmtlistline_insideif", "simpleexpr_nounarymath", "call", "dotted",
  "dotobj", "index", "subscript", "stmtdotobj", "stmtindex", "parenobj",
  "var", "varorchunk", "varorthe", "chunk", "chunktype", "object",
  "refargs", "the", "theobj", "menu", "thedatetime", "thenumberof", "inof",
  "writablethe", "writabletheobj", "list", "proplist", "proppair",
  "unarymath", "simpleexpr", "expr", "expr_nounarymath", "expr_noeq",
  "sprite", "spriteref", "exprlist", "nonemptyexprlist", YY_NULLPTR
  };
  return yy_sname[yysymbol];
}
#endif

#define YYPACT_NINF (-695)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-363)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
    5139,  -695,  5610,  -695,  -695,  -695,  -695,  -695,  -695,  4732,
    -695,    42,  -695,  5610,  2935,  4732,  3041,  -695,  -695,  5610,
    1132,  -695,    26,  -695,  -695,  3147,    50,  4833,  -695,   -67,
    -695,  -695,  5610,  3147,  2935,  5610,  -695,  -695,  -695,  -695,
    -695,  -695,  -695,  -695,  -695,  -695,  -695,  -695,  -695,  -695,
    -695,  -695,  -695,  -695,  -695,  -695,  -695,  5610,  -695,  -695,
    -695,  -695,  -695,  3041,  5610,  5610,   -38,  5865,  -695,    79,
    5139,  -695,  -695,  -695,  -695,  1981,  -695,  -695,  -695,  -695,
    -695,  -695,  -695,  -695,  -695,  -695,  -695,    11,    33,    55,
    -695,  -695,  -695,  -695,  -695,  -695,  -695,  -695,  -695,  -695,
    -695,  -695,  -695,  -695,  -695,  -695,  -695,  -695,  -695,  -695,
    -695,  -695,  -695,  -695,  -695,   144,  -695,  -695,  3253,  3359,
       7,    16,  3465,  3571,  3041,  3041,  3041,  3041,  5695,    20,
    3041,  1238,    -8,  -695,  -695,    43,     4,  -695,    21,  -695,
      13,    24,  -695,  -695,    28,    37,  -695,  -695,  -695,  -695,
    3677,  3783,  3041,  3041,  3889,  5780,  3995,  3889,  3889,  2087,
     198,    35,  4525,    39,  -695,    46,    92,   101,  -695,  -695,
    -695,  -695,  -695,  -695,   106,  -695,  -695,  1345,  -695,  -695,
      25,    45,  3041,  6133,  5610,   131,  -695,   210,    47,    48,
    1451,  5610,  3041,   104,   126,   158,  5610,    -8,   107,    56,
    -695,   196,  -695,  -695,    49,    52,  1557,    53,    57,    67,
      12,   117,    68,  5610,  -695,  -695,  -695,  -695,  3041,  3041,
    2193,    72,  -695,  1663,   177,  -695,  3041,  3041,  -695,  5610,
    4101,  2299,  -695,   254,  2299,  -695,  -695,  3041,  3041,  2299,
    -695,   260,  2299,  -695,   747,  5944,  5980,  6002,   366,   189,
    3041,  6453,   188,   190,   234,   239,   246,   170,   142,  -695,
    6783,   256,   263,  2405,  -695,   265,  -695,  -695,   270,  -695,
    -695,   271,  -695,   288,  -695,  5610,  2299,  -695,  2299,  -695,
    1769,  6783,  -695,   133,   252,   268,   273,   275,   340,    19,
    3041,  6712,  6770,  -695,  -695,  -695,  4631,  6217,  2405,   290,
    -695,  3041,  -695,  -695,  6796,  -695,   292,  -695,   347,  3041,
    3041,  3041,  3041,  3041,  3041,  3041,  3041,  3041,  3041,  3041,
    3041,  3041,  3041,  3041,  3041,  3041,  3041,  -695,  6796,  -695,
     293,  -695,  6478,  4932,    75,  -695,   295,  -695,   296,  -695,
     300,  -695,  4732,  4732,  4732,    54,   712,  3041,  3041,  3041,
      12,    27,  -695,  -695,  3041,   306,     5,   307,  -695,  3041,
     308,  -695,   311,  -695,   312,  -695,  4207,  -695,   313,  5865,
    5233,   317,  -695,    77,   823,  6154,   111,  6254,   322,  -695,
    3041,  -695,  2511,  -695,   839,   907,  -695,  -695,  -695,  6279,
     389,  6292,  6491,  6515,  6316,   414,  6354,  3889,  3041,  3889,
    3041,  3889,  3041,  3889,  3041,  -695,  -695,  -695,  -695,   245,
    -695,  6553,  -695,  3041,  3041,  3041,  3041,  -695,  3041,  4313,
    -695,  -695,  3041,  -695,   332,  2617,  -695,  -695,  -695,  -695,
    6378,  6391,   409,  6796,  -695,  -695,  -695,  -695,  -695,  -695,
    -695,  -695,  -695,  -695,  1875,  4419,  6577,  3889,  3889,  1011,
    2723,   112,  4631,  -695,  6783,  3041,  3041,  3041,  3041,  3041,
    3041,  3041,  3041,  3041,  3041,  3041,  3041,  3041,  3041,  3041,
    3041,  3041,  -695,  3041,   226,   226,   226,   226,   500,   500,
    -695,   151,   226,   226,   226,   226,   151,     9,     9,  -695,
    -695,  6783,  -695,   337,  5515,   425,   341,  5233,  -695,  -695,
    -695,    81,  -695,    82,  -695,    87,    95,  3041,  3041,   342,
    5233,  6590,  6416,  6615,   927,     5,  5610,  5610,  -695,  -695,
    -695,     5,  -695,  -695,  6677,  -695,  -695,  -695,  3041,  3041,
    3041,  3995,  -695,  -695,  5233,  -695,  -695,  -695,   355,  5233,
    -695,  -695,   345,  5233,   346,  -695,  3041,  -695,  2723,   127,
    -695,  6690,   349,   332,   352,  -695,   362,  -695,  2829,  3889,
     128,  -695,  -695,  2829,   135,  3889,   136,  -695,  5019,  -695,
    6038,  -695,  6060,  -695,  6096,  -695,  -695,  3889,  -695,  6783,
    6783,  6783,  6783,  6783,  -695,  6783,  6783,  3041,   357,  -695,
     332,   141,   160,  3041,   245,   245,   245,   245,  3889,  -695,
    3889,   245,  -695,  -695,  3889,  4101,  -695,  -695,  -695,  -695,
     183,  -695,  -695,  3041,   361,  -695,   332,  6652,   226,   226,
     226,   226,   500,   500,  -695,   151,   226,   226,   226,   226,
     151,     9,     9,  -695,  -695,  6783,  5515,  -695,  -695,    86,
    5515,  -695,  5327,  5233,  -695,   363,  -695,   365,  -695,   367,
    -695,  4981,  5922,  5233,   378,  -695,  3041,  -695,  -695,   368,
    -695,  -695,   197,  5610,  -695,  -695,  -695,  6854,  -695,  6118,
    6854,  -695,  6854,   398,   388,  -695,  5233,   485,  -695,  6191,
     332,  -695,  -695,   391,  -695,  -695,  -695,   332,  -695,   332,
    -695,  3889,  3889,  3889,  3889,  -695,  -695,   392,  6783,  3889,
    3889,  3889,  3889,  -695,   464,   426,  -695,  -695,   332,  -695,
     394,  3041,   395,   412,  5421,   400,  -695,  -695,  5515,  -695,
    -695,  -695,  -695,  -695,   401,  5233,   468,  3041,   415,   404,
     332,  -695,  -695,    96,  3041,  3041,  3041,  3041,  3041,  3041,
    3041,  3041,  3041,  3041,  3041,  3041,  3041,  3041,  3041,  3041,
     435,   410,  -695,   507,  5610,  -695,   413,   417,   420,   421,
    -695,  -695,  -695,  -695,  -695,  -695,  -695,  -695,  -695,   445,
    3889,  -695,   422,  -695,   332,  -695,  -695,  5515,  -695,  -695,
     412,  5233,   430,  3041,  5006,   428,  -695,   423,   429,  5233,
     333,   333,   333,  5908,  5908,  -695,   360,   333,   333,   333,
     333,   360,    32,    32,  -695,  -695,  3041,  -695,  5610,   214,
     200,  -695,  -695,   220,  3889,  -695,   431,   412,  -695,   443,
     433,  5040,   436,  5233,  -695,  -695,  5233,  -695,  6854,   217,
    -695,  -695,  -695,  -695,   437,  -695,   438,  5233,  5233,   458,
    -695,  -695,  -695,  5233,   460,   462,   451,   467,   457,   459,
    -695,   461,  -695,  -695,  -695
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int16 yydefact[] =
{
       0,    31,    28,    37,    44,    66,    75,    56,    38,    42,
      43,     0,    45,   100,   151,    46,     0,    47,    49,     0,
       0,    60,    61,    63,    64,   151,    65,     0,    73,     0,
      76,    74,     0,   151,   151,   100,    35,    36,    39,    40,
      50,    51,    53,    54,    78,    79,    32,    33,    34,    55,
      68,    41,    52,    57,    58,    59,    62,    71,    72,    69,
      70,    48,    77,     0,   100,     0,     0,    67,     5,     0,
       2,     3,     6,     7,     8,   151,     9,   105,   107,   113,
     114,   115,   108,   109,   110,   111,   112,     0,   267,     0,
      82,    42,    81,    83,    85,    86,    46,    87,    89,    96,
      61,    95,    65,    97,    99,    84,    92,    93,    88,    71,
      98,    94,    91,    90,    67,     0,    80,    29,    37,    44,
      66,    75,    56,    38,    39,    50,    53,    78,    71,    70,
       0,   421,     0,   247,   248,     0,   249,   251,     0,   250,
       0,     0,   135,   103,     0,   101,   226,   227,   229,   228,
      66,    75,    45,    60,     0,    71,    70,     0,     0,     0,
     275,     0,   163,     0,   360,   231,   232,   233,   237,   238,
     239,   240,   312,   313,   241,   361,   362,   163,   363,   304,
     249,     0,     0,     0,   100,     0,   137,     0,     0,     0,
     163,     0,     0,    44,    56,    38,    71,   275,     0,   249,
     279,     0,   281,   213,     0,     0,   163,     0,     0,     0,
     340,     0,     0,   100,   106,   150,     1,     4,     0,     0,
       0,     0,   270,   163,     0,   272,     0,     0,    10,     0,
      70,     0,   285,   305,     0,   283,   305,     0,     0,     0,
     287,   305,     0,   288,     0,     0,     0,     0,    52,     0,
       0,     0,   226,   227,   229,   228,     0,   275,     0,   350,
     423,     0,   422,     0,   259,   244,   261,   141,     0,   143,
     136,     0,   133,     0,   187,   102,     0,   302,     0,   303,
     165,   166,   230,    32,    33,    34,    55,    68,    62,   309,
       0,   420,     0,   358,   359,   154,   237,     0,     0,     0,
     120,   164,   153,   381,   162,   382,     0,   122,    63,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   164,   152,   160,   142,
       0,   145,     0,     0,     0,   138,     0,   139,     0,   131,
       0,   118,    49,    35,    36,     0,     0,     0,     0,     0,
     340,   244,   185,   186,     0,     0,    17,     0,   128,    76,
       0,   124,     0,   126,     0,   191,     0,   271,     0,     0,
     214,     0,   189,     0,     0,     0,   154,     0,     0,   116,
       0,   147,     0,   273,     0,     0,    30,   420,   306,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   298,   300,   301,   299,     0,
     260,     0,   274,     0,     0,     0,     0,   348,     0,     0,
     349,   347,     0,   242,   163,     0,   144,   134,   188,   104,
       0,     0,    63,   169,   320,   321,   322,   323,   324,   325,
     326,   327,   328,   329,     0,     0,     0,     0,     0,   163,
       0,   236,   237,   121,   161,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   123,     0,   373,   374,   371,   372,   375,   376,
     368,   378,   379,   380,   370,   369,   377,   364,   365,   366,
     367,   159,   146,     0,   220,   193,     0,   214,   140,   132,
     119,   249,   276,     0,   278,     0,     0,     0,     0,     0,
     214,     0,     0,     0,     0,    17,    28,     0,    21,    22,
      13,    18,    19,   129,     0,   125,   127,   192,    57,    58,
      69,    70,   341,   342,   214,   210,   218,   219,     0,   215,
     216,   190,     0,   214,     0,   178,     0,   262,     0,   236,
     117,     0,   268,   163,     0,   181,     0,   183,     0,     0,
     236,   256,   257,     0,   236,     0,   236,   289,     0,   293,
       0,   295,     0,   291,     0,   338,   339,     0,   252,   356,
     357,   355,   353,   354,   351,   352,   424,   164,     0,   245,
     163,   236,   236,     0,    40,    51,    54,    79,    57,   335,
      58,    59,   336,   337,    69,    70,   311,   315,   314,   310,
     236,   418,   419,   164,     0,   155,   163,   163,   392,   393,
     390,   391,   394,   395,   387,   397,   398,   399,   389,   388,
     396,   383,   384,   385,   386,   168,   220,   224,   225,   200,
     221,   222,     0,   214,    11,     0,   170,     0,   172,     0,
     174,     0,     0,   214,     0,   258,     0,   253,   255,     0,
     176,    14,     0,   100,    20,   130,   400,   343,   401,     0,
     345,   400,   346,     0,     0,   217,   214,    26,   179,     0,
     163,   180,   148,     0,   182,   184,   307,   163,   284,   163,
     286,     0,     0,     0,     0,   297,   243,     0,   167,     0,
       0,     0,     0,   319,     0,     0,   317,   318,   163,   157,
       0,   164,     0,   200,     0,     0,   194,   223,   220,   196,
      12,   171,   173,   175,     0,   214,     0,     0,     0,     0,
     163,   177,    23,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   211,    27,    28,   263,     0,   269,     0,     0,
     290,   294,   296,   292,   246,   330,   332,   333,   331,     0,
       0,   334,     0,   156,   163,   234,   195,   220,   198,   201,
     200,   214,     0,     0,     0,     0,   202,     0,     0,   214,
     410,   411,   409,   412,   413,   406,   415,   416,   417,   408,
     407,   414,   402,   403,   404,   405,     0,   212,    28,     0,
     156,   149,   308,   308,     0,   158,     0,   200,   197,     0,
       0,     0,     0,   214,   203,   254,   214,    15,   344,     0,
      24,   316,   235,   199,     0,   208,     0,   214,   214,     0,
      16,    25,   209,   214,     0,     0,     0,     0,     0,     0,
     204,     0,   206,   205,   207
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -695,  -695,  -695,   497,  -695,  -695,  -695,    59,  -695,    51,
    -695,  -511,     0,    -1,   -25,  -695,     2,  -478,   -63,  -695,
     212,  -695,    -2,   535,  -695,  -695,  -695,  -695,  -695,  -694,
    -695,  -695,  -695,  -450,  -695,    31,  -629,  -695,   -69,  -149,
      -6,     8,   548,    15,   -16,  -695,  -695,  -695,    65,  -244,
    -695,    23,  -695,  -695,   119,  -695,   139,  -129,  -695,  -695,
    -216,   554,  -695,    18,  -695,   166,  -695,   301,   164,  -156,
      -5,   383,  -695,  -695,  -120
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
       0,    69,    70,    71,    72,    73,   519,   520,   521,   522,
      74,   115,   116,   160,   144,   145,   537,    77,    78,    79,
     161,   162,   327,   163,    80,   354,    81,    82,    83,   716,
      84,    85,    86,   538,   539,   540,   639,   640,   641,   164,
     165,   166,   135,   167,   264,    87,    88,   137,   168,   503,
     201,   169,   409,   170,   232,   171,   606,   607,   172,   173,
     577,    89,   532,   174,   258,   259,   175,   176,   260,   328,
     667,   178,   179,   261,   424
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
      75,   117,    76,   133,   215,   662,   304,   713,   132,   133,
     209,   262,   143,   303,   132,   516,   638,   134,   184,   776,
     224,   133,   268,   134,   136,   271,   197,   139,   303,   273,
     180,   204,   138,   139,   143,   134,   299,   203,   181,   212,
     306,   303,   199,   140,   366,   139,   330,   644,   338,   340,
     355,   445,   265,   357,   360,  -247,   210,   303,   362,   222,
     654,   188,   315,   143,   213,  -282,   214,    75,   364,   371,
      75,   225,    76,   378,   303,  -282,   496,   141,   542,   216,
     507,   226,  -277,   645,   673,   739,   818,   219,   647,   780,
     191,   192,   200,   677,  -280,   517,   649,   788,   263,   505,
     506,  -248,   508,   227,  -280,   714,   219,   219,   267,   518,
    -249,   324,   325,   237,   219,  -250,   351,   270,   368,   266,
    -264,  -274,   238,   833,   433,   269,   250,   249,   272,   329,
     257,   303,   274,   425,   748,   749,  -265,  -258,   219,   300,
     449,  -247,   275,   307,  -253,  -255,   142,   303,   817,   331,
    -256,   339,   341,   356,   289,   369,   358,   361,   638,   334,
     302,   363,   638,   309,   310,   311,   312,   313,   314,  -257,
     315,   365,   372,   316,   317,   318,   379,   715,   177,   497,
     183,   543,   266,   143,   187,  -277,   646,  -248,   373,   190,
     345,   648,  -252,   720,   367,   350,  -249,   206,   177,   650,
     789,  -250,   219,   728,   315,   434,  -264,  -274,   383,  -266,
     347,   336,   143,   435,   319,   320,   321,   322,   323,   324,
     325,   370,  -265,  -258,   296,   380,   753,   211,   386,  -254,
    -253,  -255,   348,   410,   352,   335,  -256,   189,   235,   223,
     638,   240,   243,   809,   353,   205,   207,   419,   228,   229,
     420,   322,   323,   324,   325,  -257,   309,   310,   311,   312,
     313,   314,   553,   315,   349,   219,   316,   317,   318,   277,
     279,   575,   219,   410,   429,   782,   298,   576,  -252,   315,
     418,   381,   316,   382,   219,   296,   390,   221,   244,   245,
     246,   247,   395,   219,   251,  -266,   617,   829,   413,   638,
     414,   732,   229,   303,   298,   590,   535,   319,   320,   321,
     322,   323,   324,   325,   337,  -254,   280,   281,   830,   229,
     292,   841,   229,   297,   436,   321,   322,   323,   324,   325,
     616,   819,   437,    75,   410,   495,   133,   133,   133,   827,
     438,   197,   197,   197,   415,   440,   332,   442,   439,   416,
     134,   134,   134,   441,   417,   443,   346,   501,   501,   501,
     139,   139,   139,   452,   421,   504,   504,   504,   422,    75,
      75,   425,   444,   839,   426,   427,   840,   473,   699,   700,
     701,   702,   374,   375,   377,   705,   739,   844,   845,   740,
     384,   385,   428,   847,   453,   389,   472,   492,   391,   498,
     499,   392,   393,   394,   500,   559,   396,   502,   502,   502,
     515,   523,   525,   739,   411,   526,   527,   534,   257,   233,
     236,   541,   588,   241,   236,   405,   550,   406,   680,   407,
     565,   408,   745,   746,   747,   748,   749,   587,   687,   593,
     430,   636,   431,   689,   642,   643,   653,   614,   674,   676,
     678,   236,   236,   682,   446,   282,   684,   291,   293,   294,
     746,   747,   748,   749,   696,   454,   685,   721,   709,   722,
     729,   723,   731,   474,   475,   476,   477,   478,   479,   480,
     481,   482,   483,   484,   485,   486,   487,   488,   489,   490,
     491,   751,   752,   708,    75,   754,   769,    75,   757,   764,
     770,   773,   775,   715,   779,   781,   783,   785,   786,   806,
      75,   511,   512,   513,   807,   117,   663,   808,   514,   814,
     810,   811,   820,   524,   669,   670,   672,   812,   813,   815,
     825,   387,   824,   826,    75,   834,   730,   835,   832,    75,
     838,   842,   843,    75,   551,   305,   309,   310,   311,   312,
     846,   683,   848,   315,   849,   850,   316,   317,   318,   851,
     305,   852,   568,   853,   570,   854,   572,   217,   574,   208,
     675,   717,   664,   305,   661,   198,   771,   579,   580,   581,
     582,   202,   583,   585,   609,   584,   586,     0,   697,   305,
       0,   774,     0,     0,     0,     0,     0,   319,   320,   321,
     322,   323,   324,   325,     0,     0,   305,     0,     0,     0,
       0,     0,     0,     0,   710,   712,     0,     0,     0,   618,
     619,   620,   621,   622,   623,   624,   625,   626,   627,   628,
     629,   630,   631,   632,   633,   634,    75,   635,   733,     0,
      75,     0,    75,    75,   719,     0,     0,     0,     0,     0,
       0,     0,     0,    75,     0,     0,     0,     0,     0,     0,
       0,     0,   143,   305,     0,     0,     0,   533,     0,     0,
       0,   651,   652,     0,     0,     0,    75,     0,   756,   305,
       0,     0,     0,     0,     0,   758,     0,   759,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   567,     0,
     569,     0,   571,     0,   573,     0,   772,     0,     0,     0,
     679,     0,     0,   509,    75,     0,   778,     0,    75,     0,
       0,     0,     0,     0,     0,    75,     0,     0,   787,   790,
     791,   792,   793,   794,   795,   796,   797,   798,   799,   800,
     801,   802,   803,   804,   805,   608,   608,     0,   611,   612,
       0,   586,     0,   117,     0,     0,     0,   698,   309,   310,
     311,   312,   313,   314,     0,   315,     0,     0,   316,   317,
     318,     0,   816,     0,     0,     0,     0,    75,     0,   397,
       0,    75,     0,     0,     0,   398,     0,     0,     0,    75,
       0,     0,     0,   309,   310,   311,   312,   313,   314,     0,
     315,   828,     0,   316,   317,   318,     0,   117,     0,   319,
     320,   321,   322,   323,   324,   325,   510,     0,     0,     0,
       0,     0,     0,    75,   544,     0,    75,     0,     0,   666,
     666,   666,   671,     0,     0,   305,     0,    75,    75,     0,
     554,     0,     0,    75,   319,   320,   321,   322,   323,   324,
     325,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     688,     0,     0,     0,     0,     0,   690,     0,     0,   309,
     310,   311,   312,   313,   314,     0,   315,     0,   695,   316,
     317,   318,     0,     0,     0,   309,   310,   311,   312,   313,
     314,   784,   315,     0,     0,   316,   317,   318,     0,   703,
       0,   704,     0,     0,     0,   706,   707,     0,   556,     0,
       0,   668,   668,   668,   668,     0,     0,     0,     0,     0,
     319,   320,   321,   322,   323,   324,   325,   545,   659,     0,
       0,     0,     0,     0,     0,     0,   319,   320,   321,   322,
     323,   324,   325,   555,     0,     0,     0,   821,     0,     0,
       0,     0,     0,   309,   310,   311,   312,   313,   314,     0,
     315,     0,     0,   316,   317,   318,     0,     0,     0,     0,
       0,     0,     0,   309,   310,   311,   312,   313,   314,     0,
     315,     0,     0,   316,   317,   318,     0,     0,     0,     0,
       0,     0,   760,   761,   762,   763,     0,     0,     0,     0,
     765,   766,   767,   768,   319,   320,   321,   322,   323,   324,
     325,   557,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   319,   320,   321,   322,   323,   324,
     325,   660,     0,     0,     0,   666,   666,   666,   666,   666,
     666,   666,   666,   666,   666,   666,   666,   666,   666,   666,
     666,     0,     0,     0,     0,     0,     0,   455,   456,   457,
     458,   459,   460,     0,   461,     0,     0,   462,   463,   464,
       0,   703,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   666,   465,   466,
     467,   468,   469,   470,   471,   831,   613,   668,   668,   668,
     668,   668,   668,   668,   668,   668,   668,   668,   668,   668,
     668,   668,   668,   185,     0,     0,   146,   147,     1,   148,
     149,     0,    90,   118,   119,   150,   151,   122,   123,    91,
      10,    92,    93,    12,    94,    95,    96,    97,    17,    18,
      98,    99,    21,   100,    23,    24,   101,   102,   103,   104,
      28,     0,    30,    31,   105,   106,   107,   108,     0,     0,
       0,     0,     0,     0,   154,     0,    36,    37,     0,   668,
       0,   124,    39,   125,    41,   126,    43,   127,    45,    46,
      47,    48,    49,    50,    51,    52,    53,     0,    54,    55,
      56,   155,    58,     0,     0,    59,   156,    61,    62,   110,
     111,   112,   113,     0,     0,     0,   114,     0,     0,     0,
       0,     0,   157,   158,     0,     0,   186,     0,   182,     0,
       0,   131,   252,   253,     1,   254,   255,     0,    90,   118,
     119,   150,   151,   122,   123,    91,    10,    92,    93,    12,
      94,    95,    96,    97,    17,    18,    98,    99,    21,   100,
      23,    24,   101,   102,   103,   104,    28,     0,    30,    31,
     105,   106,   107,   108,     0,     0,     0,     0,     0,     0,
     154,     0,    36,    37,     0,     0,     0,   124,    39,   125,
      41,   126,    43,   127,    45,    46,    47,    48,    49,    50,
      51,    52,    53,     0,    54,    55,    56,   155,    58,     0,
       0,    59,   156,    61,    62,   110,   111,   112,   113,     0,
       0,     0,   114,     0,     0,     0,     0,     0,   157,   158,
       0,     0,     0,     0,   182,     0,     0,   131,   256,   146,
     147,     1,   148,   149,     0,    90,   118,   119,   150,   151,
     122,   123,    91,    10,    92,    93,    12,    94,    95,    96,
      97,    17,    18,    98,    99,    21,   100,   308,    24,   101,
     102,   103,   104,    28,     0,    30,    31,   105,   106,   107,
     108,   309,   310,   311,   312,   313,   314,   154,   315,    36,
      37,   316,   317,   318,   124,    39,   125,    41,   126,    43,
     127,    45,    46,    47,    48,    49,    50,    51,    52,    53,
       0,    54,    55,    56,   155,    58,     0,     0,    59,   156,
      61,    62,   110,   111,   112,   113,     0,     0,     0,   114,
       0,     0,   319,   320,   321,   322,   323,   324,   325,     0,
     326,   182,     0,     0,   131,   146,   147,     1,   148,   149,
       0,    90,   118,   119,   150,   151,   122,   123,    91,    10,
      92,    93,    12,    94,    95,    96,    97,    17,   342,    98,
      99,    21,   100,    23,    24,   101,   102,   103,   104,    28,
       0,    30,    31,   105,   106,   107,   108,   309,   310,   311,
     312,   313,   314,   154,   315,   343,   344,   316,   317,   318,
     124,    39,   125,    41,   126,    43,   127,    45,    46,    47,
      48,    49,    50,    51,    52,    53,     0,    54,    55,    56,
     155,    58,     0,     0,    59,   156,    61,    62,   110,   111,
     112,   113,     0,     0,     0,   114,     0,     0,   319,   320,
     321,   322,   323,   324,   325,     0,   326,   182,     0,     0,
     131,   146,   147,     1,   148,   149,     0,    90,   118,   119,
     150,   151,   122,   123,    91,    10,    92,    93,    12,    94,
      95,    96,    97,    17,    18,    98,    99,    21,   100,    23,
      24,   101,   102,   103,   104,    28,     0,   359,    31,   105,
     106,   107,   108,   309,   310,   311,   312,   313,   314,   154,
     315,    36,    37,   316,   317,   318,   124,    39,   125,    41,
     126,    43,   127,    45,    46,    47,    48,    49,    50,    51,
      52,    53,     0,    54,    55,    56,   155,    58,     0,     0,
      59,   156,    61,    62,   110,   111,   112,   113,     0,     0,
       0,   114,     0,     0,   319,   320,   321,   322,   323,   324,
     325,     0,   326,   182,     0,     0,   131,   146,   147,     1,
     148,   149,     0,    90,   118,   119,   150,   151,   122,   123,
      91,    10,    92,    93,    12,    94,    95,    96,    97,    17,
      18,    98,    99,    21,   100,    23,    24,   101,   102,   103,
     104,    28,     0,    30,    31,   105,   106,   107,   108,   309,
     310,   311,   312,   313,   314,   154,   315,    36,    37,   316,
     317,   318,   124,    39,   125,    41,   126,    43,   127,    45,
      46,    47,    48,    49,    50,    51,    52,    53,     0,    54,
      55,    56,   155,    58,     0,     0,    59,   156,    61,    62,
     110,   111,   112,   113,     0,     0,     0,   114,     0,     0,
     319,   320,   321,   322,   323,   324,   325,     0,   326,   182,
       0,     0,   131,   146,   147,     1,   148,   149,     0,    90,
     118,   119,   150,   151,   122,   123,    91,    10,    92,    93,
      12,    94,    95,    96,    97,    17,    18,    98,    99,    21,
     100,   432,    24,   101,   102,   103,   104,    28,     0,    30,
      31,   105,   106,   107,   108,   309,   310,   311,   312,   313,
     314,   154,   315,    36,    37,   316,   317,   318,   124,    39,
     125,    41,   126,    43,   127,    45,    46,    47,    48,    49,
      50,    51,    52,    53,     0,    54,    55,    56,   155,    58,
       0,     0,    59,   156,    61,    62,   110,   111,   112,   113,
       0,     0,     0,   114,     0,     0,   319,   320,   321,   322,
     323,   324,   325,     0,     0,   182,     0,     0,   131,   146,
     147,     1,   148,   149,     0,    90,   118,   119,   150,   151,
     122,   123,    91,    10,    92,    93,    12,    94,    95,    96,
      97,    17,    18,    98,    99,    21,   100,    23,    24,   101,
     102,   103,   104,    28,     0,    30,    31,   105,   106,   107,
     108,     0,     0,     0,     0,     0,     0,   154,     0,    36,
      37,     0,     0,     0,   124,   594,   125,   595,   126,   596,
     127,   597,    46,    47,    48,    49,    50,    51,    52,   598,
     599,   600,   601,    56,   155,    58,   602,   603,   604,   605,
      61,    62,   110,   111,   112,   113,     0,     0,     0,   114,
       0,     0,     0,     0,     0,   157,   158,     0,     0,     0,
       0,   182,     0,     0,   131,   146,   147,     1,   148,   149,
       0,    90,   118,   119,   150,   151,   122,   123,    91,    10,
      92,    93,    12,    94,    95,    96,    97,    17,    18,    98,
      99,    21,   100,    23,    24,   101,   102,   103,   104,    28,
       0,    30,    31,   105,   106,   107,   108,     0,     0,   218,
       0,     0,     0,   154,     0,    36,    37,     0,     0,     0,
     124,    39,   125,    41,   126,    43,   127,    45,    46,    47,
      48,    49,    50,    51,    52,    53,     0,    54,    55,    56,
     155,    58,     0,     0,    59,   156,    61,    62,   110,   111,
     112,   113,     0,     0,     0,   114,   219,     0,     0,     0,
       0,   157,   158,     0,     0,     0,     0,   220,     0,     0,
     131,   146,   147,     1,   148,   149,     0,    90,   118,   119,
     150,   151,   122,   123,    91,    10,    92,    93,    12,    94,
      95,    96,    97,    17,    18,    98,    99,    21,   100,    23,
      24,   101,   102,   103,   104,    28,     0,    30,    31,   105,
     106,   107,   108,     0,     0,     0,     0,     0,     0,   154,
       0,    36,    37,     0,     0,     0,   124,    39,   125,    41,
     126,    43,   127,    45,    46,    47,    48,    49,    50,    51,
      52,    53,     0,    54,    55,    56,   155,    58,     0,     0,
      59,   156,    61,    62,   110,   111,   112,   113,     0,     0,
       0,   114,     0,     0,     0,     0,     0,   157,   158,     0,
       0,     0,     0,   182,   295,     0,   131,   146,   147,     1,
     148,   149,     0,    90,   118,   119,   150,   151,   122,   123,
      91,    10,    92,    93,    12,    94,    95,    96,    97,    17,
      18,    98,    99,    21,   100,    23,    24,   101,   102,   103,
     104,    28,     0,    30,    31,   105,   106,   107,   108,     0,
       0,     0,     0,     0,     0,   154,     0,    36,    37,     0,
       0,     0,   124,    39,   125,    41,   126,    43,   127,    45,
      46,    47,    48,    49,    50,    51,    52,    53,     0,    54,
      55,    56,   155,    58,     0,     0,    59,   156,    61,    62,
     110,   111,   112,   113,     0,     0,     0,   114,     0,     0,
       0,     0,     0,   157,   158,     0,     0,     0,     0,   182,
     376,     0,   131,   146,   147,     1,   148,   149,     0,    90,
     118,   119,   150,   151,   122,   123,    91,    10,    92,    93,
      12,    94,    95,    96,    97,    17,    18,    98,    99,    21,
     100,    23,    24,   101,   102,   103,   104,    28,     0,    30,
      31,   105,   106,   107,   108,     0,     0,     0,     0,     0,
       0,   154,     0,    36,    37,     0,     0,     0,   124,    39,
     125,    41,   126,    43,   127,    45,    46,    47,    48,    49,
      50,    51,    52,    53,     0,    54,    55,    56,   155,    58,
       0,     0,    59,   156,    61,    62,   110,   111,   112,   113,
       0,     0,     0,   114,     0,     0,     0,     0,     0,   157,
     158,     0,     0,     0,     0,   182,   388,     0,   131,   146,
     147,     1,   148,   149,     0,    90,   118,   119,   150,   151,
     122,   123,    91,    10,    92,    93,    12,    94,    95,    96,
      97,    17,    18,    98,    99,    21,   100,    23,    24,   101,
     102,   103,   104,    28,     0,    30,    31,   105,   106,   107,
     108,     0,     0,     0,     0,     0,     0,   154,     0,    36,
      37,     0,     0,     0,   124,    39,   125,    41,   126,    43,
     127,    45,    46,    47,    48,    49,    50,    51,    52,    53,
       0,    54,    55,    56,   155,    58,     0,     0,    59,   156,
      61,    62,   110,   111,   112,   113,     0,     0,     0,   114,
       0,     0,     0,     0,     0,   157,   158,     0,     0,     0,
       0,   182,   423,     0,   131,   146,   147,     1,   148,   149,
       0,    90,   118,   119,   150,   151,   122,   123,    91,    10,
      92,    93,    12,    94,    95,    96,    97,    17,    18,    98,
      99,    21,   100,    23,    24,   101,   102,   103,   104,    28,
       0,    30,    31,   105,   106,   107,   108,     0,     0,     0,
       0,     0,     0,   154,     0,    36,    37,     0,     0,     0,
     124,    39,   125,    41,   126,    43,   127,    45,    46,    47,
      48,    49,    50,    51,    52,    53,     0,    54,    55,    56,
     155,    58,     0,     0,    59,   156,    61,    62,   110,   111,
     112,   113,     0,     0,     0,   114,     0,     0,     0,     0,
       0,   157,   158,     0,     0,     0,     0,   182,   552,     0,
     131,   146,   147,     1,   148,   149,     0,    90,   118,   119,
     150,   151,   122,   123,    91,    10,    92,    93,    12,    94,
      95,    96,    97,    17,    18,    98,    99,    21,   100,    23,
      24,   101,   102,   103,   104,    28,     0,    30,    31,   105,
     106,   107,   108,     0,     0,     0,     0,     0,     0,   154,
       0,    36,    37,     0,     0,     0,   124,    39,   125,    41,
     126,    43,   127,    45,    46,    47,    48,    49,    50,    51,
      52,    53,     0,    54,    55,    56,   155,    58,     0,     0,
      59,   156,    61,    62,   110,   111,   112,   113,     0,     0,
       0,   114,     0,     0,     0,     0,     0,   157,   158,     0,
       0,     0,     0,   182,   589,     0,   131,   146,   147,     1,
     148,   149,     0,    90,   118,   119,   150,   151,   122,   123,
      91,    10,    92,    93,    12,    94,    95,    96,    97,    17,
      18,    98,    99,    21,   100,    23,    24,   101,   102,   103,
     104,    28,     0,    30,    31,   105,   106,   107,   108,     0,
       0,     0,     0,     0,     0,   154,     0,    36,    37,     0,
       0,     0,   124,    39,   125,    41,   126,    43,   127,    45,
      46,    47,    48,    49,    50,    51,    52,    53,     0,    54,
      55,    56,   155,    58,     0,     0,    59,   156,    61,    62,
     110,   111,   112,   113,     0,     0,     0,   114,     0,     0,
       0,     0,     0,   157,   158,     0,     0,     0,     0,   182,
     615,     0,   131,   146,   147,     1,   148,   149,     0,    90,
     118,   119,   150,   151,   122,   123,    91,    10,    92,    93,
      12,    94,    95,    96,    97,    17,    18,    98,    99,    21,
     100,    23,    24,   101,   102,   103,   104,    28,     0,    30,
      31,   105,   106,   107,   108,     0,     0,     0,     0,     0,
       0,   154,     0,    36,    37,     0,     0,     0,   124,    39,
     125,    41,   126,    43,   127,    45,    46,    47,    48,    49,
      50,    51,    52,    53,     0,    54,    55,    56,   155,    58,
       0,     0,    59,   156,    61,    62,   110,   111,   112,   113,
       0,     0,     0,   114,     0,     0,     0,     0,     0,   157,
     158,     0,     0,     0,     0,   182,   686,     0,   131,   146,
     147,     1,   148,   149,     0,    90,   118,   119,   150,   151,
     122,   123,    91,    10,    92,    93,   152,    94,    95,    96,
      97,    17,    18,    98,    99,   153,   100,    23,    24,   101,
     102,   103,   104,    28,     0,    30,    31,   105,   106,   107,
     108,     0,     0,     0,     0,     0,     0,   154,     0,    36,
      37,     0,     0,     0,   124,    39,   125,    41,   126,    43,
     127,    45,    46,    47,    48,    49,    50,    51,    52,    53,
       0,    54,    55,    56,   155,    58,     0,     0,    59,   156,
      61,    62,   110,   111,   112,   113,     0,     0,     0,   114,
       0,     0,     0,     0,     0,   157,   158,     0,     0,     0,
       0,   159,     0,     0,   131,   146,   147,     1,   148,   149,
       0,    90,   118,   119,   150,   151,   122,   123,    91,    10,
      92,    93,    12,    94,    95,    96,    97,    17,    18,    98,
      99,    21,   100,    23,    24,   101,   102,   103,   104,    28,
       0,    30,    31,   105,   106,   107,   108,     0,     0,     0,
       0,     0,     0,   154,     0,    36,    37,     0,     0,     0,
     124,    39,   125,    41,   126,    43,   127,    45,    46,    47,
      48,    49,    50,    51,    52,    53,     0,    54,    55,    56,
     155,    58,     0,     0,    59,   156,    61,    62,   110,   111,
     112,   113,     0,     0,     0,   114,     0,     0,     0,     0,
       0,   157,   158,     0,     0,     0,     0,   182,     0,     0,
     131,   146,   147,     1,   148,   149,     0,    90,   118,   119,
     150,   151,   122,   123,    91,    10,    92,    93,    12,    94,
      95,    96,    97,    17,    18,    98,    99,    21,   100,    23,
      24,   101,   102,   103,   104,    28,     0,    30,    31,   105,
     106,   107,   108,     0,     0,     0,     0,     0,     0,   154,
       0,    36,    37,     0,     0,     0,   124,    39,   125,    41,
     126,    43,   127,    45,    46,    47,    48,    49,    50,    51,
      52,    53,     0,    54,    55,    56,   155,    58,     0,     0,
      59,   156,    61,    62,   110,   111,   112,   113,     0,     0,
       0,   114,     0,     0,     0,     0,     0,   157,   158,     0,
       0,     0,     0,   159,     0,     0,   131,   146,   147,     1,
     148,   149,     0,    90,   118,   119,   150,   151,   122,   123,
      91,    10,    92,    93,    12,    94,    95,    96,    97,    17,
      18,    98,    99,    21,   100,    23,    24,   101,   102,   103,
     104,    28,     0,    30,    31,   105,   106,   107,   108,     0,
       0,     0,     0,     0,     0,   154,     0,    36,    37,     0,
       0,     0,   124,    39,   125,    41,   126,    43,   127,    45,
      46,    47,    48,    49,    50,    51,    52,    53,     0,    54,
      55,    56,   155,    58,     0,     0,    59,   230,    61,    62,
     110,   111,   112,   113,     0,     0,     0,   114,     0,     0,
       0,     0,     0,   157,   158,     0,     0,     0,     0,   231,
       0,     0,   131,   146,   147,     1,   148,   149,     0,    90,
     118,   119,   150,   151,   122,   123,    91,    10,    92,    93,
      12,    94,    95,    96,    97,    17,    18,    98,    99,    21,
     100,    23,    24,   101,   102,   103,   104,    28,     0,    30,
      31,   105,   106,   107,   108,     0,     0,     0,     0,     0,
       0,   154,     0,    36,    37,     0,     0,     0,   124,    39,
     125,    41,   126,    43,   127,    45,    46,    47,    48,    49,
      50,    51,    52,    53,     0,    54,    55,    56,   155,    58,
       0,     0,    59,   230,    61,    62,   110,   111,   112,   113,
       0,     0,     0,   114,     0,     0,     0,     0,     0,   157,
     158,     0,     0,     0,     0,   234,     0,     0,   131,   146,
     147,     1,   148,   149,     0,    90,   118,   119,   150,   151,
     122,   123,    91,    10,    92,    93,    12,    94,    95,    96,
      97,    17,    18,    98,    99,    21,   100,    23,    24,   101,
     102,   103,   104,    28,     0,    30,    31,   105,   106,   107,
     108,     0,     0,     0,     0,     0,     0,   154,     0,    36,
      37,     0,     0,     0,   124,    39,   125,    41,   126,    43,
     127,    45,    46,    47,    48,    49,    50,    51,    52,    53,
       0,    54,    55,    56,   155,    58,     0,     0,    59,   230,
      61,    62,   110,   111,   112,   113,     0,     0,     0,   114,
       0,     0,     0,     0,     0,   157,   158,     0,     0,     0,
       0,   239,     0,     0,   131,   146,   147,     1,   148,   149,
       0,    90,   118,   119,   150,   151,   122,   123,    91,    10,
      92,    93,    12,    94,    95,    96,    97,    17,    18,    98,
      99,    21,   100,    23,    24,   101,   102,   103,   104,    28,
       0,    30,    31,   105,   106,   107,   108,     0,     0,     0,
       0,     0,     0,   154,     0,    36,    37,     0,     0,     0,
     124,    39,   125,    41,   126,    43,   127,    45,    46,    47,
      48,    49,    50,    51,    52,    53,     0,    54,    55,    56,
     155,    58,     0,     0,    59,   230,    61,    62,   110,   111,
     112,   113,     0,     0,     0,   114,     0,     0,     0,     0,
       0,   157,   158,     0,     0,     0,     0,   242,     0,     0,
     131,   146,   147,     1,   148,   149,     0,    90,   118,   119,
     150,   151,   122,   123,    91,    10,    92,    93,    12,    94,
      95,    96,    97,    17,    18,    98,    99,    21,   100,    23,
      24,   101,   102,   103,   104,    28,     0,    30,    31,   105,
     106,   107,   108,     0,     0,     0,     0,     0,     0,   154,
       0,    36,    37,     0,     0,     0,   124,    39,   125,    41,
     126,    43,   127,    45,    46,    47,    48,    49,    50,    51,
      52,    53,     0,    54,    55,    56,   155,    58,     0,     0,
      59,   230,    61,    62,   110,   111,   112,   113,     0,     0,
       0,   114,     0,     0,     0,     0,     0,   157,   158,     0,
       0,     0,     0,   276,     0,     0,   131,   146,   147,     1,
     148,   149,     0,    90,   118,   119,   150,   151,   122,   123,
      91,    10,    92,    93,    12,    94,    95,    96,    97,    17,
      18,    98,    99,    21,   100,    23,    24,   101,   102,   103,
     104,    28,     0,    30,    31,   105,   106,   107,   108,     0,
       0,     0,     0,     0,     0,   154,     0,    36,    37,     0,
       0,     0,   124,    39,   125,    41,   126,    43,   127,    45,
      46,    47,    48,    49,    50,    51,    52,    53,     0,    54,
      55,    56,   155,    58,     0,     0,    59,   230,    61,    62,
     110,   111,   112,   113,     0,     0,     0,   114,     0,     0,
       0,     0,     0,   157,   158,     0,     0,     0,     0,   278,
       0,     0,   131,   146,   147,     1,   148,   149,     0,    90,
     118,   119,   150,   151,   122,   123,    91,    10,    92,    93,
      12,    94,    95,    96,    97,    17,    18,    98,    99,    21,
     100,    23,    24,   101,   102,   103,   104,    28,     0,    30,
      31,   105,   106,   107,   108,     0,     0,     0,     0,     0,
       0,   154,     0,    36,    37,     0,     0,     0,   124,    39,
     125,    41,   126,    43,   127,    45,    46,    47,    48,    49,
      50,    51,    52,    53,     0,    54,    55,    56,   155,    58,
       0,     0,    59,   230,    61,    62,   110,   111,   112,   113,
       0,     0,     0,   114,     0,     0,     0,     0,     0,   157,
     158,     0,     0,     0,     0,   182,     0,     0,   131,   146,
     147,     1,   148,   149,     0,    90,   118,   119,   150,   151,
     122,   123,    91,    10,    92,    93,    12,    94,    95,    96,
      97,    17,    18,    98,    99,    21,   100,    23,    24,   101,
     102,   103,   104,    28,     0,    30,    31,   105,   106,   107,
     108,     0,     0,     0,     0,     0,     0,   154,     0,    36,
      37,     0,     0,     0,   124,    39,   125,    41,   126,    43,
     127,    45,    46,    47,    48,    49,    50,    51,    52,    53,
       0,    54,    55,    56,   155,    58,     0,     0,    59,   156,
      61,    62,   110,   111,   112,   113,     0,     0,     0,   114,
       0,     0,     0,     0,     0,   157,   158,     0,     0,     0,
       0,   290,     0,     0,   131,   146,   147,     1,   148,   149,
       0,    90,   118,   119,   150,   151,   122,   123,    91,    10,
      92,    93,    12,    94,    95,    96,    97,    17,    18,    98,
      99,    21,   100,    23,    24,   101,   102,   103,   104,    28,
       0,    30,    31,   105,   106,   107,   108,     0,     0,     0,
       0,     0,     0,   154,     0,    36,    37,     0,     0,     0,
     124,    39,   125,    41,   126,    43,   127,    45,    46,    47,
      48,    49,    50,    51,    52,    53,     0,    54,    55,    56,
     155,    58,     0,     0,    59,   230,    61,    62,   110,   111,
     112,   113,     0,     0,     0,   114,     0,     0,     0,     0,
       0,   157,   158,     0,     0,     0,     0,   290,     0,     0,
     131,   146,   147,     1,   148,   149,     0,    90,   118,   119,
     150,   151,   122,   123,    91,    10,    92,    93,    12,    94,
      95,    96,    97,    17,    18,    98,    99,    21,   100,    23,
      24,   101,   102,   103,   104,    28,     0,    30,    31,   105,
     106,   107,   108,     0,     0,     0,     0,     0,     0,   154,
       0,    36,    37,     0,     0,     0,   124,    39,   125,    41,
     126,    43,   127,    45,    46,    47,    48,    49,    50,    51,
      52,   528,     0,   529,    55,    56,   155,    58,     0,     0,
     530,   531,    61,    62,   110,   111,   112,   113,     0,     0,
       0,   114,     0,     0,     0,     0,     0,   157,   158,     0,
       0,     0,     0,   182,     0,     0,   131,   252,   253,     1,
     254,   255,     0,    90,   118,   119,   150,   151,   122,   123,
      91,    10,    92,    93,    12,    94,    95,    96,    97,    17,
      18,    98,    99,    21,   100,    23,    24,   101,   102,   103,
     104,    28,     0,    30,    31,   105,   106,   107,   108,     0,
       0,     0,     0,     0,     0,   154,     0,    36,    37,     0,
       0,     0,   124,    39,   125,    41,   126,    43,   127,    45,
      46,    47,    48,    49,    50,    51,    52,    53,     0,    54,
      55,    56,   155,    58,     0,     0,    59,   156,    61,    62,
     110,   111,   112,   113,     0,     0,     0,   114,     0,     0,
       0,     0,     0,   157,   158,     0,     0,     0,     0,   182,
       0,     0,   131,   146,   147,     1,   148,   149,     0,    90,
     118,   119,   150,   151,   122,   123,    91,    10,    92,    93,
      12,    94,    95,    96,    97,    17,    18,    98,    99,    21,
     100,    23,    24,   101,   102,   103,   104,    28,     0,    30,
      31,   105,   106,   107,   108,     0,     0,     0,     0,     0,
       0,   154,     0,    36,    37,     0,     0,     0,   124,    39,
     125,    41,   126,    43,   127,    45,    46,    47,    48,    49,
      50,    51,    52,   598,     0,   600,    55,    56,   155,    58,
       0,     0,   604,   605,    61,    62,   110,   111,   112,   113,
       0,     0,     0,   114,     0,     0,     0,     0,     0,   157,
     158,     0,     0,     0,     0,   182,     0,     0,   131,   146,
     147,     1,   148,   149,     0,    90,   118,   119,   150,   151,
     122,   123,    91,    10,    92,    93,    12,    94,    95,    96,
      97,    17,    18,    98,    99,    21,   100,    23,    24,   101,
     102,   103,   104,    28,     0,    30,    31,   105,   106,   107,
     108,     0,     0,     0,     0,     0,     0,   154,     0,    36,
      37,     0,     0,     0,   124,    39,   125,    41,   126,    43,
     127,    45,    46,    47,    48,    49,    50,    51,    52,    53,
       0,    54,    55,    56,   155,    58,     0,     0,    59,   156,
      61,    62,   110,   111,   112,   113,     0,     0,     0,   114,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     301,   182,     0,     0,   131,   146,   147,     1,   148,   149,
       0,    90,   118,   119,   150,   151,   122,   123,    91,    10,
      92,    93,    12,    94,    95,    96,    97,    17,    18,    98,
      99,    21,   100,    23,    24,   101,   102,   103,   104,    28,
       0,    30,    31,   105,   106,   107,   108,     0,     0,     0,
       0,     0,     0,   154,     0,    36,    37,     0,     0,     0,
     124,    39,   125,    41,   126,    43,   127,    45,    46,    47,
      48,    49,    50,    51,    52,    53,     0,    54,    55,    56,
     155,    58,     0,     0,    59,   156,    61,    62,   110,   111,
     112,   113,     0,     0,     0,   114,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   182,     1,     0,
     131,     0,    90,   118,   119,   120,   121,   122,   123,    91,
      10,    92,    93,    12,    94,    95,    96,    97,    17,    18,
      98,    99,    21,   100,    23,    24,   101,   102,   103,   104,
      28,     0,    30,    31,   105,   106,   107,   108,     0,     0,
       0,     0,     0,     0,     0,     0,    36,    37,     0,     0,
       0,   124,    39,   125,    41,   126,    43,   127,    45,    46,
      47,    48,    49,    50,    51,    52,    53,     0,    54,    55,
      56,   128,    58,     0,     0,    59,   129,    61,    62,   110,
     111,   112,   113,     0,     0,     0,   114,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   130,     1,
       0,   131,     0,    90,     3,   193,   120,   121,   194,   195,
      91,    10,    92,    93,    12,    94,    95,    96,    97,    17,
      18,    98,    99,    21,   100,    23,    24,   101,   102,   103,
     104,    28,     0,    30,    31,   105,   106,   107,   108,     0,
       0,     0,     0,     0,     0,     0,     0,    36,    37,     0,
       0,     0,    38,    39,    40,    41,    42,    43,    44,    45,
      46,    47,    48,    49,    50,    51,    52,    53,     0,    54,
      55,    56,   196,    58,     0,     0,    59,   129,    61,    62,
     110,   111,   112,   113,     0,     0,     0,   114,     0,     0,
       0,     0,     0,   493,     0,     0,     0,     0,     1,   130,
       0,     0,   131,     3,     4,     5,     6,     7,     8,     9,
      10,     0,    11,    12,    13,    14,    15,    16,    17,    18,
       0,    20,    21,    22,    23,    24,    25,    26,    27,     0,
      28,    29,    30,    31,     0,    33,    34,    35,     0,     0,
       0,     0,   724,     0,     0,     0,    36,    37,     0,     0,
       0,    38,    39,    40,    41,    42,    43,    44,    45,    46,
      47,    48,    49,    50,    51,    52,    53,   822,    54,    55,
      56,    57,    58,     0,     0,    59,    60,    61,    62,    63,
      64,     0,     0,    66,     0,     0,    67,   309,   310,   311,
     312,   313,   314,     0,   315,     0,   494,   316,   317,   318,
       0,   836,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   691,   309,   310,   311,   312,   313,   314,     0,   315,
       0,     0,   316,   317,   318,   309,   310,   311,   312,   313,
     314,     0,   315,     0,     0,   316,   317,   318,   319,   320,
     321,   322,   323,   324,   325,   725,   309,   310,   311,   312,
     313,   314,     0,   315,     0,     0,   316,   317,   318,     0,
       0,     0,     0,   319,   320,   321,   322,   323,   324,   325,
     823,     0,     0,     0,     0,     0,   319,   320,   321,   322,
     323,   324,   325,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   319,   320,   321,
     322,   323,   324,   325,   837,     1,     0,     0,     0,     2,
       3,     4,     5,     6,     7,     8,     9,    10,     0,    11,
      12,    13,    14,    15,    16,    17,    18,    19,    20,    21,
      22,    23,    24,    25,    26,    27,     0,    28,    29,    30,
      31,    32,    33,    34,    35,     0,     0,     0,     0,     0,
       0,     0,     0,    36,    37,     0,     0,     0,    38,    39,
      40,    41,    42,    43,    44,    45,    46,    47,    48,    49,
      50,    51,    52,    53,     0,    54,    55,    56,    57,    58,
       0,     0,    59,    60,    61,    62,    63,    64,    65,     0,
      66,     0,     0,    67,     0,     0,     0,     0,     0,     1,
       0,     0,     0,    68,     3,     4,     5,     6,     7,     8,
       9,    10,     0,    11,    12,    13,    14,    15,    16,    17,
      18,     0,    20,    21,    22,    23,    24,    25,    26,    27,
       0,    28,    29,    30,    31,     0,    33,    34,    35,     0,
       0,     0,     0,     0,     0,     0,     0,    36,    37,     0,
       0,     0,    38,    39,    40,    41,    42,    43,    44,    45,
      46,    47,    48,    49,    50,    51,    52,    53,     0,    54,
      55,    56,    57,    58,     0,     0,    59,    60,    61,    62,
      63,    64,     0,     0,    66,     0,     0,    67,     0,     0,
       0,     0,     0,     1,     0,     0,     0,   536,     3,     4,
       5,     6,     7,     8,     9,    10,     0,    11,    12,    13,
      14,    15,    16,    17,    18,     0,    20,    21,    22,    23,
      24,    25,    26,    27,     0,    28,    29,    30,    31,     0,
      33,    34,    35,     0,     0,     0,     0,     0,     0,     0,
       0,    36,    37,     0,     0,     0,    38,    39,    40,    41,
      42,    43,    44,    45,    46,    47,    48,    49,    50,    51,
      52,    53,     0,    54,    55,    56,    57,    58,     0,     0,
      59,    60,    61,    62,    63,    64,     0,     0,    66,     0,
       0,    67,     0,     0,     0,     0,     0,     1,     0,     0,
       0,   718,     3,     4,     5,     6,     7,     8,     9,    10,
       0,    11,    12,    13,    14,    15,    16,    17,    18,     0,
      20,    21,    22,    23,    24,    25,    26,    27,     0,    28,
      29,    30,    31,     0,    33,    34,    35,     0,     0,     0,
       0,     0,     0,     0,     0,    36,    37,     0,     0,     0,
      38,    39,    40,    41,    42,    43,    44,    45,    46,    47,
      48,    49,    50,    51,    52,    53,     0,    54,    55,    56,
      57,    58,     0,     0,    59,    60,    61,    62,    63,    64,
       0,     0,    66,     0,     0,    67,     0,     0,     0,     0,
       0,     1,     0,     0,     0,   777,     3,     4,     5,     6,
       7,     8,     9,    10,     0,    11,    12,    13,    14,    15,
      16,    17,    18,     0,    20,    21,    22,    23,    24,    25,
      26,    27,     0,    28,    29,    30,    31,     0,    33,    34,
      35,     0,     0,     0,     0,     0,     0,     0,     0,    36,
      37,     0,     0,     0,    38,    39,    40,    41,    42,    43,
      44,    45,    46,    47,    48,    49,    50,    51,    52,    53,
       0,    54,    55,    56,    57,    58,     0,     0,    59,    60,
      61,    62,    63,    64,     0,     0,     0,     0,     0,    67,
       0,     0,     0,     0,     0,     0,     1,     0,     0,   637,
      90,     3,     4,     5,     6,     7,     8,    91,    10,    92,
      93,    12,    94,    95,    96,    97,    17,    18,    98,    99,
      21,   100,    23,    24,   101,   102,   103,   104,    28,     0,
      30,    31,   105,   106,   107,   108,     0,     0,     0,     0,
       0,     0,     0,     0,    36,    37,     0,     0,     0,    38,
      39,    40,    41,    42,    43,    44,    45,    46,    47,    48,
      49,    50,    51,    52,    53,     0,    54,    55,    56,   109,
      58,     0,     0,    59,    60,    61,    62,   110,   111,   112,
     113,     1,     0,     0,   114,    90,     3,     4,     5,     6,
       7,     8,    91,    10,    92,    93,    12,    94,    95,    96,
      97,    17,    18,    98,    99,    21,   100,    23,    24,   101,
     102,   103,   104,    28,     0,    30,    31,   105,   106,   107,
     108,     0,     0,     0,     0,     0,     0,     0,     0,    36,
      37,     0,     0,     0,    38,    39,    40,    41,    42,    43,
      44,    45,    46,    47,    48,    49,    50,    51,   248,    53,
       0,    54,    55,    56,   109,    58,     0,     0,    59,    60,
      61,    62,   110,   111,   112,   113,     1,     0,     0,   114,
      90,     3,     4,     5,     6,     7,     8,    91,    10,    92,
      93,    12,    94,    95,    96,    97,    17,    18,    98,    99,
      21,   100,    23,    24,   101,   102,   103,   104,    28,     0,
      30,    31,   105,   106,   107,   108,     0,     0,     0,     0,
       0,     0,     0,     0,    36,    37,     0,     0,     0,    38,
      39,    40,    41,    42,    43,    44,    45,   283,   284,   285,
     286,   287,    51,   248,    53,     0,    54,    55,   288,   109,
      58,     0,     0,    59,    60,    61,    62,   110,   111,   112,
     113,     1,     0,     0,   114,     0,     3,     4,     5,     6,
       7,     8,     9,    10,     0,    11,    12,    13,    14,    15,
       0,    17,    18,     0,    20,    21,    22,    23,    24,    25,
     102,    27,     0,    28,     0,    30,    31,     0,    33,    34,
      35,     0,     0,     0,     0,     0,     0,     0,     0,    36,
      37,     0,     0,     0,    38,    39,    40,    41,    42,    43,
      44,    45,    46,    47,    48,    49,    50,    51,    52,    53,
     726,    54,    55,    56,    57,    58,     0,     0,    59,    60,
      61,    62,     0,    64,   734,   735,     0,   736,     0,    67,
     727,   739,     0,     0,   740,   741,   742,     0,   309,   310,
     311,   312,   313,   314,     0,   315,   399,     0,   316,   317,
     318,     0,   400,     0,     0,     0,     0,     0,     0,     0,
     309,   310,   311,   312,   313,   314,     0,   315,     0,     0,
     316,   317,   318,     0,     0,   743,   744,   745,   746,   747,
     748,   749,   401,     0,     0,     0,     0,     0,   402,   319,
     320,   321,   322,   323,   324,   325,   309,   310,   311,   312,
     313,   314,     0,   315,   403,     0,   316,   317,   318,     0,
     404,   319,   320,   321,   322,   323,   324,   325,   309,   310,
     311,   312,   313,   314,     0,   315,     0,     0,   316,   317,
     318,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     692,     0,     0,     0,     0,     0,     0,   319,   320,   321,
     322,   323,   324,   325,   309,   310,   311,   312,   313,   314,
       0,   315,   693,     0,   316,   317,   318,     0,     0,   319,
     320,   321,   322,   323,   324,   325,   309,   310,   311,   312,
     313,   314,     0,   315,     0,     0,   316,   317,   318,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   694,     0,
       0,     0,     0,     0,     0,   319,   320,   321,   322,   323,
     324,   325,   309,   310,   311,   312,   313,   314,     0,   315,
     750,     0,   316,   317,   318,     0,     0,   319,   320,   321,
     322,   323,   324,   325,   734,   735,     0,   736,   737,   738,
     333,   739,     0,     0,   740,   741,   742,     0,     0,   309,
     310,   311,   312,   313,   314,     0,   315,     0,     0,   316,
     317,   318,     0,   319,   320,   321,   322,   323,   324,   325,
     309,   310,   311,   312,   313,   314,     0,   315,     0,     0,
     316,   317,   318,     0,     0,   743,   744,   745,   746,   747,
     748,   749,     0,     0,     0,     0,     0,     0,     0,     0,
     319,   320,   321,   322,   323,   324,   325,   309,   310,   311,
     312,   313,   314,     0,   315,     0,     0,   316,   317,   318,
     546,   319,   320,   321,   322,   323,   324,   325,     0,     0,
       0,     0,   547,   309,   310,   311,   312,   313,   314,     0,
     315,     0,     0,   316,   317,   318,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   319,   320,
     321,   322,   323,   324,   325,     0,     0,     0,     0,   755,
     309,   310,   311,   312,   313,   314,     0,   315,     0,     0,
     316,   317,   318,     0,   319,   320,   321,   322,   323,   324,
     325,     0,   450,     0,   451,   309,   310,   311,   312,   313,
     314,     0,   315,     0,     0,   316,   317,   318,   309,   310,
     311,   312,   313,   314,     0,   315,     0,     0,   316,   317,
     318,   319,   320,   321,   322,   323,   324,   325,     0,   548,
       0,   549,   309,   310,   311,   312,   313,   314,     0,   315,
       0,     0,   316,   317,   318,     0,   319,   320,   321,   322,
     323,   324,   325,     0,   558,     0,   451,     0,     0,   319,
     320,   321,   322,   323,   324,   325,     0,   558,     0,   560,
     309,   310,   311,   312,   313,   314,     0,   315,     0,     0,
     316,   317,   318,   319,   320,   321,   322,   323,   324,   325,
       0,   563,     0,   564,   309,   310,   311,   312,   313,   314,
       0,   315,     0,     0,   316,   317,   318,   309,   310,   311,
     312,   313,   314,     0,   315,     0,     0,   316,   317,   318,
       0,   319,   320,   321,   322,   323,   324,   325,     0,   558,
       0,   566,   309,   310,   311,   312,   313,   314,     0,   315,
       0,     0,   316,   317,   318,   319,   320,   321,   322,   323,
     324,   325,     0,   558,     0,   591,     0,     0,   319,   320,
     321,   322,   323,   324,   325,     0,   558,     0,   592,   309,
     310,   311,   312,   313,   314,     0,   315,     0,     0,   316,
     317,   318,     0,   319,   320,   321,   322,   323,   324,   325,
       0,   656,     0,   657,   309,   310,   311,   312,   313,   314,
       0,   315,     0,     0,   316,   317,   318,   309,   310,   311,
     312,   313,   314,     0,   315,     0,     0,   316,   317,   318,
     319,   320,   321,   322,   323,   324,   325,     0,     0,     0,
     412,   309,   310,   311,   312,   313,   314,     0,   315,     0,
       0,   316,   317,   318,     0,   319,   320,   321,   322,   323,
     324,   325,     0,     0,     0,   451,     0,     0,   319,   320,
     321,   322,   323,   324,   325,     0,     0,     0,   561,   309,
     310,   311,   312,   313,   314,     0,   315,     0,     0,   316,
     317,   318,   319,   320,   321,   322,   323,   324,   325,     0,
       0,     0,   562,   309,   310,   311,   312,   313,   314,     0,
     315,     0,     0,   316,   317,   318,   309,   310,   311,   312,
     313,   314,     0,   315,     0,     0,   316,   317,   318,     0,
     319,   320,   321,   322,   323,   324,   325,     0,     0,     0,
     578,   309,   310,   311,   312,   313,   314,     0,   315,     0,
       0,   316,   317,   318,   319,   320,   321,   322,   323,   324,
     325,     0,     0,     0,   610,     0,     0,   319,   320,   321,
     322,   323,   324,   325,     0,     0,     0,   655,   455,   456,
     457,   458,   459,   460,     0,   461,     0,     0,   462,   463,
     464,     0,   319,   320,   321,   322,   323,   324,   325,     0,
       0,     0,   658,   309,   310,   311,   312,   313,   314,     0,
     315,     0,     0,   316,   317,   318,   309,   310,   311,   312,
     313,   314,     0,   315,     0,     0,   316,   317,   318,   465,
     466,   467,   468,   469,   470,   471,     0,   711,  -362,  -362,
    -362,  -362,  -362,  -362,     0,  -362,     0,     0,  -362,  -362,
    -362,     0,     0,     0,   319,   320,   321,   322,   323,   324,
     325,   665,     0,     0,     0,     0,     0,   319,   320,   321,
     322,   323,   324,   325,   681,     0,     0,  -362,  -362,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,  -362,
    -362,  -362,  -362,  -362,  -362,  -362,   309,   310,   311,   312,
     313,   314,     0,   315,     0,     0,   316,   317,   318,   309,
     310,   311,   312,   313,   314,     0,   315,     0,     0,   316,
     317,   318,   455,   456,   457,   458,   459,   460,     0,   461,
       0,     0,   462,   463,   464,   447,   448,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   319,   320,   321,
     322,   323,   324,   325,     0,     0,     0,     0,     0,     0,
     319,   320,   321,   322,   323,   324,   325,     0,     0,     0,
       0,     0,     0,   465,   466,   467,   468,   469,   470,   471,
     734,   735,     0,   736,   737,   738,     0,   739,     0,     0,
     740,   741,   742,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   743,   744,   745,   746,   747,   748,   749
};

static const yytype_int16 yycheck[] =
{
       0,     2,     0,     9,    67,   516,   162,   636,     9,    15,
      35,   131,    13,   162,    15,    10,   494,     9,    19,   713,
       9,    27,     1,    15,     9,     1,    27,     9,   177,     1,
      15,    32,     9,    15,    35,    27,     1,   104,    15,    64,
       1,   190,    27,     1,    32,    27,     1,   497,     1,     1,
       1,    32,     9,     1,     1,     9,    57,   206,     1,    75,
     510,    35,    53,    64,    65,    38,   104,    67,     1,     1,
      70,    87,    70,     1,   223,    48,     1,    35,     1,     0,
      26,    48,     1,     1,   534,    53,   780,    95,     1,   718,
      40,    41,    27,   543,    38,    90,     1,     1,   106,   343,
     344,     9,    48,    48,    48,    19,    95,    95,   104,   104,
       9,   102,   103,   106,    95,     9,     9,   104,     1,   135,
       9,     9,   106,   817,   280,   104,   106,   128,   104,   104,
     131,   280,   104,   106,   102,   103,     9,     9,    95,   104,
     296,    95,   105,   104,     9,     9,   104,   296,   777,   104,
       9,   104,   104,   104,   155,    38,   104,   104,   636,   184,
     162,   104,   640,    46,    47,    48,    49,    50,    51,     9,
      53,   104,   104,    56,    57,    58,   104,    91,    14,   104,
      16,   104,   198,   184,    20,   104,   104,    95,   213,    25,
     191,   104,     9,   643,   210,   196,    95,    33,    34,   104,
     104,    95,    95,   653,    53,    72,    95,    95,   224,     9,
     106,     1,   213,    80,    97,    98,    99,   100,   101,   102,
     103,   104,    95,    95,   159,    48,   676,    63,   229,     9,
      95,    95,   106,   249,    38,   104,    95,    25,   119,    75,
     718,   122,   123,   754,    48,    33,    34,   105,   104,   105,
     108,   100,   101,   102,   103,    95,    46,    47,    48,    49,
      50,    51,   382,    53,   106,    95,    56,    57,    58,   150,
     151,    26,    95,   289,   275,   725,   106,    32,    95,    53,
     110,   104,    56,   106,    95,   220,    32,    75,   124,   125,
     126,   127,    32,    95,   130,    95,   452,   808,   110,   777,
     110,   104,   105,   452,   106,   425,   369,    97,    98,    99,
     100,   101,   102,   103,   104,    95,   152,   153,   104,   105,
     156,   104,   105,   159,    72,    99,   100,   101,   102,   103,
     450,   781,    80,   333,   350,   333,   342,   343,   344,   789,
      72,   342,   343,   344,   110,    72,   182,    72,    80,   110,
     342,   343,   344,    80,   108,    80,   192,   342,   343,   344,
     342,   343,   344,   298,   108,   342,   343,   344,   105,   369,
     370,   106,    32,   823,   104,   104,   826,    30,   594,   595,
     596,   597,   218,   219,   220,   601,    53,   837,   838,    56,
     226,   227,   104,   843,   104,   231,   104,   104,   234,   104,
     104,   237,   238,   239,   104,    16,   242,   342,   343,   344,
     104,   104,   104,    53,   250,   104,   104,   104,   419,   118,
     119,   104,   424,   122,   123,    59,   104,    61,   548,    63,
      16,    65,    99,   100,   101,   102,   103,   105,   558,    30,
     276,   104,   278,   563,    19,   104,   104,   449,    93,   104,
     104,   150,   151,   104,   290,   154,   104,   156,   157,   158,
     100,   101,   102,   103,   107,   301,   104,   104,   107,   104,
      92,   104,   104,   309,   310,   311,   312,   313,   314,   315,
     316,   317,   318,   319,   320,   321,   322,   323,   324,   325,
     326,    93,   104,   613,   494,    10,    32,   497,   107,   107,
      74,   107,   107,    91,   104,   104,    38,    92,   104,    74,
     510,   347,   348,   349,   104,   516,   517,    10,   354,    74,
     107,   104,    92,   359,   529,   530,   531,   107,   107,   107,
     107,   230,   104,   104,   534,    92,   656,   104,   107,   539,
     104,   104,   104,   543,   380,   162,    46,    47,    48,    49,
      92,   553,    92,    53,    92,   104,    56,    57,    58,    92,
     177,   104,   398,   104,   400,   104,   402,    70,   404,    34,
     539,   640,   521,   190,   515,    27,   705,   413,   414,   415,
     416,    27,   418,   419,   445,   419,   422,    -1,   590,   206,
      -1,   711,    -1,    -1,    -1,    -1,    -1,    97,    98,    99,
     100,   101,   102,   103,    -1,    -1,   223,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   616,   617,    -1,    -1,    -1,   455,
     456,   457,   458,   459,   460,   461,   462,   463,   464,   465,
     466,   467,   468,   469,   470,   471,   636,   473,   663,    -1,
     640,    -1,   642,   643,   642,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   653,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   663,   280,    -1,    -1,    -1,   366,    -1,    -1,
      -1,   507,   508,    -1,    -1,    -1,   676,    -1,   680,   296,
      -1,    -1,    -1,    -1,    -1,   687,    -1,   689,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   397,    -1,
     399,    -1,   401,    -1,   403,    -1,   708,    -1,    -1,    -1,
     546,    -1,    -1,     1,   714,    -1,   714,    -1,   718,    -1,
      -1,    -1,    -1,    -1,    -1,   725,    -1,    -1,   730,   734,
     735,   736,   737,   738,   739,   740,   741,   742,   743,   744,
     745,   746,   747,   748,   749,   444,   445,    -1,   447,   448,
      -1,   587,    -1,   754,    -1,    -1,    -1,   593,    46,    47,
      48,    49,    50,    51,    -1,    53,    -1,    -1,    56,    57,
      58,    -1,   774,    -1,    -1,    -1,    -1,   777,    -1,    32,
      -1,   781,    -1,    -1,    -1,    38,    -1,    -1,    -1,   789,
      -1,    -1,    -1,    46,    47,    48,    49,    50,    51,    -1,
      53,   806,    -1,    56,    57,    58,    -1,   808,    -1,    97,
      98,    99,   100,   101,   102,   103,   104,    -1,    -1,    -1,
      -1,    -1,    -1,   823,     1,    -1,   826,    -1,    -1,   528,
     529,   530,   531,    -1,    -1,   452,    -1,   837,   838,    -1,
       1,    -1,    -1,   843,    97,    98,    99,   100,   101,   102,
     103,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     559,    -1,    -1,    -1,    -1,    -1,   565,    -1,    -1,    46,
      47,    48,    49,    50,    51,    -1,    53,    -1,   577,    56,
      57,    58,    -1,    -1,    -1,    46,    47,    48,    49,    50,
      51,   727,    53,    -1,    -1,    56,    57,    58,    -1,   598,
      -1,   600,    -1,    -1,    -1,   604,   605,    -1,     1,    -1,
      -1,   528,   529,   530,   531,    -1,    -1,    -1,    -1,    -1,
      97,    98,    99,   100,   101,   102,   103,   104,     1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    97,    98,    99,   100,
     101,   102,   103,   104,    -1,    -1,    -1,   783,    -1,    -1,
      -1,    -1,    -1,    46,    47,    48,    49,    50,    51,    -1,
      53,    -1,    -1,    56,    57,    58,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    46,    47,    48,    49,    50,    51,    -1,
      53,    -1,    -1,    56,    57,    58,    -1,    -1,    -1,    -1,
      -1,    -1,   691,   692,   693,   694,    -1,    -1,    -1,    -1,
     699,   700,   701,   702,    97,    98,    99,   100,   101,   102,
     103,   104,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    97,    98,    99,   100,   101,   102,
     103,   104,    -1,    -1,    -1,   734,   735,   736,   737,   738,
     739,   740,   741,   742,   743,   744,   745,   746,   747,   748,
     749,    -1,    -1,    -1,    -1,    -1,    -1,    46,    47,    48,
      49,    50,    51,    -1,    53,    -1,    -1,    56,    57,    58,
      -1,   770,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   806,    97,    98,
      99,   100,   101,   102,   103,   814,   105,   734,   735,   736,
     737,   738,   739,   740,   741,   742,   743,   744,   745,   746,
     747,   748,   749,     1,    -1,    -1,     4,     5,     6,     7,
       8,    -1,    10,    11,    12,    13,    14,    15,    16,    17,
      18,    19,    20,    21,    22,    23,    24,    25,    26,    27,
      28,    29,    30,    31,    32,    33,    34,    35,    36,    37,
      38,    -1,    40,    41,    42,    43,    44,    45,    -1,    -1,
      -1,    -1,    -1,    -1,    52,    -1,    54,    55,    -1,   806,
      -1,    59,    60,    61,    62,    63,    64,    65,    66,    67,
      68,    69,    70,    71,    72,    73,    74,    -1,    76,    77,
      78,    79,    80,    -1,    -1,    83,    84,    85,    86,    87,
      88,    89,    90,    -1,    -1,    -1,    94,    -1,    -1,    -1,
      -1,    -1,   100,   101,    -1,    -1,   104,    -1,   106,    -1,
      -1,   109,     4,     5,     6,     7,     8,    -1,    10,    11,
      12,    13,    14,    15,    16,    17,    18,    19,    20,    21,
      22,    23,    24,    25,    26,    27,    28,    29,    30,    31,
      32,    33,    34,    35,    36,    37,    38,    -1,    40,    41,
      42,    43,    44,    45,    -1,    -1,    -1,    -1,    -1,    -1,
      52,    -1,    54,    55,    -1,    -1,    -1,    59,    60,    61,
      62,    63,    64,    65,    66,    67,    68,    69,    70,    71,
      72,    73,    74,    -1,    76,    77,    78,    79,    80,    -1,
      -1,    83,    84,    85,    86,    87,    88,    89,    90,    -1,
      -1,    -1,    94,    -1,    -1,    -1,    -1,    -1,   100,   101,
      -1,    -1,    -1,    -1,   106,    -1,    -1,   109,   110,     4,
       5,     6,     7,     8,    -1,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    -1,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    51,    52,    53,    54,
      55,    56,    57,    58,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    74,
      -1,    76,    77,    78,    79,    80,    -1,    -1,    83,    84,
      85,    86,    87,    88,    89,    90,    -1,    -1,    -1,    94,
      -1,    -1,    97,    98,    99,   100,   101,   102,   103,    -1,
     105,   106,    -1,    -1,   109,     4,     5,     6,     7,     8,
      -1,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      19,    20,    21,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    38,
      -1,    40,    41,    42,    43,    44,    45,    46,    47,    48,
      49,    50,    51,    52,    53,    54,    55,    56,    57,    58,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    74,    -1,    76,    77,    78,
      79,    80,    -1,    -1,    83,    84,    85,    86,    87,    88,
      89,    90,    -1,    -1,    -1,    94,    -1,    -1,    97,    98,
      99,   100,   101,   102,   103,    -1,   105,   106,    -1,    -1,
     109,     4,     5,     6,     7,     8,    -1,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    19,    20,    21,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    38,    -1,    40,    41,    42,
      43,    44,    45,    46,    47,    48,    49,    50,    51,    52,
      53,    54,    55,    56,    57,    58,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    74,    -1,    76,    77,    78,    79,    80,    -1,    -1,
      83,    84,    85,    86,    87,    88,    89,    90,    -1,    -1,
      -1,    94,    -1,    -1,    97,    98,    99,   100,   101,   102,
     103,    -1,   105,   106,    -1,    -1,   109,     4,     5,     6,
       7,     8,    -1,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    19,    20,    21,    22,    23,    24,    25,    26,
      27,    28,    29,    30,    31,    32,    33,    34,    35,    36,
      37,    38,    -1,    40,    41,    42,    43,    44,    45,    46,
      47,    48,    49,    50,    51,    52,    53,    54,    55,    56,
      57,    58,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    74,    -1,    76,
      77,    78,    79,    80,    -1,    -1,    83,    84,    85,    86,
      87,    88,    89,    90,    -1,    -1,    -1,    94,    -1,    -1,
      97,    98,    99,   100,   101,   102,   103,    -1,   105,   106,
      -1,    -1,   109,     4,     5,     6,     7,     8,    -1,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    38,    -1,    40,
      41,    42,    43,    44,    45,    46,    47,    48,    49,    50,
      51,    52,    53,    54,    55,    56,    57,    58,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    74,    -1,    76,    77,    78,    79,    80,
      -1,    -1,    83,    84,    85,    86,    87,    88,    89,    90,
      -1,    -1,    -1,    94,    -1,    -1,    97,    98,    99,   100,
     101,   102,   103,    -1,    -1,   106,    -1,    -1,   109,     4,
       5,     6,     7,     8,    -1,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    -1,    40,    41,    42,    43,    44,
      45,    -1,    -1,    -1,    -1,    -1,    -1,    52,    -1,    54,
      55,    -1,    -1,    -1,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    74,
      75,    76,    77,    78,    79,    80,    81,    82,    83,    84,
      85,    86,    87,    88,    89,    90,    -1,    -1,    -1,    94,
      -1,    -1,    -1,    -1,    -1,   100,   101,    -1,    -1,    -1,
      -1,   106,    -1,    -1,   109,     4,     5,     6,     7,     8,
      -1,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      19,    20,    21,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    38,
      -1,    40,    41,    42,    43,    44,    45,    -1,    -1,    48,
      -1,    -1,    -1,    52,    -1,    54,    55,    -1,    -1,    -1,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    74,    -1,    76,    77,    78,
      79,    80,    -1,    -1,    83,    84,    85,    86,    87,    88,
      89,    90,    -1,    -1,    -1,    94,    95,    -1,    -1,    -1,
      -1,   100,   101,    -1,    -1,    -1,    -1,   106,    -1,    -1,
     109,     4,     5,     6,     7,     8,    -1,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    19,    20,    21,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    38,    -1,    40,    41,    42,
      43,    44,    45,    -1,    -1,    -1,    -1,    -1,    -1,    52,
      -1,    54,    55,    -1,    -1,    -1,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    74,    -1,    76,    77,    78,    79,    80,    -1,    -1,
      83,    84,    85,    86,    87,    88,    89,    90,    -1,    -1,
      -1,    94,    -1,    -1,    -1,    -1,    -1,   100,   101,    -1,
      -1,    -1,    -1,   106,   107,    -1,   109,     4,     5,     6,
       7,     8,    -1,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    19,    20,    21,    22,    23,    24,    25,    26,
      27,    28,    29,    30,    31,    32,    33,    34,    35,    36,
      37,    38,    -1,    40,    41,    42,    43,    44,    45,    -1,
      -1,    -1,    -1,    -1,    -1,    52,    -1,    54,    55,    -1,
      -1,    -1,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    74,    -1,    76,
      77,    78,    79,    80,    -1,    -1,    83,    84,    85,    86,
      87,    88,    89,    90,    -1,    -1,    -1,    94,    -1,    -1,
      -1,    -1,    -1,   100,   101,    -1,    -1,    -1,    -1,   106,
     107,    -1,   109,     4,     5,     6,     7,     8,    -1,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    38,    -1,    40,
      41,    42,    43,    44,    45,    -1,    -1,    -1,    -1,    -1,
      -1,    52,    -1,    54,    55,    -1,    -1,    -1,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    74,    -1,    76,    77,    78,    79,    80,
      -1,    -1,    83,    84,    85,    86,    87,    88,    89,    90,
      -1,    -1,    -1,    94,    -1,    -1,    -1,    -1,    -1,   100,
     101,    -1,    -1,    -1,    -1,   106,   107,    -1,   109,     4,
       5,     6,     7,     8,    -1,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    -1,    40,    41,    42,    43,    44,
      45,    -1,    -1,    -1,    -1,    -1,    -1,    52,    -1,    54,
      55,    -1,    -1,    -1,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    74,
      -1,    76,    77,    78,    79,    80,    -1,    -1,    83,    84,
      85,    86,    87,    88,    89,    90,    -1,    -1,    -1,    94,
      -1,    -1,    -1,    -1,    -1,   100,   101,    -1,    -1,    -1,
      -1,   106,   107,    -1,   109,     4,     5,     6,     7,     8,
      -1,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      19,    20,    21,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    38,
      -1,    40,    41,    42,    43,    44,    45,    -1,    -1,    -1,
      -1,    -1,    -1,    52,    -1,    54,    55,    -1,    -1,    -1,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    74,    -1,    76,    77,    78,
      79,    80,    -1,    -1,    83,    84,    85,    86,    87,    88,
      89,    90,    -1,    -1,    -1,    94,    -1,    -1,    -1,    -1,
      -1,   100,   101,    -1,    -1,    -1,    -1,   106,   107,    -1,
     109,     4,     5,     6,     7,     8,    -1,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    19,    20,    21,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    38,    -1,    40,    41,    42,
      43,    44,    45,    -1,    -1,    -1,    -1,    -1,    -1,    52,
      -1,    54,    55,    -1,    -1,    -1,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    74,    -1,    76,    77,    78,    79,    80,    -1,    -1,
      83,    84,    85,    86,    87,    88,    89,    90,    -1,    -1,
      -1,    94,    -1,    -1,    -1,    -1,    -1,   100,   101,    -1,
      -1,    -1,    -1,   106,   107,    -1,   109,     4,     5,     6,
       7,     8,    -1,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    19,    20,    21,    22,    23,    24,    25,    26,
      27,    28,    29,    30,    31,    32,    33,    34,    35,    36,
      37,    38,    -1,    40,    41,    42,    43,    44,    45,    -1,
      -1,    -1,    -1,    -1,    -1,    52,    -1,    54,    55,    -1,
      -1,    -1,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    74,    -1,    76,
      77,    78,    79,    80,    -1,    -1,    83,    84,    85,    86,
      87,    88,    89,    90,    -1,    -1,    -1,    94,    -1,    -1,
      -1,    -1,    -1,   100,   101,    -1,    -1,    -1,    -1,   106,
     107,    -1,   109,     4,     5,     6,     7,     8,    -1,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    38,    -1,    40,
      41,    42,    43,    44,    45,    -1,    -1,    -1,    -1,    -1,
      -1,    52,    -1,    54,    55,    -1,    -1,    -1,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    74,    -1,    76,    77,    78,    79,    80,
      -1,    -1,    83,    84,    85,    86,    87,    88,    89,    90,
      -1,    -1,    -1,    94,    -1,    -1,    -1,    -1,    -1,   100,
     101,    -1,    -1,    -1,    -1,   106,   107,    -1,   109,     4,
       5,     6,     7,     8,    -1,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    -1,    40,    41,    42,    43,    44,
      45,    -1,    -1,    -1,    -1,    -1,    -1,    52,    -1,    54,
      55,    -1,    -1,    -1,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    74,
      -1,    76,    77,    78,    79,    80,    -1,    -1,    83,    84,
      85,    86,    87,    88,    89,    90,    -1,    -1,    -1,    94,
      -1,    -1,    -1,    -1,    -1,   100,   101,    -1,    -1,    -1,
      -1,   106,    -1,    -1,   109,     4,     5,     6,     7,     8,
      -1,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      19,    20,    21,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    38,
      -1,    40,    41,    42,    43,    44,    45,    -1,    -1,    -1,
      -1,    -1,    -1,    52,    -1,    54,    55,    -1,    -1,    -1,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    74,    -1,    76,    77,    78,
      79,    80,    -1,    -1,    83,    84,    85,    86,    87,    88,
      89,    90,    -1,    -1,    -1,    94,    -1,    -1,    -1,    -1,
      -1,   100,   101,    -1,    -1,    -1,    -1,   106,    -1,    -1,
     109,     4,     5,     6,     7,     8,    -1,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    19,    20,    21,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    38,    -1,    40,    41,    42,
      43,    44,    45,    -1,    -1,    -1,    -1,    -1,    -1,    52,
      -1,    54,    55,    -1,    -1,    -1,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    74,    -1,    76,    77,    78,    79,    80,    -1,    -1,
      83,    84,    85,    86,    87,    88,    89,    90,    -1,    -1,
      -1,    94,    -1,    -1,    -1,    -1,    -1,   100,   101,    -1,
      -1,    -1,    -1,   106,    -1,    -1,   109,     4,     5,     6,
       7,     8,    -1,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    19,    20,    21,    22,    23,    24,    25,    26,
      27,    28,    29,    30,    31,    32,    33,    34,    35,    36,
      37,    38,    -1,    40,    41,    42,    43,    44,    45,    -1,
      -1,    -1,    -1,    -1,    -1,    52,    -1,    54,    55,    -1,
      -1,    -1,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    74,    -1,    76,
      77,    78,    79,    80,    -1,    -1,    83,    84,    85,    86,
      87,    88,    89,    90,    -1,    -1,    -1,    94,    -1,    -1,
      -1,    -1,    -1,   100,   101,    -1,    -1,    -1,    -1,   106,
      -1,    -1,   109,     4,     5,     6,     7,     8,    -1,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    38,    -1,    40,
      41,    42,    43,    44,    45,    -1,    -1,    -1,    -1,    -1,
      -1,    52,    -1,    54,    55,    -1,    -1,    -1,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    74,    -1,    76,    77,    78,    79,    80,
      -1,    -1,    83,    84,    85,    86,    87,    88,    89,    90,
      -1,    -1,    -1,    94,    -1,    -1,    -1,    -1,    -1,   100,
     101,    -1,    -1,    -1,    -1,   106,    -1,    -1,   109,     4,
       5,     6,     7,     8,    -1,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    -1,    40,    41,    42,    43,    44,
      45,    -1,    -1,    -1,    -1,    -1,    -1,    52,    -1,    54,
      55,    -1,    -1,    -1,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    74,
      -1,    76,    77,    78,    79,    80,    -1,    -1,    83,    84,
      85,    86,    87,    88,    89,    90,    -1,    -1,    -1,    94,
      -1,    -1,    -1,    -1,    -1,   100,   101,    -1,    -1,    -1,
      -1,   106,    -1,    -1,   109,     4,     5,     6,     7,     8,
      -1,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      19,    20,    21,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    38,
      -1,    40,    41,    42,    43,    44,    45,    -1,    -1,    -1,
      -1,    -1,    -1,    52,    -1,    54,    55,    -1,    -1,    -1,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    74,    -1,    76,    77,    78,
      79,    80,    -1,    -1,    83,    84,    85,    86,    87,    88,
      89,    90,    -1,    -1,    -1,    94,    -1,    -1,    -1,    -1,
      -1,   100,   101,    -1,    -1,    -1,    -1,   106,    -1,    -1,
     109,     4,     5,     6,     7,     8,    -1,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    19,    20,    21,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    38,    -1,    40,    41,    42,
      43,    44,    45,    -1,    -1,    -1,    -1,    -1,    -1,    52,
      -1,    54,    55,    -1,    -1,    -1,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    74,    -1,    76,    77,    78,    79,    80,    -1,    -1,
      83,    84,    85,    86,    87,    88,    89,    90,    -1,    -1,
      -1,    94,    -1,    -1,    -1,    -1,    -1,   100,   101,    -1,
      -1,    -1,    -1,   106,    -1,    -1,   109,     4,     5,     6,
       7,     8,    -1,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    19,    20,    21,    22,    23,    24,    25,    26,
      27,    28,    29,    30,    31,    32,    33,    34,    35,    36,
      37,    38,    -1,    40,    41,    42,    43,    44,    45,    -1,
      -1,    -1,    -1,    -1,    -1,    52,    -1,    54,    55,    -1,
      -1,    -1,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    74,    -1,    76,
      77,    78,    79,    80,    -1,    -1,    83,    84,    85,    86,
      87,    88,    89,    90,    -1,    -1,    -1,    94,    -1,    -1,
      -1,    -1,    -1,   100,   101,    -1,    -1,    -1,    -1,   106,
      -1,    -1,   109,     4,     5,     6,     7,     8,    -1,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    38,    -1,    40,
      41,    42,    43,    44,    45,    -1,    -1,    -1,    -1,    -1,
      -1,    52,    -1,    54,    55,    -1,    -1,    -1,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    74,    -1,    76,    77,    78,    79,    80,
      -1,    -1,    83,    84,    85,    86,    87,    88,    89,    90,
      -1,    -1,    -1,    94,    -1,    -1,    -1,    -1,    -1,   100,
     101,    -1,    -1,    -1,    -1,   106,    -1,    -1,   109,     4,
       5,     6,     7,     8,    -1,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    -1,    40,    41,    42,    43,    44,
      45,    -1,    -1,    -1,    -1,    -1,    -1,    52,    -1,    54,
      55,    -1,    -1,    -1,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    74,
      -1,    76,    77,    78,    79,    80,    -1,    -1,    83,    84,
      85,    86,    87,    88,    89,    90,    -1,    -1,    -1,    94,
      -1,    -1,    -1,    -1,    -1,   100,   101,    -1,    -1,    -1,
      -1,   106,    -1,    -1,   109,     4,     5,     6,     7,     8,
      -1,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      19,    20,    21,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    38,
      -1,    40,    41,    42,    43,    44,    45,    -1,    -1,    -1,
      -1,    -1,    -1,    52,    -1,    54,    55,    -1,    -1,    -1,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    74,    -1,    76,    77,    78,
      79,    80,    -1,    -1,    83,    84,    85,    86,    87,    88,
      89,    90,    -1,    -1,    -1,    94,    -1,    -1,    -1,    -1,
      -1,   100,   101,    -1,    -1,    -1,    -1,   106,    -1,    -1,
     109,     4,     5,     6,     7,     8,    -1,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    19,    20,    21,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    38,    -1,    40,    41,    42,
      43,    44,    45,    -1,    -1,    -1,    -1,    -1,    -1,    52,
      -1,    54,    55,    -1,    -1,    -1,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    74,    -1,    76,    77,    78,    79,    80,    -1,    -1,
      83,    84,    85,    86,    87,    88,    89,    90,    -1,    -1,
      -1,    94,    -1,    -1,    -1,    -1,    -1,   100,   101,    -1,
      -1,    -1,    -1,   106,    -1,    -1,   109,     4,     5,     6,
       7,     8,    -1,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    19,    20,    21,    22,    23,    24,    25,    26,
      27,    28,    29,    30,    31,    32,    33,    34,    35,    36,
      37,    38,    -1,    40,    41,    42,    43,    44,    45,    -1,
      -1,    -1,    -1,    -1,    -1,    52,    -1,    54,    55,    -1,
      -1,    -1,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    74,    -1,    76,
      77,    78,    79,    80,    -1,    -1,    83,    84,    85,    86,
      87,    88,    89,    90,    -1,    -1,    -1,    94,    -1,    -1,
      -1,    -1,    -1,   100,   101,    -1,    -1,    -1,    -1,   106,
      -1,    -1,   109,     4,     5,     6,     7,     8,    -1,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    38,    -1,    40,
      41,    42,    43,    44,    45,    -1,    -1,    -1,    -1,    -1,
      -1,    52,    -1,    54,    55,    -1,    -1,    -1,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    74,    -1,    76,    77,    78,    79,    80,
      -1,    -1,    83,    84,    85,    86,    87,    88,    89,    90,
      -1,    -1,    -1,    94,    -1,    -1,    -1,    -1,    -1,   100,
     101,    -1,    -1,    -1,    -1,   106,    -1,    -1,   109,     4,
       5,     6,     7,     8,    -1,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    -1,    40,    41,    42,    43,    44,
      45,    -1,    -1,    -1,    -1,    -1,    -1,    52,    -1,    54,
      55,    -1,    -1,    -1,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    74,
      -1,    76,    77,    78,    79,    80,    -1,    -1,    83,    84,
      85,    86,    87,    88,    89,    90,    -1,    -1,    -1,    94,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     105,   106,    -1,    -1,   109,     4,     5,     6,     7,     8,
      -1,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      19,    20,    21,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    38,
      -1,    40,    41,    42,    43,    44,    45,    -1,    -1,    -1,
      -1,    -1,    -1,    52,    -1,    54,    55,    -1,    -1,    -1,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    74,    -1,    76,    77,    78,
      79,    80,    -1,    -1,    83,    84,    85,    86,    87,    88,
      89,    90,    -1,    -1,    -1,    94,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   106,     6,    -1,
     109,    -1,    10,    11,    12,    13,    14,    15,    16,    17,
      18,    19,    20,    21,    22,    23,    24,    25,    26,    27,
      28,    29,    30,    31,    32,    33,    34,    35,    36,    37,
      38,    -1,    40,    41,    42,    43,    44,    45,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    54,    55,    -1,    -1,
      -1,    59,    60,    61,    62,    63,    64,    65,    66,    67,
      68,    69,    70,    71,    72,    73,    74,    -1,    76,    77,
      78,    79,    80,    -1,    -1,    83,    84,    85,    86,    87,
      88,    89,    90,    -1,    -1,    -1,    94,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   106,     6,
      -1,   109,    -1,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    19,    20,    21,    22,    23,    24,    25,    26,
      27,    28,    29,    30,    31,    32,    33,    34,    35,    36,
      37,    38,    -1,    40,    41,    42,    43,    44,    45,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    54,    55,    -1,
      -1,    -1,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    74,    -1,    76,
      77,    78,    79,    80,    -1,    -1,    83,    84,    85,    86,
      87,    88,    89,    90,    -1,    -1,    -1,    94,    -1,    -1,
      -1,    -1,    -1,     1,    -1,    -1,    -1,    -1,     6,   106,
      -1,    -1,   109,    11,    12,    13,    14,    15,    16,    17,
      18,    -1,    20,    21,    22,    23,    24,    25,    26,    27,
      -1,    29,    30,    31,    32,    33,    34,    35,    36,    -1,
      38,    39,    40,    41,    -1,    43,    44,    45,    -1,    -1,
      -1,    -1,     1,    -1,    -1,    -1,    54,    55,    -1,    -1,
      -1,    59,    60,    61,    62,    63,    64,    65,    66,    67,
      68,    69,    70,    71,    72,    73,    74,     1,    76,    77,
      78,    79,    80,    -1,    -1,    83,    84,    85,    86,    87,
      88,    -1,    -1,    91,    -1,    -1,    94,    46,    47,    48,
      49,    50,    51,    -1,    53,    -1,   104,    56,    57,    58,
      -1,     1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    32,    46,    47,    48,    49,    50,    51,    -1,    53,
      -1,    -1,    56,    57,    58,    46,    47,    48,    49,    50,
      51,    -1,    53,    -1,    -1,    56,    57,    58,    97,    98,
      99,   100,   101,   102,   103,   104,    46,    47,    48,    49,
      50,    51,    -1,    53,    -1,    -1,    56,    57,    58,    -1,
      -1,    -1,    -1,    97,    98,    99,   100,   101,   102,   103,
     104,    -1,    -1,    -1,    -1,    -1,    97,    98,    99,   100,
     101,   102,   103,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    97,    98,    99,
     100,   101,   102,   103,   104,     6,    -1,    -1,    -1,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    -1,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    -1,    38,    39,    40,
      41,    42,    43,    44,    45,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    54,    55,    -1,    -1,    -1,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    74,    -1,    76,    77,    78,    79,    80,
      -1,    -1,    83,    84,    85,    86,    87,    88,    89,    -1,
      91,    -1,    -1,    94,    -1,    -1,    -1,    -1,    -1,     6,
      -1,    -1,    -1,   104,    11,    12,    13,    14,    15,    16,
      17,    18,    -1,    20,    21,    22,    23,    24,    25,    26,
      27,    -1,    29,    30,    31,    32,    33,    34,    35,    36,
      -1,    38,    39,    40,    41,    -1,    43,    44,    45,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    54,    55,    -1,
      -1,    -1,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    74,    -1,    76,
      77,    78,    79,    80,    -1,    -1,    83,    84,    85,    86,
      87,    88,    -1,    -1,    91,    -1,    -1,    94,    -1,    -1,
      -1,    -1,    -1,     6,    -1,    -1,    -1,   104,    11,    12,
      13,    14,    15,    16,    17,    18,    -1,    20,    21,    22,
      23,    24,    25,    26,    27,    -1,    29,    30,    31,    32,
      33,    34,    35,    36,    -1,    38,    39,    40,    41,    -1,
      43,    44,    45,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    54,    55,    -1,    -1,    -1,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    74,    -1,    76,    77,    78,    79,    80,    -1,    -1,
      83,    84,    85,    86,    87,    88,    -1,    -1,    91,    -1,
      -1,    94,    -1,    -1,    -1,    -1,    -1,     6,    -1,    -1,
      -1,   104,    11,    12,    13,    14,    15,    16,    17,    18,
      -1,    20,    21,    22,    23,    24,    25,    26,    27,    -1,
      29,    30,    31,    32,    33,    34,    35,    36,    -1,    38,
      39,    40,    41,    -1,    43,    44,    45,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    54,    55,    -1,    -1,    -1,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    74,    -1,    76,    77,    78,
      79,    80,    -1,    -1,    83,    84,    85,    86,    87,    88,
      -1,    -1,    91,    -1,    -1,    94,    -1,    -1,    -1,    -1,
      -1,     6,    -1,    -1,    -1,   104,    11,    12,    13,    14,
      15,    16,    17,    18,    -1,    20,    21,    22,    23,    24,
      25,    26,    27,    -1,    29,    30,    31,    32,    33,    34,
      35,    36,    -1,    38,    39,    40,    41,    -1,    43,    44,
      45,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    54,
      55,    -1,    -1,    -1,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    74,
      -1,    76,    77,    78,    79,    80,    -1,    -1,    83,    84,
      85,    86,    87,    88,    -1,    -1,    -1,    -1,    -1,    94,
      -1,    -1,    -1,    -1,    -1,    -1,     6,    -1,    -1,   104,
      10,    11,    12,    13,    14,    15,    16,    17,    18,    19,
      20,    21,    22,    23,    24,    25,    26,    27,    28,    29,
      30,    31,    32,    33,    34,    35,    36,    37,    38,    -1,
      40,    41,    42,    43,    44,    45,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    54,    55,    -1,    -1,    -1,    59,
      60,    61,    62,    63,    64,    65,    66,    67,    68,    69,
      70,    71,    72,    73,    74,    -1,    76,    77,    78,    79,
      80,    -1,    -1,    83,    84,    85,    86,    87,    88,    89,
      90,     6,    -1,    -1,    94,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    -1,    40,    41,    42,    43,    44,
      45,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    54,
      55,    -1,    -1,    -1,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    74,
      -1,    76,    77,    78,    79,    80,    -1,    -1,    83,    84,
      85,    86,    87,    88,    89,    90,     6,    -1,    -1,    94,
      10,    11,    12,    13,    14,    15,    16,    17,    18,    19,
      20,    21,    22,    23,    24,    25,    26,    27,    28,    29,
      30,    31,    32,    33,    34,    35,    36,    37,    38,    -1,
      40,    41,    42,    43,    44,    45,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    54,    55,    -1,    -1,    -1,    59,
      60,    61,    62,    63,    64,    65,    66,    67,    68,    69,
      70,    71,    72,    73,    74,    -1,    76,    77,    78,    79,
      80,    -1,    -1,    83,    84,    85,    86,    87,    88,    89,
      90,     6,    -1,    -1,    94,    -1,    11,    12,    13,    14,
      15,    16,    17,    18,    -1,    20,    21,    22,    23,    24,
      -1,    26,    27,    -1,    29,    30,    31,    32,    33,    34,
      35,    36,    -1,    38,    -1,    40,    41,    -1,    43,    44,
      45,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    54,
      55,    -1,    -1,    -1,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    74,
      18,    76,    77,    78,    79,    80,    -1,    -1,    83,    84,
      85,    86,    -1,    88,    46,    47,    -1,    49,    -1,    94,
      38,    53,    -1,    -1,    56,    57,    58,    -1,    46,    47,
      48,    49,    50,    51,    -1,    53,    32,    -1,    56,    57,
      58,    -1,    38,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      46,    47,    48,    49,    50,    51,    -1,    53,    -1,    -1,
      56,    57,    58,    -1,    -1,    97,    98,    99,   100,   101,
     102,   103,    32,    -1,    -1,    -1,    -1,    -1,    38,    97,
      98,    99,   100,   101,   102,   103,    46,    47,    48,    49,
      50,    51,    -1,    53,    32,    -1,    56,    57,    58,    -1,
      38,    97,    98,    99,   100,   101,   102,   103,    46,    47,
      48,    49,    50,    51,    -1,    53,    -1,    -1,    56,    57,
      58,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      32,    -1,    -1,    -1,    -1,    -1,    -1,    97,    98,    99,
     100,   101,   102,   103,    46,    47,    48,    49,    50,    51,
      -1,    53,    32,    -1,    56,    57,    58,    -1,    -1,    97,
      98,    99,   100,   101,   102,   103,    46,    47,    48,    49,
      50,    51,    -1,    53,    -1,    -1,    56,    57,    58,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    32,    -1,
      -1,    -1,    -1,    -1,    -1,    97,    98,    99,   100,   101,
     102,   103,    46,    47,    48,    49,    50,    51,    -1,    53,
      32,    -1,    56,    57,    58,    -1,    -1,    97,    98,    99,
     100,   101,   102,   103,    46,    47,    -1,    49,    50,    51,
      37,    53,    -1,    -1,    56,    57,    58,    -1,    -1,    46,
      47,    48,    49,    50,    51,    -1,    53,    -1,    -1,    56,
      57,    58,    -1,    97,    98,    99,   100,   101,   102,   103,
      46,    47,    48,    49,    50,    51,    -1,    53,    -1,    -1,
      56,    57,    58,    -1,    -1,    97,    98,    99,   100,   101,
     102,   103,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      97,    98,    99,   100,   101,   102,   103,    46,    47,    48,
      49,    50,    51,    -1,    53,    -1,    -1,    56,    57,    58,
      96,    97,    98,    99,   100,   101,   102,   103,    -1,    -1,
      -1,    -1,   108,    46,    47,    48,    49,    50,    51,    -1,
      53,    -1,    -1,    56,    57,    58,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    97,    98,
      99,   100,   101,   102,   103,    -1,    -1,    -1,    -1,   108,
      46,    47,    48,    49,    50,    51,    -1,    53,    -1,    -1,
      56,    57,    58,    -1,    97,    98,    99,   100,   101,   102,
     103,    -1,   105,    -1,   107,    46,    47,    48,    49,    50,
      51,    -1,    53,    -1,    -1,    56,    57,    58,    46,    47,
      48,    49,    50,    51,    -1,    53,    -1,    -1,    56,    57,
      58,    97,    98,    99,   100,   101,   102,   103,    -1,   105,
      -1,   107,    46,    47,    48,    49,    50,    51,    -1,    53,
      -1,    -1,    56,    57,    58,    -1,    97,    98,    99,   100,
     101,   102,   103,    -1,   105,    -1,   107,    -1,    -1,    97,
      98,    99,   100,   101,   102,   103,    -1,   105,    -1,   107,
      46,    47,    48,    49,    50,    51,    -1,    53,    -1,    -1,
      56,    57,    58,    97,    98,    99,   100,   101,   102,   103,
      -1,   105,    -1,   107,    46,    47,    48,    49,    50,    51,
      -1,    53,    -1,    -1,    56,    57,    58,    46,    47,    48,
      49,    50,    51,    -1,    53,    -1,    -1,    56,    57,    58,
      -1,    97,    98,    99,   100,   101,   102,   103,    -1,   105,
      -1,   107,    46,    47,    48,    49,    50,    51,    -1,    53,
      -1,    -1,    56,    57,    58,    97,    98,    99,   100,   101,
     102,   103,    -1,   105,    -1,   107,    -1,    -1,    97,    98,
      99,   100,   101,   102,   103,    -1,   105,    -1,   107,    46,
      47,    48,    49,    50,    51,    -1,    53,    -1,    -1,    56,
      57,    58,    -1,    97,    98,    99,   100,   101,   102,   103,
      -1,   105,    -1,   107,    46,    47,    48,    49,    50,    51,
      -1,    53,    -1,    -1,    56,    57,    58,    46,    47,    48,
      49,    50,    51,    -1,    53,    -1,    -1,    56,    57,    58,
      97,    98,    99,   100,   101,   102,   103,    -1,    -1,    -1,
     107,    46,    47,    48,    49,    50,    51,    -1,    53,    -1,
      -1,    56,    57,    58,    -1,    97,    98,    99,   100,   101,
     102,   103,    -1,    -1,    -1,   107,    -1,    -1,    97,    98,
      99,   100,   101,   102,   103,    -1,    -1,    -1,   107,    46,
      47,    48,    49,    50,    51,    -1,    53,    -1,    -1,    56,
      57,    58,    97,    98,    99,   100,   101,   102,   103,    -1,
      -1,    -1,   107,    46,    47,    48,    49,    50,    51,    -1,
      53,    -1,    -1,    56,    57,    58,    46,    47,    48,    49,
      50,    51,    -1,    53,    -1,    -1,    56,    57,    58,    -1,
      97,    98,    99,   100,   101,   102,   103,    -1,    -1,    -1,
     107,    46,    47,    48,    49,    50,    51,    -1,    53,    -1,
      -1,    56,    57,    58,    97,    98,    99,   100,   101,   102,
     103,    -1,    -1,    -1,   107,    -1,    -1,    97,    98,    99,
     100,   101,   102,   103,    -1,    -1,    -1,   107,    46,    47,
      48,    49,    50,    51,    -1,    53,    -1,    -1,    56,    57,
      58,    -1,    97,    98,    99,   100,   101,   102,   103,    -1,
      -1,    -1,   107,    46,    47,    48,    49,    50,    51,    -1,
      53,    -1,    -1,    56,    57,    58,    46,    47,    48,    49,
      50,    51,    -1,    53,    -1,    -1,    56,    57,    58,    97,
      98,    99,   100,   101,   102,   103,    -1,   105,    46,    47,
      48,    49,    50,    51,    -1,    53,    -1,    -1,    56,    57,
      58,    -1,    -1,    -1,    97,    98,    99,   100,   101,   102,
     103,   104,    -1,    -1,    -1,    -1,    -1,    97,    98,    99,
     100,   101,   102,   103,   104,    -1,    -1,    85,    86,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    97,
      98,    99,   100,   101,   102,   103,    46,    47,    48,    49,
      50,    51,    -1,    53,    -1,    -1,    56,    57,    58,    46,
      47,    48,    49,    50,    51,    -1,    53,    -1,    -1,    56,
      57,    58,    46,    47,    48,    49,    50,    51,    -1,    53,
      -1,    -1,    56,    57,    58,    85,    86,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    97,    98,    99,
     100,   101,   102,   103,    -1,    -1,    -1,    -1,    -1,    -1,
      97,    98,    99,   100,   101,   102,   103,    -1,    -1,    -1,
      -1,    -1,    -1,    97,    98,    99,   100,   101,   102,   103,
      46,    47,    -1,    49,    50,    51,    -1,    53,    -1,    -1,
      56,    57,    58,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    97,    98,    99,   100,   101,   102,   103
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_uint8 yystos[] =
{
       0,     6,    10,    11,    12,    13,    14,    15,    16,    17,
      18,    20,    21,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    38,    39,
      40,    41,    42,    43,    44,    45,    54,    55,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    74,    76,    77,    78,    79,    80,    83,
      84,    85,    86,    87,    88,    89,    91,    94,   104,   112,
     113,   114,   115,   116,   121,   123,   127,   128,   129,   130,
     135,   137,   138,   139,   141,   142,   143,   156,   157,   172,
      10,    17,    19,    20,    22,    23,    24,    25,    28,    29,
      31,    34,    35,    36,    37,    42,    43,    44,    45,    79,
      87,    88,    89,    90,    94,   122,   123,   124,    11,    12,
      13,    14,    15,    16,    59,    61,    63,    65,    79,    84,
     106,   109,   124,   151,   152,   153,   154,   158,   162,   174,
       1,    35,   104,   124,   125,   126,     4,     5,     7,     8,
      13,    14,    21,    30,    52,    79,    84,   100,   101,   106,
     124,   131,   132,   134,   150,   151,   152,   154,   159,   162,
     164,   166,   169,   170,   174,   177,   178,   179,   182,   183,
     154,   162,   106,   179,   124,     1,   104,   179,    35,   131,
     179,    40,    41,    12,    15,    16,    79,   124,   153,   154,
     159,   161,   172,   104,   124,   131,   179,   131,   134,   125,
     124,   179,   125,   124,   104,   129,     0,   114,    48,    95,
     106,   131,   155,   179,     9,   155,    48,    48,   104,   105,
      84,   106,   165,   178,   106,   165,   178,   106,   106,   106,
     165,   178,   106,   165,   179,   179,   179,   179,    73,   124,
     106,   179,     4,     5,     7,     8,   110,   124,   175,   176,
     179,   184,   185,   106,   155,     9,   155,   104,     1,   104,
     104,     1,   104,     1,   104,   105,   106,   165,   106,   165,
     179,   179,   178,    67,    68,    69,    70,    71,    78,   124,
     106,   178,   179,   178,   178,   107,   159,   179,   106,     1,
     104,   105,   133,   150,   180,   182,     1,   104,    32,    46,
      47,    48,    49,    50,    51,    53,    56,    57,    58,    97,
      98,    99,   100,   101,   102,   103,   105,   133,   180,   104,
       1,   104,   179,    37,   125,   104,     1,   104,     1,   104,
       1,   104,    27,    54,    55,   124,   179,   106,   106,   106,
     124,     9,    38,    48,   136,     1,   104,     1,   104,    40,
       1,   104,     1,   104,     1,   104,    32,   155,     1,    38,
     104,     1,   104,   125,   179,   179,   107,   179,     1,   104,
      48,   104,   106,   155,   179,   179,   124,   178,   107,   179,
      32,   179,   179,   179,   179,    32,   179,    32,    38,    32,
      38,    32,    38,    32,    38,    59,    61,    63,    65,   163,
     155,   179,   107,   110,   110,   110,   110,   108,   110,   105,
     108,   108,   105,   107,   185,   106,   104,   104,   104,   124,
     179,   179,    32,   180,    72,    80,    72,    80,    72,    80,
      72,    80,    72,    80,    32,    32,   179,    85,    86,   180,
     105,   107,   159,   104,   179,    46,    47,    48,    49,    50,
      51,    53,    56,    57,    58,    97,    98,    99,   100,   101,
     102,   103,   104,    30,   179,   179,   179,   179,   179,   179,
     179,   179,   179,   179,   179,   179,   179,   179,   179,   179,
     179,   179,   104,     1,   104,   127,     1,   104,   104,   104,
     104,   154,   159,   160,   162,   160,   160,    26,    48,     1,
     104,   179,   179,   179,   179,   104,    10,    90,   104,   117,
     118,   119,   120,   104,   179,   104,   104,   104,    74,    76,
      83,    84,   173,   178,   104,   129,   104,   127,   144,   145,
     146,   104,     1,   104,     1,   104,    96,   108,   105,   107,
     104,   179,   107,   185,     1,   104,     1,   104,   105,    16,
     107,   107,   107,   105,   107,    16,   107,   178,   179,   178,
     179,   178,   179,   178,   179,    26,    32,   171,   107,   179,
     179,   179,   179,   179,   176,   179,   179,   105,   133,   107,
     185,   107,   107,    30,    60,    62,    64,    66,    74,    75,
      76,    77,    81,    82,    83,    84,   167,   168,   178,   167,
     107,   178,   178,   105,   133,   107,   185,   180,   179,   179,
     179,   179,   179,   179,   179,   179,   179,   179,   179,   179,
     179,   179,   179,   179,   179,   179,   104,   104,   128,   147,
     148,   149,    19,   104,   144,     1,   104,     1,   104,     1,
     104,   179,   179,   104,   144,   107,   105,   107,   107,     1,
     104,   118,   122,   124,   120,   104,   178,   181,   182,   181,
     181,   178,   181,   144,    93,   146,   104,   144,   104,   179,
     185,   104,   104,   133,   104,   104,   107,   185,   178,   185,
     178,    32,    32,    32,    32,   178,   107,   133,   179,   171,
     171,   171,   171,   178,   178,   171,   178,   178,   185,   107,
     133,   105,   133,   147,    19,    91,   140,   149,   104,   127,
     144,   104,   104,   104,     1,   104,    18,    38,   144,    92,
     185,   104,   104,   125,    46,    47,    49,    50,    51,    53,
      56,    57,    58,    97,    98,    99,   100,   101,   102,   103,
      32,    93,   104,   144,    10,   108,   133,   107,   133,   133,
     178,   178,   178,   178,   107,   178,   178,   178,   178,    32,
      74,   168,   133,   107,   185,   107,   140,   104,   127,   104,
     147,   104,   144,    38,   179,    92,   104,   133,     1,   104,
     181,   181,   181,   181,   181,   181,   181,   181,   181,   181,
     181,   181,   181,   181,   181,   181,    74,   104,    10,   122,
     107,   104,   107,   107,    74,   107,   133,   147,   140,   144,
      92,   179,     1,   104,   104,   107,   104,   144,   181,   122,
     104,   178,   107,   140,    92,   104,     1,   104,   104,   144,
     144,   104,   104,   104,   144,   144,    92,   144,    92,    92,
     104,    92,   104,   104,   104
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_uint8 yyr1[] =
{
       0,   111,   112,   113,   113,   114,   114,   114,   114,   114,
     114,   115,   115,   116,   116,   117,   117,   118,   118,   119,
     119,   120,   120,   120,   121,   121,   121,   121,   122,   122,
     122,   123,   123,   123,   123,   123,   123,   123,   123,   123,
     123,   123,   123,   123,   123,   123,   123,   123,   123,   123,
     123,   123,   123,   123,   123,   123,   123,   123,   123,   123,
     123,   123,   123,   123,   123,   123,   123,   123,   123,   123,
     123,   123,   123,   123,   123,   123,   123,   123,   123,   123,
     124,   124,   124,   124,   124,   124,   124,   124,   124,   124,
     124,   124,   124,   124,   124,   124,   124,   124,   124,   124,
     125,   125,   125,   126,   126,   127,   127,   128,   128,   128,
     128,   128,   128,   129,   129,   129,   130,   130,   130,   130,
     130,   130,   130,   130,   130,   130,   130,   130,   130,   130,
     130,   130,   130,   130,   130,   130,   130,   130,   130,   130,
     130,   130,   130,   130,   130,   130,   130,   130,   130,   130,
     130,   131,   131,   131,   131,   131,   131,   131,   131,   132,
     132,   132,   132,   133,   133,   134,   134,   134,   134,   134,
     135,   135,   135,   135,   135,   135,   135,   135,   135,   135,
     135,   135,   135,   135,   135,   136,   136,   137,   137,   137,
     137,   137,   137,   138,   138,   138,   139,   139,   139,   139,
     140,   140,   141,   141,   141,   141,   141,   141,   141,   141,
     142,   142,   142,   143,   144,   144,   145,   145,   146,   146,
     147,   147,   148,   148,   149,   149,   150,   150,   150,   150,
     150,   150,   150,   150,   150,   150,   150,   150,   150,   150,
     150,   150,   151,   151,   152,   152,   152,   153,   153,   153,
     153,   153,   153,   153,   153,   153,   153,   153,   153,   154,
     154,   154,   155,   155,   156,   156,   156,   156,   156,   156,
     157,   157,   157,   157,   158,   159,   160,   160,   160,   161,
     161,   161,   161,   162,   162,   162,   162,   162,   162,   162,
     162,   162,   162,   162,   162,   162,   162,   162,   163,   163,
     163,   163,   164,   164,   164,   165,   165,   165,   165,   166,
     166,   166,   166,   166,   167,   167,   167,   167,   167,   168,
     169,   169,   169,   169,   169,   169,   169,   169,   169,   169,
     170,   170,   170,   170,   170,   170,   170,   170,   171,   171,
     172,   172,   173,   173,   173,   173,   173,   174,   174,   174,
     175,   175,   175,   176,   176,   176,   176,   176,   177,   177,
     178,   178,   179,   179,   179,   179,   179,   179,   179,   179,
     179,   179,   179,   179,   179,   179,   179,   179,   179,   179,
     179,   180,   180,   180,   180,   180,   180,   180,   180,   180,
     180,   180,   180,   180,   180,   180,   180,   180,   180,   180,
     181,   181,   181,   181,   181,   181,   181,   181,   181,   181,
     181,   181,   181,   181,   181,   181,   181,   181,   182,   182,
     183,   184,   184,   185,   185
};

/* YYR2[RULE-NUM] -- Number of symbols on the right-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr2[] =
{
       0,     2,     1,     1,     2,     1,     1,     1,     1,     1,
       3,     5,     6,     4,     5,     5,     6,     0,     1,     1,
       2,     1,     1,     3,     8,     9,     5,     6,     0,     1,
       3,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       0,     1,     2,     1,     3,     1,     2,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     3,     4,     3,     4,
       3,     4,     3,     4,     3,     4,     3,     4,     3,     4,
       5,     3,     4,     3,     4,     2,     3,     2,     3,     3,
       4,     3,     3,     3,     4,     3,     4,     3,     5,     7,
       2,     0,     2,     2,     2,     4,     6,     5,     7,     3,
       2,     3,     2,     0,     1,     2,     2,     5,     4,     3,
       5,     6,     5,     6,     5,     6,     5,     6,     4,     5,
       5,     4,     5,     4,     5,     1,     1,     3,     4,     3,
       4,     3,     4,     4,     6,     7,     6,     8,     7,     9,
       0,     2,     7,     8,    11,    12,    12,    13,     9,    10,
       4,     6,     7,     2,     0,     1,     1,     2,     1,     1,
       0,     1,     1,     2,     1,     1,     1,     1,     1,     1,
       2,     1,     1,     1,     6,     8,     3,     1,     1,     1,
       1,     1,     3,     5,     2,     4,     6,     1,     1,     1,
       1,     1,     4,     4,     7,     4,     4,     4,     4,     2,
       3,     2,     3,     5,     3,     4,     7,     1,     4,     6,
       2,     3,     2,     3,     3,     1,     1,     1,     1,     1,
       1,     1,     2,     2,     5,     2,     5,     2,     2,     4,
       6,     4,     6,     4,     6,     4,     6,     5,     1,     1,
       1,     1,     2,     2,     1,     1,     2,     4,     6,     2,
       4,     4,     1,     1,     1,     1,     5,     2,     2,     2,
       3,     3,     3,     3,     3,     3,     3,     3,     3,     3,
       6,     6,     6,     6,     6,     4,     4,     4,     1,     1,
       2,     4,     1,     2,     5,     2,     2,     3,     3,     3,
       1,     3,     3,     3,     3,     3,     3,     3,     2,     2,
       1,     1,     1,     1,     3,     3,     3,     3,     3,     3,
       3,     3,     3,     3,     3,     3,     3,     3,     3,     3,
       3,     1,     1,     3,     3,     3,     3,     3,     3,     3,
       3,     3,     3,     3,     3,     3,     3,     3,     3,     3,
       1,     1,     3,     3,     3,     3,     3,     3,     3,     3,
       3,     3,     3,     3,     3,     3,     3,     3,     4,     4,
       2,     0,     1,     1,     3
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




/* The kind of the lookahead of this context.  */
static yysymbol_kind_t
yypcontext_token (const yypcontext_t *yyctx) YY_ATTRIBUTE_UNUSED;

static yysymbol_kind_t
yypcontext_token (const yypcontext_t *yyctx)
{
  return yyctx->yytoken;
}



/* User defined function to report a syntax error.  */
static int
yyreport_syntax_error (const yypcontext_t *yyctx);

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
    case YYSYMBOL_tVARID: /* tVARID  */
#line 236 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 2945 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_tSTRING: /* tSTRING  */
#line 236 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 2951 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_tSYMBOL: /* tSYMBOL  */
#line 236 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 2957 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_tDOTID: /* tDOTID  */
#line 236 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 2963 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_tENDCLAUSE: /* tENDCLAUSE  */
#line 236 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 2969 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_script: /* script  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2975 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_scriptpart: /* scriptpart  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2981 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_macro: /* macro  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2987 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_factory: /* factory  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2993 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_method: /* method  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2999 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_methodlistline: /* methodlistline  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3005 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_handler: /* handler  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3011 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_CMDID: /* CMDID  */
#line 236 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 3017 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_ID: /* ID  */
#line 236 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 3023 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_stmt: /* stmt  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3029 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_stmt_insideif: /* stmt_insideif  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3035 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_stmtoneliner: /* stmtoneliner  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3041 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_proc: /* proc  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3047 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_asgn: /* asgn  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3053 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_definevars: /* definevars  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3059 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_ifstmt: /* ifstmt  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3065 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_ifelsestmt: /* ifelsestmt  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3071 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_loop: /* loop  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3077 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_tell: /* tell  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3083 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_when: /* when  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3089 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_stmtlistline: /* stmtlistline  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3095 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_stmtlistline_insideif: /* stmtlistline_insideif  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3101 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_simpleexpr_nounarymath: /* simpleexpr_nounarymath  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3107 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_call: /* call  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3113 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_dotted: /* dotted  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3119 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_dotobj: /* dotobj  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3125 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_index: /* index  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3131 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_stmtdotobj: /* stmtdotobj  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3137 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_stmtindex: /* stmtindex  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3143 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_parenobj: /* parenobj  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3149 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_var: /* var  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3155 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_varorchunk: /* varorchunk  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3161 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_varorthe: /* varorthe  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3167 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_chunk: /* chunk  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3173 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_object: /* object  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3179 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_the: /* the  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3185 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_theobj: /* theobj  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3191 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_menu: /* menu  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3197 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_thedatetime: /* thedatetime  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3203 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_thenumberof: /* thenumberof  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3209 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_writablethe: /* writablethe  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3215 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_writabletheobj: /* writabletheobj  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3221 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_list: /* list  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3227 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_proppair: /* proppair  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3233 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_unarymath: /* unarymath  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3239 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_simpleexpr: /* simpleexpr  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3245 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_expr: /* expr  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3251 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_expr_nounarymath: /* expr_nounarymath  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3257 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_expr_noeq: /* expr_noeq  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3263 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_sprite: /* sprite  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3269 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_spriteref: /* spriteref  */
#line 237 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3275 "engines/director/lingo/lingo-gr.cpp"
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
  case 2: /* script: scriptpartlist  */
#line 243 "engines/director/lingo/lingo-gr.y"
                                                        { g_lingo->_compiler->_assemblyAST = Common::SharedPtr<Node>(new ScriptNode((yyvsp[0].nodelist))); (yyval.node) = nullptr; }
#line 3545 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 3: /* scriptpartlist: scriptpart  */
#line 245 "engines/director/lingo/lingo-gr.y"
                                                                {
		NodeList *list = new NodeList;
		if ((yyvsp[0].node)) {
			list->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = list; }
#line 3556 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 4: /* scriptpartlist: scriptpartlist scriptpart  */
#line 251 "engines/director/lingo/lingo-gr.y"
                                                        {
		if ((yyvsp[0].node)) {
			(yyvsp[-1].nodelist)->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = (yyvsp[-1].nodelist); }
#line 3566 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 5: /* scriptpart: '\n'  */
#line 258 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = nullptr; }
#line 3572 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 10: /* scriptpart: tENDCLAUSE endargdef '\n'  */
#line 263 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = nullptr; delete (yyvsp[-2].s); }
#line 3578 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 11: /* macro: tMACRO ID idlist '\n' stmtlist  */
#line 292 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new HandlerNode((yyvsp[-3].s), (yyvsp[-2].idlist), (yyvsp[0].nodelist)); }
#line 3584 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 12: /* macro: tMACRO ID idlist error '\n' stmtlist  */
#line 293 "engines/director/lingo/lingo-gr.y"
                                                { TRIM_GARBAGE((yyval.node), new HandlerNode((yyvsp[-4].s), (yyvsp[-3].idlist), (yyvsp[0].nodelist))); }
#line 3590 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 13: /* factory: tFACTORY ID '\n' methodlist  */
#line 298 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new FactoryNode((yyvsp[-2].s), (yyvsp[0].nodelist)); }
#line 3596 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 14: /* factory: tFACTORY ID error '\n' methodlist  */
#line 299 "engines/director/lingo/lingo-gr.y"
                                                { TRIM_GARBAGE((yyval.node), new FactoryNode((yyvsp[-3].s), (yyvsp[0].nodelist))); }
#line 3602 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 15: /* method: tMETHOD ID idlist '\n' stmtlist  */
#line 302 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new HandlerNode((yyvsp[-3].s), (yyvsp[-2].idlist), (yyvsp[0].nodelist)); }
#line 3608 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 16: /* method: tMETHOD ID idlist error '\n' stmtlist  */
#line 303 "engines/director/lingo/lingo-gr.y"
                                                        { TRIM_GARBAGE((yyval.node), new HandlerNode((yyvsp[-4].s), (yyvsp[-3].idlist), (yyvsp[0].nodelist))); }
#line 3614 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 17: /* methodlist: %empty  */
#line 306 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.nodelist) = new NodeList; }
#line 3620 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 19: /* nonemptymethodlist: methodlistline  */
#line 310 "engines/director/lingo/lingo-gr.y"
                                                                {
		NodeList *list = new NodeList;
		if ((yyvsp[0].node)) {
			list->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = list; }
#line 3631 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 20: /* nonemptymethodlist: nonemptymethodlist methodlistline  */
#line 316 "engines/director/lingo/lingo-gr.y"
                                                        {
		if ((yyvsp[0].node)) {
			(yyvsp[-1].nodelist)->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = (yyvsp[-1].nodelist); }
#line 3641 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 21: /* methodlistline: '\n'  */
#line 323 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = nullptr; }
#line 3647 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 23: /* methodlistline: tENDCLAUSE endargdef '\n'  */
#line 325 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = nullptr; delete (yyvsp[-2].s); }
#line 3653 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 24: /* handler: tON ID idlist '\n' stmtlist tENDCLAUSE endargdef '\n'  */
#line 330 "engines/director/lingo/lingo-gr.y"
                                                               {	// D3
		(yyval.node) = new HandlerNode((yyvsp[-6].s), (yyvsp[-5].idlist), (yyvsp[-3].nodelist));
		checkEnd((yyvsp[-2].s), (yyvsp[-6].s), false);
		delete (yyvsp[-2].s); }
#line 3662 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 25: /* handler: tON ID idlist error '\n' stmtlist tENDCLAUSE endargdef '\n'  */
#line 334 "engines/director/lingo/lingo-gr.y"
                                                                      {	// D3
		TRIM_GARBAGE((yyval.node), new HandlerNode((yyvsp[-7].s), (yyvsp[-6].idlist), (yyvsp[-3].nodelist)));
		checkEnd((yyvsp[-2].s), (yyvsp[-7].s), false);
		delete (yyvsp[-2].s); }
#line 3671 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 26: /* handler: tON ID idlist '\n' stmtlist  */
#line 338 "engines/director/lingo/lingo-gr.y"
                                      {	// D4. No 'end' clause
		(yyval.node) = new HandlerNode((yyvsp[-3].s), (yyvsp[-2].idlist), (yyvsp[0].nodelist)); }
#line 3678 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 27: /* handler: tON ID idlist error '\n' stmtlist  */
#line 340 "engines/director/lingo/lingo-gr.y"
                                            {	// D4. No 'end' clause
		TRIM_GARBAGE((yyval.node), new HandlerNode((yyvsp[-4].s), (yyvsp[-3].idlist), (yyvsp[0].nodelist))); }
#line 3685 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 29: /* endargdef: ID  */
#line 345 "engines/director/lingo/lingo-gr.y"
                                                        { delete (yyvsp[0].s); }
#line 3691 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 30: /* endargdef: endargdef ',' ID  */
#line 346 "engines/director/lingo/lingo-gr.y"
                                                { delete (yyvsp[0].s); }
#line 3697 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 32: /* CMDID: tABBREVIATED  */
#line 354 "engines/director/lingo/lingo-gr.y"
                        { (yyval.s) = new Common::String("abbreviated"); }
#line 3703 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 33: /* CMDID: tABBREV  */
#line 355 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("abbrev"); }
#line 3709 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 34: /* CMDID: tABBR  */
#line 356 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("abbr"); }
#line 3715 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 35: /* CMDID: tAFTER  */
#line 357 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("after"); }
#line 3721 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 36: /* CMDID: tBEFORE  */
#line 358 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("before"); }
#line 3727 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 37: /* CMDID: tCAST  */
#line 359 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("cast"); }
#line 3733 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 38: /* CMDID: tCASTLIB  */
#line 360 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("castLib"); }
#line 3739 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 39: /* CMDID: tCHAR  */
#line 361 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("char"); }
#line 3745 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 40: /* CMDID: tCHARS  */
#line 362 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("chars"); }
#line 3751 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 41: /* CMDID: tDATE  */
#line 363 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("date"); }
#line 3757 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 42: /* CMDID: tDELETE  */
#line 364 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("delete"); }
#line 3763 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 43: /* CMDID: tDOWN  */
#line 365 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("down"); }
#line 3769 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 44: /* CMDID: tFIELD  */
#line 366 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("field"); }
#line 3775 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 45: /* CMDID: tFRAME  */
#line 367 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("frame"); }
#line 3781 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 46: /* CMDID: tHILITE  */
#line 368 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("hilite"); }
#line 3787 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 47: /* CMDID: tIN  */
#line 369 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("in"); }
#line 3793 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 48: /* CMDID: tINTERSECTS  */
#line 370 "engines/director/lingo/lingo-gr.y"
                        { (yyval.s) = new Common::String("intersects"); }
#line 3799 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 49: /* CMDID: tINTO  */
#line 371 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("into"); }
#line 3805 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 50: /* CMDID: tITEM  */
#line 372 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("item"); }
#line 3811 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 51: /* CMDID: tITEMS  */
#line 373 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("items"); }
#line 3817 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 52: /* CMDID: tLAST  */
#line 374 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("last"); }
#line 3823 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 53: /* CMDID: tLINE  */
#line 375 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("line"); }
#line 3829 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 54: /* CMDID: tLINES  */
#line 376 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("lines"); }
#line 3835 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 55: /* CMDID: tLONG  */
#line 377 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("long"); }
#line 3841 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 56: /* CMDID: tMEMBER  */
#line 378 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("member"); }
#line 3847 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 57: /* CMDID: tMENU  */
#line 379 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("menu"); }
#line 3853 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 58: /* CMDID: tMENUITEM  */
#line 380 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("menuItem"); }
#line 3859 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 59: /* CMDID: tMENUITEMS  */
#line 381 "engines/director/lingo/lingo-gr.y"
                        { (yyval.s) = new Common::String("menuItems"); }
#line 3865 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 60: /* CMDID: tMOVIE  */
#line 382 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("movie"); }
#line 3871 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 61: /* CMDID: tNEXT  */
#line 383 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("next"); }
#line 3877 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 62: /* CMDID: tNUMBER  */
#line 384 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("number"); }
#line 3883 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 63: /* CMDID: tOF  */
#line 385 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("of"); }
#line 3889 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 64: /* CMDID: tPREVIOUS  */
#line 386 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("previous"); }
#line 3895 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 65: /* CMDID: tREPEAT  */
#line 387 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("repeat"); }
#line 3901 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 66: /* CMDID: tSCRIPT  */
#line 388 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("script"); }
#line 3907 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 67: /* CMDID: tASSERTERROR  */
#line 389 "engines/director/lingo/lingo-gr.y"
                        { (yyval.s) = new Common::String("scummvmAssertError"); }
#line 3913 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 68: /* CMDID: tSHORT  */
#line 390 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("short"); }
#line 3919 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 69: /* CMDID: tSOUND  */
#line 391 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("sound"); }
#line 3925 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 70: /* CMDID: tSPRITE  */
#line 392 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("sprite"); }
#line 3931 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 71: /* CMDID: tTHE  */
#line 393 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("the"); }
#line 3937 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 72: /* CMDID: tTIME  */
#line 394 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("time"); }
#line 3943 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 73: /* CMDID: tTO  */
#line 395 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("to"); }
#line 3949 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 74: /* CMDID: tWHILE  */
#line 396 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("while"); }
#line 3955 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 75: /* CMDID: tWINDOW  */
#line 397 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("window"); }
#line 3961 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 76: /* CMDID: tWITH  */
#line 398 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("with"); }
#line 3967 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 77: /* CMDID: tWITHIN  */
#line 399 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("within"); }
#line 3973 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 78: /* CMDID: tWORD  */
#line 400 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("word"); }
#line 3979 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 79: /* CMDID: tWORDS  */
#line 401 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("words"); }
#line 3985 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 81: /* ID: tELSE  */
#line 405 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("else"); }
#line 3991 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 82: /* ID: tENDCLAUSE  */
#line 406 "engines/director/lingo/lingo-gr.y"
                        { (yyval.s) = new Common::String("end"); delete (yyvsp[0].s); }
#line 3997 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 83: /* ID: tEXIT  */
#line 407 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("exit"); }
#line 4003 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 84: /* ID: tFACTORY  */
#line 408 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("factory"); }
#line 4009 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 85: /* ID: tGLOBAL  */
#line 409 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("global"); }
#line 4015 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 86: /* ID: tGO  */
#line 410 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("go"); }
#line 4021 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 87: /* ID: tIF  */
#line 411 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("if"); }
#line 4027 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 88: /* ID: tINSTANCE  */
#line 412 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("instance"); }
#line 4033 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 89: /* ID: tMACRO  */
#line 413 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("macro"); }
#line 4039 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 90: /* ID: tMETHOD  */
#line 414 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("method"); }
#line 4045 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 91: /* ID: tON  */
#line 415 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("on"); }
#line 4051 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 92: /* ID: tOPEN  */
#line 416 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("open"); }
#line 4057 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 93: /* ID: tPLAY  */
#line 417 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("play"); }
#line 4063 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 94: /* ID: tPROPERTY  */
#line 418 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("property"); }
#line 4069 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 95: /* ID: tPUT  */
#line 419 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("put"); }
#line 4075 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 96: /* ID: tRETURN  */
#line 420 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("return"); }
#line 4081 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 97: /* ID: tSET  */
#line 421 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("set"); }
#line 4087 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 98: /* ID: tTELL  */
#line 422 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("tell"); }
#line 4093 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 99: /* ID: tTHEN  */
#line 423 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("then"); }
#line 4099 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 100: /* idlist: %empty  */
#line 426 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.idlist) = new IDList; }
#line 4105 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 103: /* nonemptyidlist: ID  */
#line 431 "engines/director/lingo/lingo-gr.y"
                                                                {
		Common::Array<Common::String *> *list = new IDList;
		list->push_back((yyvsp[0].s));
		(yyval.idlist) = list; }
#line 4114 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 104: /* nonemptyidlist: nonemptyidlist ',' ID  */
#line 435 "engines/director/lingo/lingo-gr.y"
                                                        {
		(yyvsp[-2].idlist)->push_back((yyvsp[0].s));
		(yyval.idlist) = (yyvsp[-2].idlist); }
#line 4122 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 106: /* stmt: tENDIF '\n'  */
#line 446 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = nullptr; }
#line 4128 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 116: /* proc: CMDID cmdargs '\n'  */
#line 462 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new CmdNode((yyvsp[-2].s), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 4134 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 117: /* proc: CMDID cmdargs error '\n'  */
#line 463 "engines/director/lingo/lingo-gr.y"
                                                        { TRIM_GARBAGE((yyval.node), new CmdNode((yyvsp[-3].s), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 4140 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 118: /* proc: tPUT cmdargs '\n'  */
#line 464 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new CmdNode(new Common::String("put"), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 4146 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 119: /* proc: tPUT cmdargs error '\n'  */
#line 465 "engines/director/lingo/lingo-gr.y"
                                                                        { TRIM_GARBAGE((yyval.node), new CmdNode(new Common::String("put"), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 4152 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 120: /* proc: tGO cmdargs '\n'  */
#line 466 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new CmdNode(new Common::String("go"), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 4158 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 121: /* proc: tGO cmdargs error '\n'  */
#line 467 "engines/director/lingo/lingo-gr.y"
                                                                        { TRIM_GARBAGE((yyval.node), new CmdNode(new Common::String("go"), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 4164 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 122: /* proc: tGO frameargs '\n'  */
#line 468 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new CmdNode(new Common::String("go"), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 4170 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 123: /* proc: tGO frameargs error '\n'  */
#line 469 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new CmdNode(new Common::String("go"), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 4176 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 124: /* proc: tPLAY cmdargs '\n'  */
#line 470 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new CmdNode(new Common::String("play"), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 4182 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 125: /* proc: tPLAY cmdargs error '\n'  */
#line 471 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new CmdNode(new Common::String("play"), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 4188 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 126: /* proc: tPLAY frameargs '\n'  */
#line 472 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new CmdNode(new Common::String("play"), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 4194 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 127: /* proc: tPLAY frameargs error '\n'  */
#line 473 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new CmdNode(new Common::String("play"), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 4200 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 128: /* proc: tOPEN cmdargs '\n'  */
#line 474 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new CmdNode(new Common::String("open"), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 4206 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 129: /* proc: tOPEN cmdargs error '\n'  */
#line 475 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new CmdNode(new Common::String("open"), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 4212 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 130: /* proc: tOPEN expr tWITH expr '\n'  */
#line 476 "engines/director/lingo/lingo-gr.y"
                                                 {
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back((yyvsp[-1].node));
		(yyval.node) = new CmdNode(new Common::String("open"), args, g_lingo->_compiler->_linenumber - 1); }
#line 4222 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 131: /* proc: tNEXT tREPEAT '\n'  */
#line 481 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new NextRepeatNode(); }
#line 4228 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 132: /* proc: tNEXT tREPEAT error '\n'  */
#line 482 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new NextRepeatNode()); }
#line 4234 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 133: /* proc: tEXIT tREPEAT '\n'  */
#line 483 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new ExitRepeatNode(); }
#line 4240 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 134: /* proc: tEXIT tREPEAT error '\n'  */
#line 484 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new ExitRepeatNode()); }
#line 4246 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 135: /* proc: tEXIT '\n'  */
#line 485 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new ExitNode(); }
#line 4252 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 136: /* proc: tEXIT error '\n'  */
#line 486 "engines/director/lingo/lingo-gr.y"
                                                                        { TRIM_GARBAGE((yyval.node), new ExitNode()); }
#line 4258 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 137: /* proc: tRETURN '\n'  */
#line 487 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new ReturnNode(nullptr); }
#line 4264 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 138: /* proc: tRETURN error '\n'  */
#line 488 "engines/director/lingo/lingo-gr.y"
                                                                        { TRIM_GARBAGE((yyval.node), new ReturnNode(nullptr)); }
#line 4270 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 139: /* proc: tRETURN expr '\n'  */
#line 489 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new ReturnNode((yyvsp[-1].node)); }
#line 4276 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 140: /* proc: tRETURN expr error '\n'  */
#line 490 "engines/director/lingo/lingo-gr.y"
                                                                        { TRIM_GARBAGE((yyval.node), new ReturnNode((yyvsp[-2].node))); }
#line 4282 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 141: /* proc: tDELETE index '\n'  */
#line 491 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new DeleteNode((yyvsp[-1].node)); }
#line 4288 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 142: /* proc: tHILITE index '\n'  */
#line 492 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new HiliteNode((yyvsp[-1].node)); }
#line 4294 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 143: /* proc: tDELETE chunk '\n'  */
#line 493 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new DeleteNode((yyvsp[-1].node)); }
#line 4300 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 144: /* proc: tDELETE chunk error '\n'  */
#line 494 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new DeleteNode((yyvsp[-2].node))); }
#line 4306 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 145: /* proc: tHILITE chunk '\n'  */
#line 495 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new HiliteNode((yyvsp[-1].node)); }
#line 4312 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 146: /* proc: tHILITE chunk error '\n'  */
#line 496 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new HiliteNode((yyvsp[-2].node))); }
#line 4318 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 147: /* proc: stmtdotobj tDOTID '\n'  */
#line 497 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new DotNode((yyvsp[-2].node), (yyvsp[-1].s), new NodeList, true); }
#line 4324 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 148: /* proc: stmtdotobj tDOTID '(' ')' '\n'  */
#line 498 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new DotNode((yyvsp[-4].node), (yyvsp[-3].s), new NodeList, true); }
#line 4330 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 149: /* proc: stmtdotobj tDOTID '(' nonemptyexprlist trailingcomma ')' '\n'  */
#line 499 "engines/director/lingo/lingo-gr.y"
                                                                                { (yyval.node) = new DotNode((yyvsp[-6].node), (yyvsp[-5].s), (yyvsp[-3].nodelist), true); }
#line 4336 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 150: /* proc: tASSERTERROR stmtoneliner  */
#line 500 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new AssertErrorNode((yyvsp[0].node)); }
#line 4342 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 151: /* cmdargs: %empty  */
#line 503 "engines/director/lingo/lingo-gr.y"
                                                                                        {
		// This matches `cmd`
		(yyval.nodelist) = new NodeList; }
#line 4350 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 152: /* cmdargs: expr trailingcomma  */
#line 506 "engines/director/lingo/lingo-gr.y"
                                                                                        {
		// This matches `cmd arg` and `cmd(arg)`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-1].node));
		(yyval.nodelist) = args; }
#line 4360 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 154: /* cmdargs: '(' ')'  */
#line 513 "engines/director/lingo/lingo-gr.y"
                                                                        {
		// This matches `cmd()`
		(yyval.nodelist) = new NodeList; }
#line 4368 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 155: /* cmdargs: '(' expr ',' ')'  */
#line 516 "engines/director/lingo/lingo-gr.y"
                           {
		// This matches `cmd(arg,)`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-2].node));
		(yyval.nodelist) = args; }
#line 4378 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 156: /* cmdargs: '(' expr ',' nonemptyexprlist trailingcomma ')'  */
#line 521 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `cmd(arg, ...)`
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-4].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 4387 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 157: /* cmdargs: '(' var expr_nounarymath trailingcomma ')'  */
#line 525 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `obj(method arg)`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back((yyvsp[-2].node));
		(yyval.nodelist) = args; }
#line 4398 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 158: /* cmdargs: '(' var expr_nounarymath ',' nonemptyexprlist trailingcomma ')'  */
#line 531 "engines/director/lingo/lingo-gr.y"
                                                                                        {
		// This matches `obj(method arg, ...)`
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-4].node));
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-5].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 4408 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 159: /* cmdarglist: expr ',' expr  */
#line 541 "engines/director/lingo/lingo-gr.y"
                                                {
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-2].node));
		args->push_back((yyvsp[0].node));
		(yyval.nodelist) = args; }
#line 4418 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 160: /* cmdarglist: expr expr_nounarymath  */
#line 546 "engines/director/lingo/lingo-gr.y"
                                                        {
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-1].node));
		args->push_back((yyvsp[0].node));
		(yyval.nodelist) = args; }
#line 4428 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 161: /* cmdarglist: cmdarglist ',' expr  */
#line 551 "engines/director/lingo/lingo-gr.y"
                                                        {
		(yyvsp[-2].nodelist)->push_back((yyvsp[0].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 4436 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 162: /* cmdarglist: cmdarglist expr_nounarymath  */
#line 554 "engines/director/lingo/lingo-gr.y"
                                                        {
		(yyvsp[-1].nodelist)->push_back((yyvsp[0].node));
		(yyval.nodelist) = (yyvsp[-1].nodelist); }
#line 4444 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 165: /* frameargs: tFRAME expr  */
#line 565 "engines/director/lingo/lingo-gr.y"
                                                                        {
		// This matches `play frame arg`
		NodeList *args = new NodeList;
		args->push_back(new FrameNode((yyvsp[0].node)));
		(yyval.nodelist) = args; }
#line 4454 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 166: /* frameargs: tMOVIE expr  */
#line 570 "engines/director/lingo/lingo-gr.y"
                                                                                {
		// This matches `play movie arg`
		NodeList *args = new NodeList;
		args->push_back(new IntNode(1));
		args->push_back(new MovieNode((yyvsp[0].node)));
		(yyval.nodelist) = args; }
#line 4465 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 167: /* frameargs: tFRAME expr tOF tMOVIE expr  */
#line 576 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `play frame arg of movie arg`
		NodeList *args = new NodeList;
		args->push_back(new FrameNode((yyvsp[-3].node)));
		args->push_back(new MovieNode((yyvsp[0].node)));
		(yyval.nodelist) = args; }
#line 4476 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 168: /* frameargs: expr tOF tMOVIE expr  */
#line 582 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `play arg of movie arg` (weird but valid)
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back(new MovieNode((yyvsp[0].node)));
		(yyval.nodelist) = args; }
#line 4487 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 169: /* frameargs: tFRAME expr expr_nounarymath  */
#line 588 "engines/director/lingo/lingo-gr.y"
                                                        {
		// This matches `play frame arg arg` (also weird but valid)
		NodeList *args = new NodeList;
		args->push_back(new FrameNode((yyvsp[-1].node)));
		args->push_back((yyvsp[0].node));
		(yyval.nodelist) = args; }
#line 4498 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 170: /* asgn: tPUT expr tINTO varorchunk '\n'  */
#line 596 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new PutIntoNode((yyvsp[-3].node), (yyvsp[-1].node)); }
#line 4504 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 171: /* asgn: tPUT expr tINTO varorchunk error '\n'  */
#line 597 "engines/director/lingo/lingo-gr.y"
                                                { TRIM_GARBAGE((yyval.node), new PutIntoNode((yyvsp[-4].node), (yyvsp[-2].node))); }
#line 4510 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 172: /* asgn: tPUT expr tAFTER varorchunk '\n'  */
#line 598 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PutAfterNode((yyvsp[-3].node), (yyvsp[-1].node)); }
#line 4516 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 173: /* asgn: tPUT expr tAFTER varorchunk error '\n'  */
#line 599 "engines/director/lingo/lingo-gr.y"
                                                        { TRIM_GARBAGE((yyval.node), new PutAfterNode((yyvsp[-4].node), (yyvsp[-2].node))); }
#line 4522 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 174: /* asgn: tPUT expr tBEFORE varorchunk '\n'  */
#line 600 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PutBeforeNode((yyvsp[-3].node), (yyvsp[-1].node)); }
#line 4528 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 175: /* asgn: tPUT expr tBEFORE varorchunk error '\n'  */
#line 601 "engines/director/lingo/lingo-gr.y"
                                                        { TRIM_GARBAGE((yyval.node), new PutBeforeNode((yyvsp[-4].node), (yyvsp[-2].node))); }
#line 4534 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 176: /* asgn: tSET varorthe to expr '\n'  */
#line 602 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new SetNode((yyvsp[-3].node), (yyvsp[-1].node)); }
#line 4540 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 177: /* asgn: tSET varorthe to expr error '\n'  */
#line 603 "engines/director/lingo/lingo-gr.y"
                                                { TRIM_GARBAGE((yyval.node), new SetNode((yyvsp[-4].node), (yyvsp[-2].node))); }
#line 4546 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 178: /* asgn: CMDID tEQ expr '\n'  */
#line 606 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SetNode(new VarNode((yyvsp[-3].s)), (yyvsp[-1].node)); }
#line 4552 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 179: /* asgn: CMDID tEQ expr error '\n'  */
#line 607 "engines/director/lingo/lingo-gr.y"
                                                        { TRIM_GARBAGE((yyval.node), new SetNode(new VarNode((yyvsp[-4].s)), (yyvsp[-2].node))); }
#line 4558 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 180: /* asgn: stmtdotobj tDOTID tEQ expr '\n'  */
#line 608 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new SetNode(new DotNode((yyvsp[-4].node), (yyvsp[-3].s), nullptr), (yyvsp[-1].node)); }
#line 4564 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 181: /* asgn: stmtindex tEQ expr '\n'  */
#line 609 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SetNode((yyvsp[-3].node), (yyvsp[-1].node)); }
#line 4570 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 182: /* asgn: stmtindex tEQ expr error '\n'  */
#line 610 "engines/director/lingo/lingo-gr.y"
                                                { TRIM_GARBAGE((yyval.node), new SetNode((yyvsp[-4].node), (yyvsp[-2].node))); }
#line 4576 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 183: /* asgn: writablethe tEQ expr '\n'  */
#line 611 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SetNode((yyvsp[-3].node), (yyvsp[-1].node)); }
#line 4582 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 184: /* asgn: writablethe tEQ expr error '\n'  */
#line 612 "engines/director/lingo/lingo-gr.y"
                                                { TRIM_GARBAGE((yyval.node), new SetNode((yyvsp[-4].node), (yyvsp[-2].node))); }
#line 4588 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 187: /* definevars: tGLOBAL idlist '\n'  */
#line 617 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new GlobalNode((yyvsp[-1].idlist)); }
#line 4594 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 188: /* definevars: tGLOBAL idlist error '\n'  */
#line 618 "engines/director/lingo/lingo-gr.y"
                                                        { TRIM_GARBAGE((yyval.node), new GlobalNode((yyvsp[-2].idlist))); }
#line 4600 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 189: /* definevars: tPROPERTY idlist '\n'  */
#line 619 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new PropertyNode((yyvsp[-1].idlist)); }
#line 4606 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 190: /* definevars: tPROPERTY idlist error '\n'  */
#line 620 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new PropertyNode((yyvsp[-2].idlist))); }
#line 4612 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 191: /* definevars: tINSTANCE idlist '\n'  */
#line 621 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new InstanceNode((yyvsp[-1].idlist)); }
#line 4618 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 192: /* definevars: tINSTANCE idlist error '\n'  */
#line 622 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new InstanceNode((yyvsp[-2].idlist))); }
#line 4624 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 193: /* ifstmt: tIF expr tTHEN stmt  */
#line 625 "engines/director/lingo/lingo-gr.y"
                            {
		NodeList *stmtlist = new NodeList;
		stmtlist->push_back((yyvsp[0].node));
		(yyval.node) = new IfStmtNode((yyvsp[-2].node), stmtlist); }
#line 4633 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 194: /* ifstmt: tIF expr tTHEN '\n' stmtlist_insideif endif  */
#line 629 "engines/director/lingo/lingo-gr.y"
                                                      {
		(yyval.node) = new IfStmtNode((yyvsp[-4].node), (yyvsp[-1].nodelist)); }
#line 4640 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 195: /* ifstmt: tIF expr tTHEN error '\n' stmtlist_insideif endif  */
#line 631 "engines/director/lingo/lingo-gr.y"
                                                            {
		TRIM_GARBAGE((yyval.node), new IfStmtNode((yyvsp[-5].node), (yyvsp[-1].nodelist))); }
#line 4647 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 196: /* ifelsestmt: tIF expr tTHEN stmt tELSE stmt  */
#line 635 "engines/director/lingo/lingo-gr.y"
                                                         {
		NodeList *stmtlist1 = new NodeList;
		stmtlist1->push_back((yyvsp[-2].node));
		NodeList *stmtlist2 = new NodeList;
		stmtlist2->push_back((yyvsp[0].node));
		(yyval.node) = new IfElseStmtNode((yyvsp[-4].node), stmtlist1, stmtlist2); }
#line 4658 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 197: /* ifelsestmt: tIF expr tTHEN stmt tELSE '\n' stmtlist_insideif endif  */
#line 641 "engines/director/lingo/lingo-gr.y"
                                                                                   {
		NodeList *stmtlist1 = new NodeList;
		stmtlist1->push_back((yyvsp[-4].node));
		(yyval.node) = new IfElseStmtNode((yyvsp[-6].node), stmtlist1, (yyvsp[-1].nodelist)); }
#line 4667 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 198: /* ifelsestmt: tIF expr tTHEN '\n' stmtlist_insideif tELSE stmt  */
#line 645 "engines/director/lingo/lingo-gr.y"
                                                                             {
		NodeList *stmtlist2 = new NodeList;
		stmtlist2->push_back((yyvsp[0].node));
		(yyval.node) = new IfElseStmtNode((yyvsp[-5].node), (yyvsp[-2].nodelist), stmtlist2); }
#line 4676 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 199: /* ifelsestmt: tIF expr tTHEN '\n' stmtlist_insideif tELSE '\n' stmtlist_insideif endif  */
#line 649 "engines/director/lingo/lingo-gr.y"
                                                                                                         {
		(yyval.node) = new IfElseStmtNode((yyvsp[-7].node), (yyvsp[-4].nodelist), (yyvsp[-1].nodelist)); }
#line 4683 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 200: /* endif: %empty  */
#line 653 "engines/director/lingo/lingo-gr.y"
                        {
		LingoCompiler *compiler = g_lingo->_compiler;
		warning("LingoCompiler::parse: no end if at line %d col %d in %s id: %d",
			compiler->_linenumber, compiler->_colnumber, scriptType2str(compiler->_assemblyContext->_scriptType),
			compiler->_assemblyContext->_id);

		}
#line 4695 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 202: /* loop: tREPEAT tWHILE expr '\n' stmtlist tENDREPEAT '\n'  */
#line 662 "engines/director/lingo/lingo-gr.y"
                                                        {
		(yyval.node) = new RepeatWhileNode((yyvsp[-4].node), (yyvsp[-2].nodelist)); }
#line 4702 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 203: /* loop: tREPEAT tWHILE expr error '\n' stmtlist tENDREPEAT '\n'  */
#line 664 "engines/director/lingo/lingo-gr.y"
                                                                  {
		TRIM_GARBAGE((yyval.node), new RepeatWhileNode((yyvsp[-5].node), (yyvsp[-2].nodelist))); }
#line 4709 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 204: /* loop: tREPEAT tWITH ID tEQ expr tTO expr '\n' stmtlist tENDREPEAT '\n'  */
#line 666 "engines/director/lingo/lingo-gr.y"
                                                                                       {
		(yyval.node) = new RepeatWithToNode((yyvsp[-8].s), (yyvsp[-6].node), false, (yyvsp[-4].node), (yyvsp[-2].nodelist)); }
#line 4716 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 205: /* loop: tREPEAT tWITH ID tEQ expr tTO expr error '\n' stmtlist tENDREPEAT '\n'  */
#line 668 "engines/director/lingo/lingo-gr.y"
                                                                                             {
		TRIM_GARBAGE((yyval.node), new RepeatWithToNode((yyvsp[-9].s), (yyvsp[-7].node), false, (yyvsp[-5].node), (yyvsp[-2].nodelist))); }
#line 4723 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 206: /* loop: tREPEAT tWITH ID tEQ expr tDOWN tTO expr '\n' stmtlist tENDREPEAT '\n'  */
#line 670 "engines/director/lingo/lingo-gr.y"
                                                                                             {
		(yyval.node) = new RepeatWithToNode((yyvsp[-9].s), (yyvsp[-7].node), true, (yyvsp[-4].node), (yyvsp[-2].nodelist)); }
#line 4730 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 207: /* loop: tREPEAT tWITH ID tEQ expr tDOWN tTO expr error '\n' stmtlist tENDREPEAT '\n'  */
#line 672 "engines/director/lingo/lingo-gr.y"
                                                                                                   {
		TRIM_GARBAGE((yyval.node), new RepeatWithToNode((yyvsp[-10].s), (yyvsp[-8].node), true, (yyvsp[-5].node), (yyvsp[-2].nodelist))); }
#line 4737 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 208: /* loop: tREPEAT tWITH ID tIN expr '\n' stmtlist tENDREPEAT '\n'  */
#line 674 "engines/director/lingo/lingo-gr.y"
                                                                  {
		(yyval.node) = new RepeatWithInNode((yyvsp[-6].s), (yyvsp[-4].node), (yyvsp[-2].nodelist)); }
#line 4744 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 209: /* loop: tREPEAT tWITH ID tIN expr error '\n' stmtlist tENDREPEAT '\n'  */
#line 676 "engines/director/lingo/lingo-gr.y"
                                                                        {
		TRIM_GARBAGE((yyval.node), new RepeatWithInNode((yyvsp[-7].s), (yyvsp[-5].node), (yyvsp[-2].nodelist))); }
#line 4751 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 210: /* tell: tTELL expr tTO stmtoneliner  */
#line 680 "engines/director/lingo/lingo-gr.y"
                                                                {
		NodeList *stmtlist = new NodeList;
		stmtlist->push_back((yyvsp[0].node));
		(yyval.node) = new TellNode((yyvsp[-2].node), stmtlist); }
#line 4760 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 211: /* tell: tTELL expr '\n' stmtlist tENDTELL '\n'  */
#line 684 "engines/director/lingo/lingo-gr.y"
                                                        {
		(yyval.node) = new TellNode((yyvsp[-4].node), (yyvsp[-2].nodelist)); }
#line 4767 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 212: /* tell: tTELL expr error '\n' stmtlist tENDTELL '\n'  */
#line 686 "engines/director/lingo/lingo-gr.y"
                                                        {
		TRIM_GARBAGE((yyval.node), new TellNode((yyvsp[-5].node), (yyvsp[-2].nodelist))); }
#line 4774 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 213: /* when: tWHEN '\n'  */
#line 690 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new WhenNode((yyvsp[-1].w).eventName, (yyvsp[-1].w).stmt); }
#line 4780 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 214: /* stmtlist: %empty  */
#line 692 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.nodelist) = new NodeList; }
#line 4786 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 216: /* nonemptystmtlist: stmtlistline  */
#line 697 "engines/director/lingo/lingo-gr.y"
                                                                {
		NodeList *list = new NodeList;
		if ((yyvsp[0].node)) {
			list->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = list; }
#line 4797 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 217: /* nonemptystmtlist: nonemptystmtlist stmtlistline  */
#line 703 "engines/director/lingo/lingo-gr.y"
                                                        {
		if ((yyvsp[0].node)) {
			(yyvsp[-1].nodelist)->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = (yyvsp[-1].nodelist); }
#line 4807 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 218: /* stmtlistline: '\n'  */
#line 710 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = nullptr; }
#line 4813 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 220: /* stmtlist_insideif: %empty  */
#line 714 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.nodelist) = new NodeList; }
#line 4819 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 222: /* nonemptystmtlist_insideif: stmtlistline_insideif  */
#line 719 "engines/director/lingo/lingo-gr.y"
                                                {
		NodeList *list = new NodeList;
		if ((yyvsp[0].node)) {
			list->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = list; }
#line 4830 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 223: /* nonemptystmtlist_insideif: nonemptystmtlist_insideif stmtlistline_insideif  */
#line 725 "engines/director/lingo/lingo-gr.y"
                                                                        {
		if ((yyvsp[0].node)) {
			(yyvsp[-1].nodelist)->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = (yyvsp[-1].nodelist); }
#line 4840 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 224: /* stmtlistline_insideif: '\n'  */
#line 732 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = nullptr; }
#line 4846 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 226: /* simpleexpr_nounarymath: tINT  */
#line 739 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new IntNode((yyvsp[0].i)); }
#line 4852 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 227: /* simpleexpr_nounarymath: tFLOAT  */
#line 740 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new FloatNode((yyvsp[0].f)); }
#line 4858 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 228: /* simpleexpr_nounarymath: tSYMBOL  */
#line 741 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new SymbolNode((yyvsp[0].s)); }
#line 4864 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 229: /* simpleexpr_nounarymath: tSTRING  */
#line 742 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new StringNode((yyvsp[0].s)); }
#line 4870 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 230: /* simpleexpr_nounarymath: tNOT simpleexpr  */
#line 743 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new UnaryOpNode(LC::c_not, (yyvsp[0].node)); }
#line 4876 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 234: /* simpleexpr_nounarymath: ID '(' var expr_nounarymath trailingcomma ')'  */
#line 747 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `obj(method arg)`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back((yyvsp[-2].node));
		(yyval.node) = new FuncNode((yyvsp[-5].s), args); }
#line 4887 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 235: /* simpleexpr_nounarymath: ID '(' var expr_nounarymath ',' nonemptyexprlist trailingcomma ')'  */
#line 753 "engines/director/lingo/lingo-gr.y"
                                                                                                {
		// This matches `obj(method arg, ...)`
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-4].node));
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-5].node));
		(yyval.node) = new FuncNode((yyvsp[-7].s), (yyvsp[-2].nodelist)); }
#line 4897 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 236: /* simpleexpr_nounarymath: '(' expr ')'  */
#line 758 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = (yyvsp[-1].node); }
#line 4903 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 242: /* call: ID '(' ')'  */
#line 766 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new FuncNode((yyvsp[-2].s), new NodeList); }
#line 4909 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 243: /* call: ID '(' nonemptyexprlist trailingcomma ')'  */
#line 767 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new FuncNode((yyvsp[-4].s), (yyvsp[-2].nodelist)); }
#line 4915 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 244: /* dotted: dotobj tDOTID  */
#line 771 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new DotNode((yyvsp[-1].node), (yyvsp[0].s), nullptr); }
#line 4921 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 245: /* dotted: dotobj tDOTID '(' ')'  */
#line 772 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new DotNode((yyvsp[-3].node), (yyvsp[-2].s), new NodeList); }
#line 4927 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 246: /* dotted: dotobj tDOTID '(' nonemptyexprlist trailingcomma ')'  */
#line 773 "engines/director/lingo/lingo-gr.y"
                                                                        { (yyval.node) = new DotNode((yyvsp[-5].node), (yyvsp[-4].s), (yyvsp[-2].nodelist)); }
#line 4933 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 252: /* dotobj: tSPRITE '(' expr ')'  */
#line 781 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new FuncNode(new Common::String("sprite"), singleArg((yyvsp[-1].node))); }
#line 4939 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 253: /* dotobj: tMEMBER '(' expr ')'  */
#line 782 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new FuncNode(new Common::String("member"), singleArg((yyvsp[-1].node))); }
#line 4945 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 254: /* dotobj: tMEMBER '(' expr ',' nonemptyexprlist trailingcomma ')'  */
#line 783 "engines/director/lingo/lingo-gr.y"
                                                                        {
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-4].node));
		(yyval.node) = new FuncNode(new Common::String("member"), (yyvsp[-2].nodelist)); }
#line 4953 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 255: /* dotobj: tCASTLIB '(' expr ')'  */
#line 786 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new FuncNode(new Common::String("castLib"), singleArg((yyvsp[-1].node))); }
#line 4959 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 256: /* dotobj: tSCRIPT '(' expr ')'  */
#line 787 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new FuncNode(new Common::String("script"), singleArg((yyvsp[-1].node))); }
#line 4965 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 257: /* dotobj: tWINDOW '(' expr ')'  */
#line 788 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new FuncNode(new Common::String("window"), singleArg((yyvsp[-1].node))); }
#line 4971 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 258: /* dotobj: tFIELD '(' expr ')'  */
#line 789 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new FuncNode(new Common::String("field"), singleArg((yyvsp[-1].node))); }
#line 4977 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 259: /* index: ID subscript  */
#line 794 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new IndexNode(new VarNode((yyvsp[-1].s)), (yyvsp[0].nodelist)); }
#line 4983 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 260: /* index: tTHE ID subscript  */
#line 795 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new IndexNode(new TheNode((yyvsp[-1].s)), (yyvsp[0].nodelist)); }
#line 4989 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 261: /* index: dotobj subscript  */
#line 796 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new IndexNode((yyvsp[-1].node), (yyvsp[0].nodelist)); }
#line 4995 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 262: /* subscript: tINDEX expr ']'  */
#line 799 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.nodelist) = singleArg((yyvsp[-1].node)); }
#line 5001 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 263: /* subscript: tINDEX expr tRANGE expr ']'  */
#line 800 "engines/director/lingo/lingo-gr.y"
                                                        {
		(yyval.nodelist) = singleArg((yyvsp[-3].node));
		(yyval.nodelist)->push_back((yyvsp[-1].node)); }
#line 5009 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 264: /* stmtdotobj: CMDID '(' ')'  */
#line 806 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new FuncNode((yyvsp[-2].s), new NodeList); }
#line 5015 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 265: /* stmtdotobj: CMDID '(' expr ')'  */
#line 807 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new FuncNode((yyvsp[-3].s), singleArg((yyvsp[-1].node))); }
#line 5021 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 266: /* stmtdotobj: CMDID '(' expr ',' nonemptyexprlist trailingcomma ')'  */
#line 808 "engines/director/lingo/lingo-gr.y"
                                                                        {
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-4].node));
		(yyval.node) = new FuncNode((yyvsp[-6].s), (yyvsp[-2].nodelist)); }
#line 5029 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 268: /* stmtdotobj: stmtdotobj tDOTID '(' ')'  */
#line 812 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new DotNode((yyvsp[-3].node), (yyvsp[-2].s), new NodeList); }
#line 5035 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 269: /* stmtdotobj: stmtdotobj tDOTID '(' nonemptyexprlist trailingcomma ')'  */
#line 813 "engines/director/lingo/lingo-gr.y"
                                                                                { (yyval.node) = new DotNode((yyvsp[-5].node), (yyvsp[-4].s), (yyvsp[-2].nodelist)); }
#line 5041 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 270: /* stmtindex: CMDID subscript  */
#line 816 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new IndexNode(new VarNode((yyvsp[-1].s)), (yyvsp[0].nodelist)); }
#line 5047 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 271: /* stmtindex: tTHE ID subscript  */
#line 817 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new IndexNode(new TheNode((yyvsp[-1].s)), (yyvsp[0].nodelist)); }
#line 5053 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 272: /* stmtindex: stmtdotobj subscript  */
#line 818 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new IndexNode((yyvsp[-1].node), (yyvsp[0].nodelist)); }
#line 5059 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 273: /* stmtindex: stmtdotobj tDOTID subscript  */
#line 819 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new IndexNode(new DotNode((yyvsp[-2].node), (yyvsp[-1].s), nullptr), (yyvsp[0].nodelist)); }
#line 5065 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 274: /* parenobj: '(' expr ')'  */
#line 824 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = (yyvsp[-1].node); }
#line 5071 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 275: /* var: ID  */
#line 826 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new VarNode((yyvsp[0].s)); }
#line 5077 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 282: /* varorthe: dotobj tDOTID  */
#line 836 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new DotNode((yyvsp[-1].node), (yyvsp[0].s), nullptr); }
#line 5083 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 283: /* chunk: tFIELD refargs  */
#line 839 "engines/director/lingo/lingo-gr.y"
                                { (yyval.node) = new FuncNode(new Common::String("field"), (yyvsp[0].nodelist)); }
#line 5089 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 284: /* chunk: tCAST simpleexpr tOF tCASTLIB simpleexpr  */
#line 840 "engines/director/lingo/lingo-gr.y"
                                                         {
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back((yyvsp[0].node));
		(yyval.node) = new FuncNode(new Common::String("cast"), args);	}
#line 5099 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 285: /* chunk: tCAST refargs  */
#line 845 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new FuncNode(new Common::String("cast"), (yyvsp[0].nodelist)); }
#line 5105 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 286: /* chunk: tMEMBER simpleexpr tOF tCASTLIB simpleexpr  */
#line 846 "engines/director/lingo/lingo-gr.y"
                                                           {
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back((yyvsp[0].node));
		(yyval.node) = new FuncNode(new Common::String("member"), args);	}
#line 5115 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 287: /* chunk: tMEMBER refargs  */
#line 851 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new FuncNode(new Common::String("member"), (yyvsp[0].nodelist)); }
#line 5121 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 288: /* chunk: tCASTLIB refargs  */
#line 852 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new FuncNode(new Common::String("castLib"), (yyvsp[0].nodelist)); }
#line 5127 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 289: /* chunk: tCHAR expr tOF simpleexpr  */
#line 853 "engines/director/lingo/lingo-gr.y"
                                                {
		(yyval.node) = new ChunkExprNode(kChunkChar, (yyvsp[-2].node), nullptr, (yyvsp[0].node)); }
#line 5134 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 290: /* chunk: tCHAR expr tTO expr tOF simpleexpr  */
#line 855 "engines/director/lingo/lingo-gr.y"
                                                                {
		(yyval.node) = new ChunkExprNode(kChunkChar, (yyvsp[-4].node), (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5141 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 291: /* chunk: tWORD expr tOF simpleexpr  */
#line 857 "engines/director/lingo/lingo-gr.y"
                                                {
		(yyval.node) = new ChunkExprNode(kChunkWord, (yyvsp[-2].node), nullptr, (yyvsp[0].node)); }
#line 5148 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 292: /* chunk: tWORD expr tTO expr tOF simpleexpr  */
#line 859 "engines/director/lingo/lingo-gr.y"
                                                                {
		(yyval.node) = new ChunkExprNode(kChunkWord, (yyvsp[-4].node), (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5155 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 293: /* chunk: tITEM expr tOF simpleexpr  */
#line 861 "engines/director/lingo/lingo-gr.y"
                                                {
		(yyval.node) = new ChunkExprNode(kChunkItem, (yyvsp[-2].node), nullptr, (yyvsp[0].node)); }
#line 5162 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 294: /* chunk: tITEM expr tTO expr tOF simpleexpr  */
#line 863 "engines/director/lingo/lingo-gr.y"
                                                                {
		(yyval.node) = new ChunkExprNode(kChunkItem, (yyvsp[-4].node), (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5169 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 295: /* chunk: tLINE expr tOF simpleexpr  */
#line 865 "engines/director/lingo/lingo-gr.y"
                                                {
		(yyval.node) = new ChunkExprNode(kChunkLine, (yyvsp[-2].node), nullptr, (yyvsp[0].node)); }
#line 5176 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 296: /* chunk: tLINE expr tTO expr tOF simpleexpr  */
#line 867 "engines/director/lingo/lingo-gr.y"
                                                                {
		(yyval.node) = new ChunkExprNode(kChunkLine, (yyvsp[-4].node), (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5183 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 297: /* chunk: tTHE tLAST chunktype inof simpleexpr  */
#line 869 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new TheLastNode((yyvsp[-2].chunktype), (yyvsp[0].node)); }
#line 5189 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 298: /* chunktype: tCHAR  */
#line 872 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.chunktype) = kChunkChar; }
#line 5195 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 299: /* chunktype: tWORD  */
#line 873 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.chunktype) = kChunkWord; }
#line 5201 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 300: /* chunktype: tITEM  */
#line 874 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.chunktype) = kChunkItem; }
#line 5207 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 301: /* chunktype: tLINE  */
#line 875 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.chunktype) = kChunkLine; }
#line 5213 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 302: /* object: tSCRIPT refargs  */
#line 878 "engines/director/lingo/lingo-gr.y"
                                { (yyval.node) = new FuncNode(new Common::String("script"), (yyvsp[0].nodelist)); }
#line 5219 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 303: /* object: tWINDOW refargs  */
#line 879 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new FuncNode(new Common::String("window"), (yyvsp[0].nodelist)); }
#line 5225 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 305: /* refargs: simpleexpr  */
#line 883 "engines/director/lingo/lingo-gr.y"
                                                                                {
		// This matches `ref arg` and `ref(arg)`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[0].node));
		(yyval.nodelist) = args; }
#line 5235 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 306: /* refargs: '(' ')'  */
#line 888 "engines/director/lingo/lingo-gr.y"
                                                                                        {
		// This matches `ref()`
		(yyval.nodelist) = new NodeList; }
#line 5243 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 307: /* refargs: '(' expr ',' ')'  */
#line 891 "engines/director/lingo/lingo-gr.y"
                           {
		// This matches `ref(arg,)`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-2].node));
		(yyval.nodelist) = args; }
#line 5253 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 308: /* refargs: '(' expr ',' nonemptyexprlist trailingcomma ')'  */
#line 896 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `ref(arg, ...)`
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-4].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 5262 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 309: /* the: tTHE ID  */
#line 902 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheNode((yyvsp[0].s)); }
#line 5268 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 310: /* the: tTHE ID tOF theobj  */
#line 903 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheOfNode((yyvsp[-2].s), (yyvsp[0].node)); }
#line 5274 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 311: /* the: tTHE tNUMBER tOF theobj  */
#line 904 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheOfNode(new Common::String("number"), (yyvsp[0].node)); }
#line 5280 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 316: /* theobj: tMENUITEM simpleexpr tOF tMENU simpleexpr  */
#line 911 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new MenuItemNode((yyvsp[-3].node), (yyvsp[0].node)); }
#line 5286 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 317: /* theobj: tSOUND simpleexpr  */
#line 912 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SoundNode((yyvsp[0].node)); }
#line 5292 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 318: /* theobj: tSPRITE simpleexpr  */
#line 913 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SpriteNode((yyvsp[0].node)); }
#line 5298 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 319: /* menu: tMENU simpleexpr  */
#line 916 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new MenuNode((yyvsp[0].node)); }
#line 5304 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 320: /* thedatetime: tTHE tABBREVIATED tDATE  */
#line 918 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new TheDateTimeNode(kTheAbbr, kTheDate); }
#line 5310 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 321: /* thedatetime: tTHE tABBREVIATED tTIME  */
#line 919 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheDateTimeNode(kTheAbbr, kTheTime); }
#line 5316 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 322: /* thedatetime: tTHE tABBREV tDATE  */
#line 920 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheDateTimeNode(kTheAbbr, kTheDate); }
#line 5322 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 323: /* thedatetime: tTHE tABBREV tTIME  */
#line 921 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheDateTimeNode(kTheAbbr, kTheTime); }
#line 5328 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 324: /* thedatetime: tTHE tABBR tDATE  */
#line 922 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheDateTimeNode(kTheAbbr, kTheDate); }
#line 5334 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 325: /* thedatetime: tTHE tABBR tTIME  */
#line 923 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheDateTimeNode(kTheAbbr, kTheTime); }
#line 5340 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 326: /* thedatetime: tTHE tLONG tDATE  */
#line 924 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheDateTimeNode(kTheLong, kTheDate); }
#line 5346 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 327: /* thedatetime: tTHE tLONG tTIME  */
#line 925 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheDateTimeNode(kTheLong, kTheTime); }
#line 5352 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 328: /* thedatetime: tTHE tSHORT tDATE  */
#line 926 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheDateTimeNode(kTheShort, kTheDate); }
#line 5358 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 329: /* thedatetime: tTHE tSHORT tTIME  */
#line 927 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheDateTimeNode(kTheShort, kTheTime); }
#line 5364 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 330: /* thenumberof: tTHE tNUMBER tOF tCHARS inof simpleexpr  */
#line 931 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfChars, (yyvsp[0].node)); }
#line 5370 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 331: /* thenumberof: tTHE tNUMBER tOF tWORDS inof simpleexpr  */
#line 932 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfWords, (yyvsp[0].node)); }
#line 5376 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 332: /* thenumberof: tTHE tNUMBER tOF tITEMS inof simpleexpr  */
#line 933 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfItems, (yyvsp[0].node)); }
#line 5382 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 333: /* thenumberof: tTHE tNUMBER tOF tLINES inof simpleexpr  */
#line 934 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfLines, (yyvsp[0].node)); }
#line 5388 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 334: /* thenumberof: tTHE tNUMBER tOF tMENUITEMS inof menu  */
#line 935 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfMenuItems, (yyvsp[0].node)); }
#line 5394 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 335: /* thenumberof: tTHE tNUMBER tOF tMENUS  */
#line 936 "engines/director/lingo/lingo-gr.y"
                                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfMenus, nullptr); }
#line 5400 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 336: /* thenumberof: tTHE tNUMBER tOF tXTRAS  */
#line 937 "engines/director/lingo/lingo-gr.y"
                                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfXtras, nullptr); }
#line 5406 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 337: /* thenumberof: tTHE tNUMBER tOF tCASTLIBS  */
#line 938 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheNumberOfNode(kNumberOfCastlibs, nullptr); }
#line 5412 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 340: /* writablethe: tTHE ID  */
#line 943 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNode((yyvsp[0].s)); }
#line 5418 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 341: /* writablethe: tTHE ID tOF writabletheobj  */
#line 944 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new TheOfNode((yyvsp[-2].s), (yyvsp[0].node)); }
#line 5424 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 343: /* writabletheobj: tMENU expr_noeq  */
#line 948 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new MenuNode((yyvsp[0].node)); }
#line 5430 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 344: /* writabletheobj: tMENUITEM expr_noeq tOF tMENU expr_noeq  */
#line 949 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new MenuItemNode((yyvsp[-3].node), (yyvsp[0].node)); }
#line 5436 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 345: /* writabletheobj: tSOUND expr_noeq  */
#line 950 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SoundNode((yyvsp[0].node)); }
#line 5442 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 346: /* writabletheobj: tSPRITE expr_noeq  */
#line 951 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SpriteNode((yyvsp[0].node)); }
#line 5448 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 347: /* list: '[' exprlist ']'  */
#line 954 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new ListNode((yyvsp[-1].nodelist)); }
#line 5454 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 348: /* list: '[' ':' ']'  */
#line 955 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PropListNode(new NodeList); }
#line 5460 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 349: /* list: '[' proplist ']'  */
#line 956 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PropListNode((yyvsp[-1].nodelist)); }
#line 5466 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 350: /* proplist: proppair  */
#line 962 "engines/director/lingo/lingo-gr.y"
                                                        {
		NodeList *list = new NodeList;
		list->push_back((yyvsp[0].node));
		(yyval.nodelist) = list; }
#line 5475 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 351: /* proplist: proplist ',' proppair  */
#line 966 "engines/director/lingo/lingo-gr.y"
                                                {
		(yyvsp[-2].nodelist)->push_back((yyvsp[0].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 5483 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 352: /* proplist: proplist ',' expr  */
#line 969 "engines/director/lingo/lingo-gr.y"
                                        {
		(yyvsp[-2].nodelist)->push_back((yyvsp[0].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 5491 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 353: /* proppair: tSYMBOL ':' expr  */
#line 974 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new PropPairNode(new SymbolNode((yyvsp[-2].s)), (yyvsp[0].node)); }
#line 5497 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 354: /* proppair: ID ':' expr  */
#line 975 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PropPairNode(new SymbolNode((yyvsp[-2].s)), (yyvsp[0].node)); }
#line 5503 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 355: /* proppair: tSTRING ':' expr  */
#line 976 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PropPairNode(new StringNode((yyvsp[-2].s)), (yyvsp[0].node)); }
#line 5509 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 356: /* proppair: tINT ':' expr  */
#line 977 "engines/director/lingo/lingo-gr.y"
                                    { (yyval.node) = new PropPairNode(new IntNode((yyvsp[-2].i)), (yyvsp[0].node)); }
#line 5515 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 357: /* proppair: tFLOAT ':' expr  */
#line 978 "engines/director/lingo/lingo-gr.y"
                                    { (yyval.node) = new PropPairNode(new FloatNode((yyvsp[-2].f)), (yyvsp[0].node)); }
#line 5521 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 358: /* unarymath: '+' simpleexpr  */
#line 981 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = (yyvsp[0].node); }
#line 5527 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 359: /* unarymath: '-' simpleexpr  */
#line 982 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new UnaryOpNode(LC::c_negate, (yyvsp[0].node)); }
#line 5533 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 364: /* expr: expr '+' expr  */
#line 992 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_add, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5539 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 365: /* expr: expr '-' expr  */
#line 993 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_sub, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5545 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 366: /* expr: expr '*' expr  */
#line 994 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_mul, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5551 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 367: /* expr: expr '/' expr  */
#line 995 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_div, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5557 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 368: /* expr: expr tMOD expr  */
#line 996 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_mod, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5563 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 369: /* expr: expr '>' expr  */
#line 997 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_gt, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5569 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 370: /* expr: expr '<' expr  */
#line 998 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_lt, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5575 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 371: /* expr: expr tEQ expr  */
#line 999 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_eq, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5581 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 372: /* expr: expr tNEQ expr  */
#line 1000 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_neq, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5587 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 373: /* expr: expr tGE expr  */
#line 1001 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_ge, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5593 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 374: /* expr: expr tLE expr  */
#line 1002 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_le, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5599 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 375: /* expr: expr tAND expr  */
#line 1003 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_and, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5605 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 376: /* expr: expr tOR expr  */
#line 1004 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_or, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5611 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 377: /* expr: expr '&' expr  */
#line 1005 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_ampersand, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5617 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 378: /* expr: expr tCONCAT expr  */
#line 1006 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_concat, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5623 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 379: /* expr: expr tCONTAINS expr  */
#line 1007 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_contains, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5629 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 380: /* expr: expr tSTARTS expr  */
#line 1008 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_starts, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5635 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 383: /* expr_nounarymath: expr_nounarymath '+' expr  */
#line 1017 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_add, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5641 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 384: /* expr_nounarymath: expr_nounarymath '-' expr  */
#line 1018 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_sub, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5647 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 385: /* expr_nounarymath: expr_nounarymath '*' expr  */
#line 1019 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_mul, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5653 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 386: /* expr_nounarymath: expr_nounarymath '/' expr  */
#line 1020 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_div, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5659 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 387: /* expr_nounarymath: expr_nounarymath tMOD expr  */
#line 1021 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_mod, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5665 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 388: /* expr_nounarymath: expr_nounarymath '>' expr  */
#line 1022 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_gt, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5671 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 389: /* expr_nounarymath: expr_nounarymath '<' expr  */
#line 1023 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_lt, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5677 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 390: /* expr_nounarymath: expr_nounarymath tEQ expr  */
#line 1024 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_eq, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5683 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 391: /* expr_nounarymath: expr_nounarymath tNEQ expr  */
#line 1025 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_neq, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5689 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 392: /* expr_nounarymath: expr_nounarymath tGE expr  */
#line 1026 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_ge, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5695 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 393: /* expr_nounarymath: expr_nounarymath tLE expr  */
#line 1027 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_le, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5701 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 394: /* expr_nounarymath: expr_nounarymath tAND expr  */
#line 1028 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_and, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5707 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 395: /* expr_nounarymath: expr_nounarymath tOR expr  */
#line 1029 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_or, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5713 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 396: /* expr_nounarymath: expr_nounarymath '&' expr  */
#line 1030 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_ampersand, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5719 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 397: /* expr_nounarymath: expr_nounarymath tCONCAT expr  */
#line 1031 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new BinaryOpNode(LC::c_concat, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5725 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 398: /* expr_nounarymath: expr_nounarymath tCONTAINS expr  */
#line 1032 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new BinaryOpNode(LC::c_contains, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5731 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 399: /* expr_nounarymath: expr_nounarymath tSTARTS expr  */
#line 1033 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new BinaryOpNode(LC::c_starts, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5737 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 402: /* expr_noeq: expr_noeq '+' expr_noeq  */
#line 1038 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_add, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5743 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 403: /* expr_noeq: expr_noeq '-' expr_noeq  */
#line 1039 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_sub, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5749 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 404: /* expr_noeq: expr_noeq '*' expr_noeq  */
#line 1040 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_mul, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5755 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 405: /* expr_noeq: expr_noeq '/' expr_noeq  */
#line 1041 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_div, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5761 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 406: /* expr_noeq: expr_noeq tMOD expr_noeq  */
#line 1042 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_mod, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5767 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 407: /* expr_noeq: expr_noeq '>' expr_noeq  */
#line 1043 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_gt, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5773 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 408: /* expr_noeq: expr_noeq '<' expr_noeq  */
#line 1044 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_lt, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5779 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 409: /* expr_noeq: expr_noeq tNEQ expr_noeq  */
#line 1045 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_neq, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5785 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 410: /* expr_noeq: expr_noeq tGE expr_noeq  */
#line 1046 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_ge, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5791 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 411: /* expr_noeq: expr_noeq tLE expr_noeq  */
#line 1047 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_le, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5797 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 412: /* expr_noeq: expr_noeq tAND expr_noeq  */
#line 1048 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_and, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5803 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 413: /* expr_noeq: expr_noeq tOR expr_noeq  */
#line 1049 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_or, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5809 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 414: /* expr_noeq: expr_noeq '&' expr_noeq  */
#line 1050 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_ampersand, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5815 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 415: /* expr_noeq: expr_noeq tCONCAT expr_noeq  */
#line 1051 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_concat, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5821 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 416: /* expr_noeq: expr_noeq tCONTAINS expr_noeq  */
#line 1052 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new BinaryOpNode(LC::c_contains, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5827 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 417: /* expr_noeq: expr_noeq tSTARTS expr_noeq  */
#line 1053 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_starts, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5833 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 418: /* sprite: tSPRITE expr tINTERSECTS simpleexpr  */
#line 1056 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new IntersectsNode((yyvsp[-2].node), (yyvsp[0].node)); }
#line 5839 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 419: /* sprite: tSPRITE expr tWITHIN simpleexpr  */
#line 1057 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new WithinNode((yyvsp[-2].node), (yyvsp[0].node)); }
#line 5845 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 420: /* spriteref: tSPRITE simpleexpr  */
#line 1062 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new FuncNode(new Common::String("sprite"), singleArg((yyvsp[0].node))); }
#line 5851 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 421: /* exprlist: %empty  */
#line 1065 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.nodelist) = new NodeList; }
#line 5857 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 423: /* nonemptyexprlist: expr  */
#line 1069 "engines/director/lingo/lingo-gr.y"
                                                        {
		NodeList *list = new NodeList;
		list->push_back((yyvsp[0].node));
		(yyval.nodelist) = list; }
#line 5866 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 424: /* nonemptyexprlist: nonemptyexprlist ',' expr  */
#line 1073 "engines/director/lingo/lingo-gr.y"
                                                {
		(yyvsp[-2].nodelist)->push_back((yyvsp[0].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 5874 "engines/director/lingo/lingo-gr.cpp"
    break;


#line 5878 "engines/director/lingo/lingo-gr.cpp"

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
        if (yyreport_syntax_error (&yyctx) == 2)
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

  return yyresult;
}

#line 1078 "engines/director/lingo/lingo-gr.y"


int yyreport_syntax_error(const yypcontext_t *ctx) {
	int res = 0;

	Common::String msg = "syntax error, ";

	// Report the unexpected token.
	yysymbol_kind_t lookahead = yypcontext_token(ctx);
	if (lookahead != YYSYMBOL_YYEMPTY)
		msg += Common::String::format("unexpected %s", yysymbol_name(lookahead));

	// Report the tokens expected at this point.
	enum { TOKENMAX = 10 };
	yysymbol_kind_t expected[TOKENMAX];

	int n = yypcontext_expected_tokens(ctx, expected, TOKENMAX);
	if (n < 0)
		// Forward errors to yyparse.
		res = n;
	else
		for (int i = 0; i < n; ++i)
			msg += Common::String::format("%s %s", i == 0 ? ": expected" : " or", yysymbol_name(expected[i]));

	yyerror(msg.c_str());

	return res;
}
