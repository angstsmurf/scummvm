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

static void checkEnd(Common::String *token, Common::String *expect, bool required) {
	if (required) {
		if (token->compareToIgnoreCase(*expect)) {
			Common::String err = Common::String::format("end mismatch. Expected %s but got %s", expect->c_str(), token->c_str());
			yyerror(err.c_str());
		}
	}
}


#line 159 "engines/director/lingo/lingo-gr.cpp"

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
  YYSYMBOL_tENDCLAUSE = 9,                 /* tENDCLAUSE  */
  YYSYMBOL_tCAST = 10,                     /* tCAST  */
  YYSYMBOL_tFIELD = 11,                    /* tFIELD  */
  YYSYMBOL_tSCRIPT = 12,                   /* tSCRIPT  */
  YYSYMBOL_tWINDOW = 13,                   /* tWINDOW  */
  YYSYMBOL_tMEMBER = 14,                   /* tMEMBER  */
  YYSYMBOL_tCASTLIB = 15,                  /* tCASTLIB  */
  YYSYMBOL_tDELETE = 16,                   /* tDELETE  */
  YYSYMBOL_tDOWN = 17,                     /* tDOWN  */
  YYSYMBOL_tELSE = 18,                     /* tELSE  */
  YYSYMBOL_tEXIT = 19,                     /* tEXIT  */
  YYSYMBOL_tFRAME = 20,                    /* tFRAME  */
  YYSYMBOL_tGLOBAL = 21,                   /* tGLOBAL  */
  YYSYMBOL_tGO = 22,                       /* tGO  */
  YYSYMBOL_tHILITE = 23,                   /* tHILITE  */
  YYSYMBOL_tIF = 24,                       /* tIF  */
  YYSYMBOL_tIN = 25,                       /* tIN  */
  YYSYMBOL_tINTO = 26,                     /* tINTO  */
  YYSYMBOL_tMACRO = 27,                    /* tMACRO  */
  YYSYMBOL_tRETURN = 28,                   /* tRETURN  */
  YYSYMBOL_tMOVIE = 29,                    /* tMOVIE  */
  YYSYMBOL_tNEXT = 30,                     /* tNEXT  */
  YYSYMBOL_tOF = 31,                       /* tOF  */
  YYSYMBOL_tPREVIOUS = 32,                 /* tPREVIOUS  */
  YYSYMBOL_tPUT = 33,                      /* tPUT  */
  YYSYMBOL_tREPEAT = 34,                   /* tREPEAT  */
  YYSYMBOL_tSET = 35,                      /* tSET  */
  YYSYMBOL_tTHEN = 36,                     /* tTHEN  */
  YYSYMBOL_tTO = 37,                       /* tTO  */
  YYSYMBOL_tWHEN = 38,                     /* tWHEN  */
  YYSYMBOL_tWITH = 39,                     /* tWITH  */
  YYSYMBOL_tWHILE = 40,                    /* tWHILE  */
  YYSYMBOL_tFACTORY = 41,                  /* tFACTORY  */
  YYSYMBOL_tOPEN = 42,                     /* tOPEN  */
  YYSYMBOL_tPLAY = 43,                     /* tPLAY  */
  YYSYMBOL_tINSTANCE = 44,                 /* tINSTANCE  */
  YYSYMBOL_tGE = 45,                       /* tGE  */
  YYSYMBOL_tLE = 46,                       /* tLE  */
  YYSYMBOL_tEQ = 47,                       /* tEQ  */
  YYSYMBOL_tNEQ = 48,                      /* tNEQ  */
  YYSYMBOL_tAND = 49,                      /* tAND  */
  YYSYMBOL_tOR = 50,                       /* tOR  */
  YYSYMBOL_tNOT = 51,                      /* tNOT  */
  YYSYMBOL_tMOD = 52,                      /* tMOD  */
  YYSYMBOL_tAFTER = 53,                    /* tAFTER  */
  YYSYMBOL_tBEFORE = 54,                   /* tBEFORE  */
  YYSYMBOL_tCONCAT = 55,                   /* tCONCAT  */
  YYSYMBOL_tCONTAINS = 56,                 /* tCONTAINS  */
  YYSYMBOL_tSTARTS = 57,                   /* tSTARTS  */
  YYSYMBOL_tCHAR = 58,                     /* tCHAR  */
  YYSYMBOL_tCHARS = 59,                    /* tCHARS  */
  YYSYMBOL_tITEM = 60,                     /* tITEM  */
  YYSYMBOL_tITEMS = 61,                    /* tITEMS  */
  YYSYMBOL_tLINE = 62,                     /* tLINE  */
  YYSYMBOL_tLINES = 63,                    /* tLINES  */
  YYSYMBOL_tWORD = 64,                     /* tWORD  */
  YYSYMBOL_tWORDS = 65,                    /* tWORDS  */
  YYSYMBOL_tABBREVIATED = 66,              /* tABBREVIATED  */
  YYSYMBOL_tABBREV = 67,                   /* tABBREV  */
  YYSYMBOL_tABBR = 68,                     /* tABBR  */
  YYSYMBOL_tLONG = 69,                     /* tLONG  */
  YYSYMBOL_tSHORT = 70,                    /* tSHORT  */
  YYSYMBOL_tDATE = 71,                     /* tDATE  */
  YYSYMBOL_tLAST = 72,                     /* tLAST  */
  YYSYMBOL_tMENU = 73,                     /* tMENU  */
  YYSYMBOL_tMENUS = 74,                    /* tMENUS  */
  YYSYMBOL_tMENUITEM = 75,                 /* tMENUITEM  */
  YYSYMBOL_tMENUITEMS = 76,                /* tMENUITEMS  */
  YYSYMBOL_tNUMBER = 77,                   /* tNUMBER  */
  YYSYMBOL_tTHE = 78,                      /* tTHE  */
  YYSYMBOL_tTIME = 79,                     /* tTIME  */
  YYSYMBOL_tXTRAS = 80,                    /* tXTRAS  */
  YYSYMBOL_tCASTLIBS = 81,                 /* tCASTLIBS  */
  YYSYMBOL_tSOUND = 82,                    /* tSOUND  */
  YYSYMBOL_tSPRITE = 83,                   /* tSPRITE  */
  YYSYMBOL_tINTERSECTS = 84,               /* tINTERSECTS  */
  YYSYMBOL_tWITHIN = 85,                   /* tWITHIN  */
  YYSYMBOL_tTELL = 86,                     /* tTELL  */
  YYSYMBOL_tPROPERTY = 87,                 /* tPROPERTY  */
  YYSYMBOL_tON = 88,                       /* tON  */
  YYSYMBOL_tMETHOD = 89,                   /* tMETHOD  */
  YYSYMBOL_tENDIF = 90,                    /* tENDIF  */
  YYSYMBOL_tENDREPEAT = 91,                /* tENDREPEAT  */
  YYSYMBOL_tENDTELL = 92,                  /* tENDTELL  */
  YYSYMBOL_tASSERTERROR = 93,              /* tASSERTERROR  */
  YYSYMBOL_94_ = 94,                       /* '<'  */
  YYSYMBOL_95_ = 95,                       /* '>'  */
  YYSYMBOL_96_ = 96,                       /* '&'  */
  YYSYMBOL_97_ = 97,                       /* '+'  */
  YYSYMBOL_98_ = 98,                       /* '-'  */
  YYSYMBOL_99_ = 99,                       /* '*'  */
  YYSYMBOL_100_ = 100,                     /* '/'  */
  YYSYMBOL_101_n_ = 101,                   /* '\n'  */
  YYSYMBOL_102_ = 102,                     /* ','  */
  YYSYMBOL_103_ = 103,                     /* '('  */
  YYSYMBOL_104_ = 104,                     /* ')'  */
  YYSYMBOL_105_ = 105,                     /* '['  */
  YYSYMBOL_106_ = 106,                     /* ']'  */
  YYSYMBOL_107_ = 107,                     /* ':'  */
  YYSYMBOL_YYACCEPT = 108,                 /* $accept  */
  YYSYMBOL_script = 109,                   /* script  */
  YYSYMBOL_scriptpartlist = 110,           /* scriptpartlist  */
  YYSYMBOL_scriptpart = 111,               /* scriptpart  */
  YYSYMBOL_macro = 112,                    /* macro  */
  YYSYMBOL_factory = 113,                  /* factory  */
  YYSYMBOL_method = 114,                   /* method  */
  YYSYMBOL_methodlist = 115,               /* methodlist  */
  YYSYMBOL_nonemptymethodlist = 116,       /* nonemptymethodlist  */
  YYSYMBOL_methodlistline = 117,           /* methodlistline  */
  YYSYMBOL_handler = 118,                  /* handler  */
  YYSYMBOL_endargdef = 119,                /* endargdef  */
  YYSYMBOL_CMDID = 120,                    /* CMDID  */
  YYSYMBOL_ID = 121,                       /* ID  */
  YYSYMBOL_idlist = 122,                   /* idlist  */
  YYSYMBOL_nonemptyidlist = 123,           /* nonemptyidlist  */
  YYSYMBOL_stmt = 124,                     /* stmt  */
  YYSYMBOL_stmt_insideif = 125,            /* stmt_insideif  */
  YYSYMBOL_stmtoneliner = 126,             /* stmtoneliner  */
  YYSYMBOL_proc = 127,                     /* proc  */
  YYSYMBOL_cmdargs = 128,                  /* cmdargs  */
  YYSYMBOL_cmdarglist = 129,               /* cmdarglist  */
  YYSYMBOL_trailingcomma = 130,            /* trailingcomma  */
  YYSYMBOL_frameargs = 131,                /* frameargs  */
  YYSYMBOL_asgn = 132,                     /* asgn  */
  YYSYMBOL_to = 133,                       /* to  */
  YYSYMBOL_definevars = 134,               /* definevars  */
  YYSYMBOL_ifstmt = 135,                   /* ifstmt  */
  YYSYMBOL_ifelsestmt = 136,               /* ifelsestmt  */
  YYSYMBOL_endif = 137,                    /* endif  */
  YYSYMBOL_loop = 138,                     /* loop  */
  YYSYMBOL_tell = 139,                     /* tell  */
  YYSYMBOL_when = 140,                     /* when  */
  YYSYMBOL_stmtlist = 141,                 /* stmtlist  */
  YYSYMBOL_nonemptystmtlist = 142,         /* nonemptystmtlist  */
  YYSYMBOL_stmtlistline = 143,             /* stmtlistline  */
  YYSYMBOL_stmtlist_insideif = 144,        /* stmtlist_insideif  */
  YYSYMBOL_nonemptystmtlist_insideif = 145, /* nonemptystmtlist_insideif  */
  YYSYMBOL_stmtlistline_insideif = 146,    /* stmtlistline_insideif  */
  YYSYMBOL_simpleexpr_nounarymath = 147,   /* simpleexpr_nounarymath  */
  YYSYMBOL_var = 148,                      /* var  */
  YYSYMBOL_varorchunk = 149,               /* varorchunk  */
  YYSYMBOL_varorthe = 150,                 /* varorthe  */
  YYSYMBOL_chunk = 151,                    /* chunk  */
  YYSYMBOL_chunktype = 152,                /* chunktype  */
  YYSYMBOL_object = 153,                   /* object  */
  YYSYMBOL_refargs = 154,                  /* refargs  */
  YYSYMBOL_the = 155,                      /* the  */
  YYSYMBOL_theobj = 156,                   /* theobj  */
  YYSYMBOL_menu = 157,                     /* menu  */
  YYSYMBOL_thedatetime = 158,              /* thedatetime  */
  YYSYMBOL_thenumberof = 159,              /* thenumberof  */
  YYSYMBOL_inof = 160,                     /* inof  */
  YYSYMBOL_writablethe = 161,              /* writablethe  */
  YYSYMBOL_writabletheobj = 162,           /* writabletheobj  */
  YYSYMBOL_list = 163,                     /* list  */
  YYSYMBOL_proplist = 164,                 /* proplist  */
  YYSYMBOL_proppair = 165,                 /* proppair  */
  YYSYMBOL_unarymath = 166,                /* unarymath  */
  YYSYMBOL_simpleexpr = 167,               /* simpleexpr  */
  YYSYMBOL_expr = 168,                     /* expr  */
  YYSYMBOL_expr_nounarymath = 169,         /* expr_nounarymath  */
  YYSYMBOL_expr_noeq = 170,                /* expr_noeq  */
  YYSYMBOL_sprite = 171,                   /* sprite  */
  YYSYMBOL_exprlist = 172,                 /* exprlist  */
  YYSYMBOL_nonemptyexprlist = 173          /* nonemptyexprlist  */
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
#define YYFINAL  200
/* YYLAST -- Last index in YYTABLE.  */
#define YYLAST   5137

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  108
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  66
/* YYNRULES -- Number of rules.  */
#define YYNRULES  377
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  740

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   348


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
     101,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,    96,     2,
     103,   104,    99,    97,   102,    98,     2,   100,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,   107,     2,
      94,     2,    95,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,   105,     2,   106,     2,     2,     2,     2,     2,     2,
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
      85,    86,    87,    88,    89,    90,    91,    92,    93
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,   234,   234,   236,   242,   249,   250,   251,   252,   253,
     254,   283,   284,   289,   290,   293,   294,   297,   298,   301,
     307,   314,   315,   316,   321,   325,   329,   331,   335,   336,
     337,   344,   345,   346,   347,   348,   349,   350,   351,   352,
     353,   354,   355,   356,   357,   358,   359,   360,   361,   362,
     363,   364,   365,   366,   367,   368,   369,   370,   371,   372,
     373,   374,   375,   376,   377,   378,   379,   380,   381,   382,
     383,   384,   385,   386,   387,   388,   389,   390,   391,   392,
     395,   396,   397,   398,   399,   400,   401,   402,   403,   404,
     405,   406,   407,   408,   409,   410,   411,   412,   413,   414,
     417,   418,   419,   422,   426,   436,   437,   440,   441,   442,
     443,   444,   445,   448,   449,   450,   453,   454,   455,   456,
     457,   458,   459,   460,   461,   462,   463,   464,   465,   466,
     467,   472,   473,   474,   475,   476,   477,   478,   479,   480,
     481,   482,   483,   484,   485,   486,   489,   492,   497,   499,
     502,   507,   511,   517,   527,   532,   537,   540,   545,   545,
     551,   556,   562,   568,   574,   582,   583,   584,   585,   586,
     587,   588,   589,   592,   593,   594,   595,   598,   598,   600,
     601,   602,   603,   604,   605,   608,   612,   614,   618,   624,
     628,   632,   636,   643,   645,   647,   649,   651,   653,   655,
     657,   659,   663,   667,   669,   673,   675,   676,   680,   686,
     693,   694,   697,   698,   702,   708,   715,   716,   722,   723,
     724,   725,   726,   727,   728,   729,   735,   740,   741,   742,
     743,   744,   745,   748,   750,   751,   754,   755,   758,   759,
     764,   765,   770,   771,   772,   774,   776,   778,   780,   782,
     784,   786,   788,   791,   792,   793,   794,   797,   798,   801,
     806,   809,   814,   820,   821,   822,   823,   824,   827,   828,
     829,   830,   831,   834,   836,   837,   838,   839,   840,   841,
     842,   843,   844,   845,   849,   850,   851,   852,   853,   854,
     855,   856,   859,   859,   861,   862,   865,   866,   867,   868,
     869,   872,   873,   874,   880,   884,   887,   892,   893,   894,
     895,   896,   899,   900,   903,   904,   908,   909,   910,   911,
     912,   913,   914,   915,   916,   917,   918,   919,   920,   921,
     922,   923,   924,   925,   926,   933,   934,   935,   936,   937,
     938,   939,   940,   941,   942,   943,   944,   945,   946,   947,
     948,   949,   950,   951,   954,   955,   956,   957,   958,   959,
     960,   961,   962,   963,   964,   965,   966,   967,   968,   969,
     970,   971,   974,   975,   978,   979,   982,   986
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
  "tVARID", "tSTRING", "tSYMBOL", "tENDCLAUSE", "tCAST", "tFIELD",
  "tSCRIPT", "tWINDOW", "tMEMBER", "tCASTLIB", "tDELETE", "tDOWN", "tELSE",
  "tEXIT", "tFRAME", "tGLOBAL", "tGO", "tHILITE", "tIF", "tIN", "tINTO",
  "tMACRO", "tRETURN", "tMOVIE", "tNEXT", "tOF", "tPREVIOUS", "tPUT",
  "tREPEAT", "tSET", "tTHEN", "tTO", "tWHEN", "tWITH", "tWHILE",
  "tFACTORY", "tOPEN", "tPLAY", "tINSTANCE", "tGE", "tLE", "tEQ", "tNEQ",
  "tAND", "tOR", "tNOT", "tMOD", "tAFTER", "tBEFORE", "tCONCAT",
  "tCONTAINS", "tSTARTS", "tCHAR", "tCHARS", "tITEM", "tITEMS", "tLINE",
  "tLINES", "tWORD", "tWORDS", "tABBREVIATED", "tABBREV", "tABBR", "tLONG",
  "tSHORT", "tDATE", "tLAST", "tMENU", "tMENUS", "tMENUITEM", "tMENUITEMS",
  "tNUMBER", "tTHE", "tTIME", "tXTRAS", "tCASTLIBS", "tSOUND", "tSPRITE",
  "tINTERSECTS", "tWITHIN", "tTELL", "tPROPERTY", "tON", "tMETHOD",
  "tENDIF", "tENDREPEAT", "tENDTELL", "tASSERTERROR", "'<'", "'>'", "'&'",
  "'+'", "'-'", "'*'", "'/'", "'\\n'", "','", "'('", "')'", "'['", "']'",
  "':'", "$accept", "script", "scriptpartlist", "scriptpart", "macro",
  "factory", "method", "methodlist", "nonemptymethodlist",
  "methodlistline", "handler", "endargdef", "CMDID", "ID", "idlist",
  "nonemptyidlist", "stmt", "stmt_insideif", "stmtoneliner", "proc",
  "cmdargs", "cmdarglist", "trailingcomma", "frameargs", "asgn", "to",
  "definevars", "ifstmt", "ifelsestmt", "endif", "loop", "tell", "when",
  "stmtlist", "nonemptystmtlist", "stmtlistline", "stmtlist_insideif",
  "nonemptystmtlist_insideif", "stmtlistline_insideif",
  "simpleexpr_nounarymath", "var", "varorchunk", "varorthe", "chunk",
  "chunktype", "object", "refargs", "the", "theobj", "menu", "thedatetime",
  "thenumberof", "inof", "writablethe", "writabletheobj", "list",
  "proplist", "proppair", "unarymath", "simpleexpr", "expr",
  "expr_nounarymath", "expr_noeq", "sprite", "exprlist",
  "nonemptyexprlist", YY_NULLPTR
  };
  return yy_sname[yysymbol];
}
#endif

#define YYPACT_NINF (-589)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-1)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
    3657,  -589,  4118,  -589,  -589,  -589,  -589,  -589,  -589,    97,
    -589,    13,  -589,  4118,  2360,    97,  2462,  -589,  -589,  4118,
     930,  -589,    54,  -589,  -589,  2564,    58,  4203,  -589,   -68,
    -589,  -589,  4118,  2564,  2360,  4118,  -589,  -589,  -589,  -589,
    -589,  -589,  -589,  -589,  -589,  -589,  -589,  -589,  -589,  -589,
    -589,  -589,  -589,  -589,  -589,  -589,  -589,  4118,  -589,  -589,
    -589,  -589,  -589,  2462,  4118,  4118,   -48,  4457,  -589,    68,
    3657,  -589,  -589,  -589,  -589,  1748,  -589,  -589,  -589,  -589,
    -589,  -589,  -589,  -589,  -589,  -589,  -589,    71,  -589,  -589,
    -589,  -589,  -589,  -589,  -589,  -589,  -589,  -589,  -589,  -589,
    -589,  -589,  -589,  -589,  -589,  -589,  -589,  -589,  -589,  -589,
    -589,  -589,  -589,    25,  -589,  -589,  2666,  2666,  2666,  2666,
    2462,  2462,  2462,  2462,    11,    12,   -11,    15,  -589,  -589,
      18,    64,  -589,  -589,  -589,  -589,  2666,  2666,  2666,  2666,
    2666,  2666,  2462,  2462,  2768,  2462,  2462,  2462,  2462,  4288,
    2462,  2768,  2768,  1850,  1032,    33,    19,  3176,    21,  -589,
    -589,  -589,  -589,  -589,  -589,  -589,  -589,  -589,  -589,  1136,
    -589,    22,  2462,  4730,  4118,    30,  -589,   604,    24,    28,
    1238,  4118,  2462,  -589,  -589,    47,  -589,  -589,    29,    31,
    1340,    34,    36,    38,    74,   587,    39,  4118,  -589,  -589,
    -589,  -589,  2462,    40,  1442,  2462,  -589,  4118,  1952,  -589,
     116,  -589,  -589,  -589,   120,  -589,  4506,  4528,  4562,  4584,
     145,    59,  -589,  -589,    81,  -589,    88,  -589,  4118,  -589,
    -589,  1544,  4942,  -589,   -14,   -10,     7,    16,    20,   145,
     166,   171,  4929,  -589,  -589,  -589,  3278,  4752,   103,   104,
     105,   107,    98,   -22,     4,  -589,  4942,   109,   118,  2054,
     127,  -589,  2462,  -589,  -589,  4955,  -589,   142,  -589,   215,
    2462,  2462,  2462,  2462,  2462,  2462,  2462,  2462,  2462,  2462,
    2462,  2462,  2462,  2462,  2462,  2462,  2462,  2462,  -589,  4955,
     144,  -589,  4786,  3374,    41,  -589,   146,  -589,   147,  -589,
     148,  -589,  4373,  4373,  4373,    46,   707,  -589,  -589,  2462,
     149,    45,   150,  -589,  2462,   151,  -589,   152,  -589,   153,
    -589,  2870,   154,  4457,  3749,   163,  -589,    42,  3424,   164,
    -589,  3447,  -589,  -589,  4765,   251,   252,  2768,  2462,  2768,
    2462,  2768,  2462,  2768,  2462,  -589,  -589,  -589,  -589,    27,
    -589,  -589,  -589,  -589,   240,  4955,  -589,  -589,  -589,  -589,
    -589,  -589,  -589,  -589,  -589,  -589,  1646,  2972,  2768,  2768,
    4846,  2156,  -589,  2462,  2462,  2462,  2462,  -589,  2462,  3074,
    -589,  -589,  2462,  -589,  3278,   168,  -589,  4942,  2462,  2462,
    2462,  2462,  2462,  2462,  2462,  2462,  2462,  2462,  2462,  2462,
    2462,  2462,  2462,  2462,  2462,  -589,  2462,   126,   126,   126,
     126,  5024,  5024,  -589,   -24,   126,   126,   126,   126,   -24,
       3,     3,  -589,  -589,  4942,  -589,   170,  4025,   254,   172,
    3749,  -589,  -589,  -589,    11,  -589,    43,  -589,    44,    48,
    2462,  2462,   173,  3749,  3481,    45,  4118,  4118,  -589,  -589,
    -589,    45,  -589,  -589,  4872,  -589,  -589,  -589,  2462,  2462,
    2462,  2462,  -589,  -589,  3749,  -589,  -589,  -589,   183,  3749,
    -589,  -589,   175,  3749,   176,  -589,  -589,   177,  -589,  2258,
    2768,  2768,  -589,   410,  -589,  4618,  -589,  4640,  -589,  4674,
    -589,  -589,  2768,  2462,    27,    27,    27,    27,  2768,  -589,
    2768,    27,  -589,  -589,  2768,  2768,  -589,  -589,  -589,  -589,
    -589,  -589,  2462,   178,  -589,   168,  4942,  4942,  4942,  4942,
    4942,  -589,  4942,  4942,  4859,  2462,   185,   126,   126,   126,
     126,  5024,  5024,  -589,   -24,   126,   126,   126,   126,   -24,
       3,     3,  -589,  -589,  4942,  4025,  -589,  -589,     6,  4025,
    -589,  3841,  3749,  -589,   186,  -589,   189,  -589,   191,  -589,
    3504,   800,  3749,   188,   195,  -589,  -589,    75,  4118,  -589,
    -589,  -589,  5011,  -589,  4696,  5011,  5011,   208,   203,  -589,
    3749,   296,  -589,  -589,  -589,   168,  -589,  -589,  2768,  2768,
    2768,  2768,  -589,  4942,  2768,  2768,  2768,  2768,  -589,   277,
     236,  -589,  -589,   168,  -589,   211,  2462,   212,  -589,   228,
    3933,   218,  -589,  -589,  4025,  -589,  -589,  -589,  -589,  -589,
     220,  3749,   285,  2462,   234,   225,  -589,  -589,    49,  2462,
    2462,  2462,  2462,  2462,  2462,  2462,  2462,  2462,  2462,  2462,
    2462,  2462,  2462,  2462,  2462,   255,   229,  -589,   320,  4118,
     227,  -589,  -589,  -589,  -589,  -589,  -589,  -589,  -589,   259,
    2768,  -589,   230,  -589,   168,  -589,  -589,  4025,  -589,  -589,
     228,  3749,   242,  2462,  3538,   235,  -589,   237,  3749,   135,
     135,   135,  5037,  5037,  -589,    86,   135,   135,   135,   135,
      86,    65,    65,  -589,  -589,  2462,  -589,  4118,    90,  -589,
    2768,  -589,   231,   228,  -589,   246,   238,  3561,   241,  3749,
    -589,  3749,  -589,  5011,    93,  -589,  -589,  -589,  -589,   243,
    -589,   247,  3749,  3749,   262,  -589,  -589,  -589,  3749,   263,
     264,   256,   269,   260,   261,  -589,   266,  -589,  -589,  -589
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int16 yydefact[] =
{
       0,    31,    28,    37,    44,    66,    75,    56,    38,    42,
      43,     0,    45,   100,   146,    46,     0,    47,    49,     0,
       0,    60,    61,    63,    64,   146,    65,     0,    73,     0,
      76,    74,     0,   146,   146,   100,    35,    36,    39,    40,
      50,    51,    53,    54,    78,    79,    32,    33,    34,    55,
      68,    41,    52,    57,    58,    59,    62,    71,    72,    69,
      70,    48,    77,     0,   100,     0,     0,    67,     5,     0,
       2,     3,     6,     7,     8,   146,     9,   105,   107,   113,
     114,   115,   108,   109,   110,   111,   112,     0,    82,    42,
      81,    83,    85,    86,    46,    87,    89,    96,    61,    95,
      65,    97,    99,    84,    92,    93,    88,    71,    98,    94,
      91,    90,    67,     0,    80,    29,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   135,   103,
       0,   101,   218,   219,   221,   220,    37,    44,    66,    75,
      56,    38,    45,    60,     0,    39,    50,    53,    78,    71,
      70,     0,     0,     0,   374,   233,     0,   158,     0,   314,
     228,   229,   230,   231,   266,   267,   232,   315,   316,   158,
     317,     0,     0,     0,   100,     0,   137,     0,     0,     0,
     158,     0,     0,   233,   236,     0,   237,   205,     0,     0,
     158,     0,     0,     0,   294,     0,     0,   100,   106,   145,
       1,     4,     0,     0,   158,     0,    10,     0,     0,   240,
     259,   238,   259,   242,   259,   243,     0,     0,     0,     0,
       0,     0,   141,   136,     0,   133,     0,   179,   102,   257,
     258,   160,   161,   222,    32,    33,    34,    55,    68,    52,
      62,   263,     0,   312,   313,   149,   228,     0,   218,   219,
     221,   220,     0,   233,     0,   304,   376,     0,   375,     0,
       0,   120,   159,   148,   335,   157,   336,     0,   122,    63,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   159,   147,   155,
       0,   143,     0,     0,     0,   138,     0,   139,     0,   131,
       0,   118,    49,    35,    36,     0,     0,   177,   178,     0,
       0,    17,     0,   128,    76,     0,   124,     0,   126,     0,
     183,     0,     0,     0,   206,     0,   181,     0,     0,     0,
     116,     0,    30,   260,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   253,   255,   256,   254,     0,
     142,   134,   180,   104,    63,   164,   274,   275,   276,   277,
     278,   279,   280,   281,   282,   283,     0,     0,     0,     0,
     158,     0,   227,     0,     0,     0,     0,   302,     0,     0,
     303,   301,     0,   223,   228,   158,   121,   156,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   123,     0,   327,   328,   325,
     326,   329,   330,   322,   332,   333,   334,   324,   323,   331,
     318,   319,   320,   321,   154,   144,     0,   212,   185,     0,
     206,   140,   132,   119,    71,   234,     0,   235,     0,     0,
       0,     0,     0,   206,     0,    17,    28,     0,    21,    22,
      13,    18,    19,   129,     0,   125,   127,   184,    57,    58,
      69,    70,   295,   296,   206,   202,   210,   211,     0,   207,
     208,   182,     0,   206,     0,   173,   117,     0,   175,     0,
       0,     0,   244,     0,   248,     0,   250,     0,   246,     0,
     292,   293,     0,     0,    40,    51,    54,    79,    57,   289,
      58,    59,   290,   291,    69,    70,   265,   269,   268,   264,
     372,   373,   159,     0,   150,   158,   310,   311,   309,   307,
     308,   305,   306,   377,   158,   159,     0,   346,   347,   344,
     345,   348,   349,   341,   351,   352,   353,   343,   342,   350,
     337,   338,   339,   340,   163,   212,   216,   217,   192,   213,
     214,     0,   206,    11,     0,   165,     0,   167,     0,   169,
       0,     0,   206,     0,     0,   171,    14,     0,   100,    20,
     130,   354,   297,   355,     0,   299,   300,     0,     0,   209,
     206,    26,   174,   176,   261,   158,   239,   241,     0,     0,
       0,     0,   252,   162,     0,     0,     0,     0,   273,     0,
       0,   271,   272,   158,   152,     0,   159,     0,   224,   192,
       0,     0,   186,   215,   212,   188,    12,   166,   168,   170,
       0,   206,     0,     0,     0,     0,   172,    23,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   203,    27,    28,
       0,   245,   249,   251,   247,   284,   286,   287,   285,     0,
       0,   288,     0,   151,   158,   225,   187,   212,   190,   193,
     192,   206,     0,     0,     0,     0,   194,     0,   206,   364,
     365,   363,   366,   367,   360,   369,   370,   371,   362,   361,
     368,   356,   357,   358,   359,     0,   204,    28,     0,   262,
       0,   153,     0,   192,   189,     0,     0,     0,     0,   206,
     195,   206,    15,   298,     0,    24,   270,   226,   191,     0,
     200,     0,   206,   206,     0,    16,    25,   201,   206,     0,
       0,     0,     0,     0,     0,   196,     0,   198,   197,   199
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -589,  -589,  -589,   293,  -589,  -589,  -589,   -80,  -589,   -75,
    -589,  -441,     0,    -1,   -18,  -589,     2,  -421,   -60,  -589,
      26,  -589,  -149,   345,  -589,  -589,  -589,  -589,  -589,  -588,
    -589,  -589,  -589,  -364,  -589,   -89,  -534,  -589,  -168,  -142,
       9,  -104,  -589,    -5,  -589,  -589,   100,  -589,    23,  -218,
    -589,  -589,  -327,   359,  -589,  -589,  -589,     8,  -589,   233,
     138,  -154,   156,   137,  -589,  -250
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
       0,    69,    70,    71,    72,    73,   449,   450,   451,   452,
      74,   113,   114,   155,   130,   131,   467,    77,    78,    79,
     156,   157,   288,   158,    80,   309,    81,    82,    83,   612,
      84,    85,    86,   468,   469,   470,   548,   549,   550,   159,
     160,   436,   185,   161,   349,   162,   209,   163,   506,   507,
     164,   165,   492,    87,   462,   166,   254,   255,   167,   168,
     256,   289,   572,   170,   257,   258
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
      75,   115,    76,   265,   125,   567,   547,   199,   263,   385,
     171,   609,   129,   221,   126,   264,   224,   193,   174,   226,
     260,   666,   267,   290,   610,   298,   183,   264,   276,   300,
     310,   188,   312,   187,   129,   315,   184,   317,   264,   319,
     325,   329,   429,   472,   554,   556,   196,   127,   264,   558,
     677,   179,   490,   198,   446,   276,   194,   356,   491,   189,
     191,   358,   264,   129,   197,   357,   553,    75,   200,   359,
      75,   440,    76,   283,   284,   285,   286,   355,   360,   563,
     670,   259,   704,   220,   307,   378,   361,   362,   178,   264,
     223,   364,   370,   441,   308,   363,   611,   181,   182,   365,
     577,   203,   285,   286,   264,   321,   379,   116,   117,   581,
     380,   118,   119,   222,   128,   718,   225,   634,   205,   227,
     261,   515,   268,   291,   547,   299,   206,   207,   547,   301,
     311,   295,   313,   703,   447,   316,   259,   318,   634,   320,
     326,   330,   430,   473,   555,   557,   448,   335,   241,   559,
     678,   336,   169,   253,   173,   120,   294,   121,   177,   122,
     350,   123,   246,   180,   643,   644,   228,   594,   595,   596,
     597,   190,   169,   129,   600,   124,   627,   207,   276,   327,
     305,   277,   351,   641,   642,   643,   644,   634,   616,   352,
     635,   715,   207,   547,   726,   207,   129,   366,   624,   438,
     439,   195,   367,   345,   377,   346,   332,   347,   698,   348,
     373,   374,   375,   204,   376,   381,   648,   211,   213,   215,
     382,   513,   282,   283,   284,   285,   286,   353,   386,   585,
     524,   640,   641,   642,   643,   644,   526,   211,   229,   230,
     213,   215,   264,   405,   406,   425,   547,   431,   432,   433,
     445,   453,   455,   456,   457,   464,   714,   672,   216,   217,
     218,   219,   603,   465,   471,   476,   480,   481,   384,   493,
     525,   545,   551,   552,   562,   578,   580,   582,   583,   625,
     231,   232,   604,   216,   217,   218,   219,   617,   242,   608,
     618,   247,   619,    75,   266,   428,   626,   437,   437,   437,
     646,   183,   183,   183,   647,   649,   266,   705,   659,   660,
     292,   435,   435,   435,   712,   663,   665,   266,   611,   669,
     306,   671,   673,    75,    75,   675,   676,   266,   695,   697,
     696,   699,   700,   706,   701,   717,   710,   719,   711,   720,
     328,   266,   723,   331,   727,   724,   334,   725,   728,   210,
     212,   214,   212,   731,   733,   734,   664,   735,   729,   730,
     736,   737,   738,   201,   732,   566,   605,   739,   266,   210,
     212,   212,   212,   214,   212,   607,   569,   233,   253,   192,
     579,   613,   661,   266,   243,   244,   186,   521,     0,     0,
     509,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     387,     0,     0,     0,     0,     0,     0,     0,   407,   408,
     409,   410,   411,   412,   413,   414,   415,   416,   417,   418,
     419,   420,   421,   422,   423,   424,     0,    75,     0,     0,
      75,     0,     0,     0,     0,     0,   650,     0,     0,     0,
       0,   588,     0,    75,     0,   115,   568,   444,     0,     0,
       0,     0,   454,     0,   662,   270,   271,   272,   273,   274,
     275,     0,   276,     0,    75,   277,   278,   279,     0,    75,
       0,     0,     0,    75,     0,     0,   483,     0,   485,     0,
     487,     0,   489,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   280,   281,   282,   283,   284,   285,
     286,   516,   517,   518,   519,   702,   520,   522,     0,     0,
     523,   266,     0,     0,     0,     0,   527,   528,   529,   530,
     531,   532,   533,   534,   535,   536,   537,   538,   539,   540,
     541,   542,   543,     0,   544,    75,     0,     0,     0,    75,
     628,    75,    75,   615,   463,     0,     0,     0,     0,     0,
       0,     0,    75,     0,     0,     0,     0,   129,     0,     0,
     482,     0,   484,     0,   486,     0,   488,     0,   560,   561,
      75,     0,     0,     0,     0,     0,     0,     0,   322,     0,
       0,     0,     0,     0,     0,   573,   573,   573,   573,   508,
     508,   510,   511,     0,     0,   296,     0,     0,     0,     0,
      75,     0,   668,     0,    75,   574,   575,   576,     0,     0,
       0,    75,     0,     0,   323,     0,     0,     0,     0,     0,
       0,   593,   270,   271,   272,   273,   274,   275,     0,   276,
       0,     0,   277,   278,   279,     0,     0,     0,   115,   270,
     271,   272,   273,   274,   275,     0,   276,     0,     0,   277,
     278,   279,     0,   523,     0,     0,     0,    75,     0,     0,
       0,    75,     0,     0,     0,     0,     0,     0,    75,     0,
       0,   280,   281,   282,   283,   284,   285,   286,   324,     0,
       0,   571,   571,   571,   571,     0,   115,     0,   280,   281,
     282,   283,   284,   285,   286,   297,     0,     0,   442,    75,
       0,    75,     0,   586,   587,     0,     0,     0,     0,     0,
       0,     0,    75,    75,     0,   592,     0,     0,    75,     0,
       0,   598,     0,   599,     0,     0,     0,   601,   602,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   270,   271,   272,   273,   274,   275,     0,   276,
       0,   674,   277,   278,   279,     0,   573,   573,   573,   573,
     573,   573,   573,   573,   573,   573,   573,   573,   573,   573,
     573,   573,     0,     0,     0,   679,   680,   681,   682,   683,
     684,   685,   686,   687,   688,   689,   690,   691,   692,   693,
     694,   280,   281,   282,   283,   284,   285,   286,   443,     0,
       0,   707,     0,     0,     0,     0,     0,   622,     0,     0,
       0,   651,   652,   653,   654,     0,     0,   655,   656,   657,
     658,     0,   573,     0,     0,     0,     0,   623,     0,     0,
       0,     0,     0,     0,     0,   270,   271,   272,   273,   274,
     275,   713,   276,     0,     0,   277,   278,   279,     0,     0,
       0,     0,   571,   571,   571,   571,   571,   571,   571,   571,
     571,   571,   571,   571,   571,   571,   571,   571,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   598,   280,   281,   282,   283,   284,   285,
     286,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   571,     0,
       0,   175,     0,   716,   132,   133,     1,   134,   135,    88,
     136,   137,   138,   139,   140,   141,    89,    10,    90,    91,
      12,    92,    93,    94,    95,    17,    18,    96,    97,    21,
      98,    23,    24,    99,   100,   101,   102,    28,     0,    30,
      31,   103,   104,   105,   106,     0,     0,     0,     0,     0,
       0,   144,     0,    36,    37,     0,     0,     0,   145,    39,
     146,    41,   147,    43,   148,    45,    46,    47,    48,    49,
      50,    51,    52,    53,     0,    54,    55,    56,   149,    58,
       0,     0,    59,   150,    61,    62,   108,   109,   110,   111,
       0,     0,     0,   112,     0,     0,     0,   151,   152,     0,
       0,   176,     0,   172,     0,   154,   248,   249,     1,   250,
     251,    88,   136,   137,   138,   139,   140,   141,    89,    10,
      90,    91,    12,    92,    93,    94,    95,    17,    18,    96,
      97,    21,    98,    23,    24,    99,   100,   101,   102,    28,
       0,    30,    31,   103,   104,   105,   106,     0,     0,     0,
       0,     0,     0,   144,     0,    36,    37,     0,     0,     0,
     145,    39,   146,    41,   147,    43,   148,    45,    46,    47,
      48,    49,    50,    51,    52,    53,     0,    54,    55,    56,
     149,    58,     0,     0,    59,   150,    61,    62,   108,   109,
     110,   111,     0,     0,     0,   112,     0,     0,     0,   151,
     152,     0,     0,     0,     0,   172,     0,   154,     0,   252,
     132,   133,     1,   134,   135,    88,   136,   137,   138,   139,
     140,   141,    89,    10,    90,    91,    12,    92,    93,    94,
      95,    17,    18,    96,    97,    21,    98,   269,    24,    99,
     100,   101,   102,    28,     0,    30,    31,   103,   104,   105,
     106,   270,   271,   272,   273,   274,   275,   144,   276,    36,
      37,   277,   278,   279,   145,    39,   146,    41,   147,    43,
     148,    45,    46,    47,    48,    49,    50,    51,    52,    53,
       0,    54,    55,    56,   149,    58,     0,     0,    59,   150,
      61,    62,   108,   109,   110,   111,     0,     0,     0,   112,
     280,   281,   282,   283,   284,   285,   286,     0,   287,   172,
       0,   154,   132,   133,     1,   134,   135,    88,   136,   137,
     138,   139,   140,   141,    89,    10,    90,    91,    12,    92,
      93,    94,    95,    17,   302,    96,    97,    21,    98,    23,
      24,    99,   100,   101,   102,    28,     0,    30,    31,   103,
     104,   105,   106,   270,   271,   272,   273,   274,   275,   144,
     276,   303,   304,   277,   278,   279,   145,    39,   146,    41,
     147,    43,   148,    45,    46,    47,    48,    49,    50,    51,
      52,    53,     0,    54,    55,    56,   149,    58,     0,     0,
      59,   150,    61,    62,   108,   109,   110,   111,     0,     0,
       0,   112,   280,   281,   282,   283,   284,   285,   286,     0,
     287,   172,     0,   154,   132,   133,     1,   134,   135,    88,
     136,   137,   138,   139,   140,   141,    89,    10,    90,    91,
      12,    92,    93,    94,    95,    17,    18,    96,    97,    21,
      98,    23,    24,    99,   100,   101,   102,    28,     0,   314,
      31,   103,   104,   105,   106,   270,   271,   272,   273,   274,
     275,   144,   276,    36,    37,   277,   278,   279,   145,    39,
     146,    41,   147,    43,   148,    45,    46,    47,    48,    49,
      50,    51,    52,    53,     0,    54,    55,    56,   149,    58,
       0,     0,    59,   150,    61,    62,   108,   109,   110,   111,
       0,     0,     0,   112,   280,   281,   282,   283,   284,   285,
     286,     0,   287,   172,     0,   154,   132,   133,     1,   134,
     135,    88,   136,   137,   138,   139,   140,   141,    89,    10,
      90,    91,    12,    92,    93,    94,    95,    17,    18,    96,
      97,    21,    98,    23,    24,    99,   100,   101,   102,    28,
       0,    30,    31,   103,   104,   105,   106,   270,   271,   272,
     273,   274,   275,   144,   276,    36,    37,   277,   278,   279,
     145,    39,   146,    41,   147,    43,   148,    45,    46,    47,
      48,    49,    50,    51,    52,    53,     0,    54,    55,    56,
     149,    58,     0,     0,    59,   150,    61,    62,   108,   109,
     110,   111,     0,     0,     0,   112,   280,   281,   282,   283,
     284,   285,   286,     0,   287,   172,     0,   154,   132,   133,
       1,   134,   135,    88,   136,   137,   138,   139,   140,   141,
      89,    10,    90,    91,    12,    92,    93,    94,    95,    17,
      18,    96,    97,    21,    98,   354,    24,    99,   100,   101,
     102,    28,     0,    30,    31,   103,   104,   105,   106,   270,
     271,   272,   273,   274,   275,   144,   276,    36,    37,   277,
     278,   279,   145,    39,   146,    41,   147,    43,   148,    45,
      46,    47,    48,    49,    50,    51,    52,    53,     0,    54,
      55,    56,   149,    58,     0,     0,    59,   150,    61,    62,
     108,   109,   110,   111,     0,     0,     0,   112,   280,   281,
     282,   283,   284,   285,   286,     0,     0,   172,     0,   154,
     132,   133,     1,   134,   135,    88,   136,   137,   138,   139,
     140,   141,    89,    10,    90,    91,    12,    92,    93,    94,
      95,    17,    18,    96,    97,    21,    98,    23,    24,    99,
     100,   101,   102,    28,     0,    30,    31,   103,   104,   105,
     106,     0,     0,     0,     0,     0,     0,   144,     0,    36,
      37,     0,     0,     0,   145,   494,   146,   495,   147,   496,
     148,   497,    46,    47,    48,    49,    50,    51,    52,   498,
     499,   500,   501,    56,   149,    58,   502,   503,   504,   505,
      61,    62,   108,   109,   110,   111,     0,     0,     0,   112,
       0,     0,     0,   151,   152,     0,     0,     0,     0,   172,
       0,   154,   132,   133,     1,   134,   135,    88,   136,   137,
     138,   139,   140,   141,    89,    10,    90,    91,    12,    92,
      93,    94,    95,    17,    18,    96,    97,    21,    98,    23,
      24,    99,   100,   101,   102,    28,     0,    30,    31,   103,
     104,   105,   106,     0,     0,   202,     0,     0,     0,   144,
       0,    36,    37,     0,     0,     0,   145,    39,   146,    41,
     147,    43,   148,    45,    46,    47,    48,    49,    50,    51,
      52,    53,     0,    54,    55,    56,   149,    58,     0,     0,
      59,   150,    61,    62,   108,   109,   110,   111,     0,     0,
       0,   112,     0,     0,     0,   151,   152,     0,     0,     0,
       0,   153,     0,   154,   132,   133,     1,   134,   135,    88,
     136,   137,   138,   139,   140,   141,    89,    10,    90,    91,
      12,    92,    93,    94,    95,    17,    18,    96,    97,    21,
      98,    23,    24,    99,   100,   101,   102,    28,     0,    30,
      31,   103,   104,   105,   106,     0,     0,     0,     0,     0,
       0,   144,     0,    36,    37,     0,     0,     0,   145,    39,
     146,    41,   147,    43,   148,    45,    46,    47,    48,    49,
      50,    51,    52,    53,     0,    54,    55,    56,   149,    58,
       0,     0,    59,   150,    61,    62,   108,   109,   110,   111,
       0,     0,     0,   112,     0,     0,     0,   151,   152,     0,
       0,     0,     0,   172,   245,   154,   132,   133,     1,   134,
     135,    88,   136,   137,   138,   139,   140,   141,    89,    10,
      90,    91,    12,    92,    93,    94,    95,    17,    18,    96,
      97,    21,    98,    23,    24,    99,   100,   101,   102,    28,
       0,    30,    31,   103,   104,   105,   106,     0,     0,     0,
       0,     0,     0,   144,     0,    36,    37,     0,     0,     0,
     145,    39,   146,    41,   147,    43,   148,    45,    46,    47,
      48,    49,    50,    51,    52,    53,     0,    54,    55,    56,
     149,    58,     0,     0,    59,   150,    61,    62,   108,   109,
     110,   111,     0,     0,     0,   112,     0,     0,     0,   151,
     152,     0,     0,     0,     0,   172,   333,   154,   132,   133,
       1,   134,   135,    88,   136,   137,   138,   139,   140,   141,
      89,    10,    90,    91,    12,    92,    93,    94,    95,    17,
      18,    96,    97,    21,    98,    23,    24,    99,   100,   101,
     102,    28,     0,    30,    31,   103,   104,   105,   106,     0,
       0,     0,     0,     0,     0,   144,     0,    36,    37,     0,
       0,     0,   145,    39,   146,    41,   147,    43,   148,    45,
      46,    47,    48,    49,    50,    51,    52,    53,     0,    54,
      55,    56,   149,    58,     0,     0,    59,   150,    61,    62,
     108,   109,   110,   111,     0,     0,     0,   112,     0,     0,
       0,   151,   152,     0,     0,     0,     0,   172,   383,   154,
     132,   133,     1,   134,   135,    88,   136,   137,   138,   139,
     140,   141,    89,    10,    90,    91,    12,    92,    93,    94,
      95,    17,    18,    96,    97,    21,    98,    23,    24,    99,
     100,   101,   102,    28,     0,    30,    31,   103,   104,   105,
     106,     0,     0,     0,     0,     0,     0,   144,     0,    36,
      37,     0,     0,     0,   145,    39,   146,    41,   147,    43,
     148,    45,    46,    47,    48,    49,    50,    51,    52,    53,
       0,    54,    55,    56,   149,    58,     0,     0,    59,   150,
      61,    62,   108,   109,   110,   111,     0,     0,     0,   112,
       0,     0,     0,   151,   152,     0,     0,     0,     0,   172,
     514,   154,   132,   133,     1,   134,   135,    88,   136,   137,
     138,   139,   140,   141,    89,    10,    90,    91,    12,    92,
      93,    94,    95,    17,    18,    96,    97,    21,    98,    23,
      24,    99,   100,   101,   102,    28,     0,    30,    31,   103,
     104,   105,   106,     0,     0,     0,     0,     0,     0,   144,
       0,    36,    37,     0,     0,     0,   145,    39,   146,    41,
     147,    43,   148,    45,    46,    47,    48,    49,    50,    51,
      52,    53,     0,    54,    55,    56,   149,    58,     0,     0,
      59,   150,    61,    62,   108,   109,   110,   111,     0,     0,
       0,   112,     0,     0,     0,   151,   152,     0,     0,     0,
       0,   172,   584,   154,   132,   133,     1,   134,   135,    88,
     136,   137,   138,   139,   140,   141,    89,    10,    90,    91,
     142,    92,    93,    94,    95,    17,    18,    96,    97,   143,
      98,    23,    24,    99,   100,   101,   102,    28,     0,    30,
      31,   103,   104,   105,   106,     0,     0,     0,     0,     0,
       0,   144,     0,    36,    37,     0,     0,     0,   145,    39,
     146,    41,   147,    43,   148,    45,    46,    47,    48,    49,
      50,    51,    52,    53,     0,    54,    55,    56,   149,    58,
       0,     0,    59,   150,    61,    62,   108,   109,   110,   111,
       0,     0,     0,   112,     0,     0,     0,   151,   152,     0,
       0,     0,     0,   153,     0,   154,   132,   133,     1,   134,
     135,    88,   136,   137,   138,   139,   140,   141,    89,    10,
      90,    91,    12,    92,    93,    94,    95,    17,    18,    96,
      97,    21,    98,    23,    24,    99,   100,   101,   102,    28,
       0,    30,    31,   103,   104,   105,   106,     0,     0,     0,
       0,     0,     0,   144,     0,    36,    37,     0,     0,     0,
     145,    39,   146,    41,   147,    43,   148,    45,    46,    47,
      48,    49,    50,    51,    52,    53,     0,    54,    55,    56,
     149,    58,     0,     0,    59,   150,    61,    62,   108,   109,
     110,   111,     0,     0,     0,   112,     0,     0,     0,   151,
     152,     0,     0,     0,     0,   172,     0,   154,   132,   133,
       1,   134,   135,    88,   136,   137,   138,   139,   140,   141,
      89,    10,    90,    91,    12,    92,    93,    94,    95,    17,
      18,    96,    97,    21,    98,    23,    24,    99,   100,   101,
     102,    28,     0,    30,    31,   103,   104,   105,   106,     0,
       0,     0,     0,     0,     0,   144,     0,    36,    37,     0,
       0,     0,   145,    39,   146,    41,   147,    43,   148,    45,
      46,    47,    48,    49,    50,    51,    52,    53,     0,    54,
      55,    56,   149,    58,     0,     0,    59,   150,    61,    62,
     108,   109,   110,   111,     0,     0,     0,   112,     0,     0,
       0,   151,   152,     0,     0,     0,     0,   153,     0,   154,
     132,   133,     1,   134,   135,    88,   136,   137,   138,   139,
     140,   141,    89,    10,    90,    91,    12,    92,    93,    94,
      95,    17,    18,    96,    97,    21,    98,    23,    24,    99,
     100,   101,   102,    28,     0,    30,    31,   103,   104,   105,
     106,     0,     0,     0,     0,     0,     0,   144,     0,    36,
      37,     0,     0,     0,   145,    39,   146,    41,   147,    43,
     148,    45,    46,    47,    48,    49,    50,    51,    52,    53,
       0,    54,    55,    56,   149,    58,     0,     0,    59,    60,
      61,    62,   108,   109,   110,   111,     0,     0,     0,   112,
       0,     0,     0,   151,   152,     0,     0,     0,     0,   208,
       0,   154,   132,   133,     1,   134,   135,    88,   136,   137,
     138,   139,   140,   141,    89,    10,    90,    91,    12,    92,
      93,    94,    95,    17,    18,    96,    97,    21,    98,    23,
      24,    99,   100,   101,   102,    28,     0,    30,    31,   103,
     104,   105,   106,     0,     0,     0,     0,     0,     0,   144,
       0,    36,    37,     0,     0,     0,   145,    39,   146,    41,
     147,    43,   148,    45,    46,    47,    48,    49,    50,    51,
      52,    53,     0,    54,    55,    56,   149,    58,     0,     0,
      59,    60,    61,    62,   108,   109,   110,   111,     0,     0,
       0,   112,     0,     0,     0,   151,   152,     0,     0,     0,
       0,   172,     0,   154,   132,   133,     1,   134,   135,    88,
     136,   137,   138,   139,   140,   141,    89,    10,    90,    91,
      12,    92,    93,    94,    95,    17,    18,    96,    97,    21,
      98,    23,    24,    99,   100,   101,   102,    28,     0,    30,
      31,   103,   104,   105,   106,     0,     0,     0,     0,     0,
       0,   144,     0,    36,    37,     0,     0,     0,   145,    39,
     146,    41,   147,    43,   148,    45,    46,    47,    48,    49,
      50,    51,    52,   458,     0,   459,    55,    56,   149,    58,
       0,     0,   460,   461,    61,    62,   108,   109,   110,   111,
       0,     0,     0,   112,     0,     0,     0,   151,   152,     0,
       0,     0,     0,   172,     0,   154,   132,   133,     1,   134,
     135,    88,   136,   137,   138,   139,   140,   141,    89,    10,
      90,    91,    12,    92,    93,    94,    95,    17,    18,    96,
      97,    21,    98,    23,    24,    99,   100,   101,   102,    28,
       0,    30,    31,   103,   104,   105,   106,     0,     0,     0,
       0,     0,     0,   144,     0,    36,    37,     0,     0,     0,
     145,    39,   146,    41,   147,    43,   148,    45,    46,    47,
      48,    49,    50,    51,    52,   498,     0,   500,    55,    56,
     149,    58,     0,     0,   504,   505,    61,    62,   108,   109,
     110,   111,     0,     0,     0,   112,     0,     0,     0,   151,
     152,     0,     0,     0,     0,   172,     0,   154,   248,   249,
       1,   250,   251,    88,   136,   137,   138,   139,   140,   141,
      89,    10,    90,    91,    12,    92,    93,    94,    95,    17,
      18,    96,    97,    21,    98,    23,    24,    99,   100,   101,
     102,    28,     0,    30,    31,   103,   104,   105,   106,     0,
       0,     0,     0,     0,     0,   144,     0,    36,    37,     0,
       0,     0,   145,    39,   146,    41,   147,    43,   148,    45,
      46,    47,    48,    49,    50,    51,    52,    53,     0,    54,
      55,    56,   149,    58,     0,     0,    59,   150,    61,    62,
     108,   109,   110,   111,     0,     0,     0,   112,     0,     0,
       0,   151,   152,     0,     0,     0,     0,   172,     0,   154,
     132,   133,     1,   134,   135,    88,   136,   137,   138,   139,
     140,   141,    89,    10,    90,    91,    12,    92,    93,    94,
      95,    17,    18,    96,    97,    21,    98,    23,    24,    99,
     100,   101,   102,    28,     0,    30,    31,   103,   104,   105,
     106,     0,     0,     0,     0,     0,     0,   144,     0,    36,
      37,     0,     0,     0,   145,    39,   146,    41,   147,    43,
     148,    45,    46,    47,    48,    49,    50,    51,    52,    53,
       0,    54,    55,    56,   149,    58,     0,     0,    59,   150,
      61,    62,   108,   109,   110,   111,     0,     0,     0,   112,
       0,     0,     0,     0,     0,     0,     0,     0,   262,   172,
       0,   154,   132,   133,     1,   134,   135,    88,   136,   137,
     138,   139,   140,   141,    89,    10,    90,    91,    12,    92,
      93,    94,    95,    17,    18,    96,    97,    21,    98,    23,
      24,    99,   100,   101,   102,    28,     0,    30,    31,   103,
     104,   105,   106,     0,     0,     0,     0,     0,     0,   144,
       0,    36,    37,     0,     0,     0,   145,    39,   146,    41,
     147,    43,   148,    45,    46,    47,    48,    49,    50,    51,
      52,    53,     0,    54,    55,    56,   149,    58,     0,     0,
      59,   150,    61,    62,   108,   109,   110,   111,     0,     0,
       0,   112,     0,     0,     0,   426,     0,     0,     0,     0,
       1,   172,     0,   154,     3,     4,     5,     6,     7,     8,
       9,    10,     0,    11,    12,    13,    14,    15,    16,    17,
      18,     0,    20,    21,    22,    23,    24,    25,    26,    27,
       0,    28,    29,    30,    31,     0,    33,    34,    35,     0,
       0,     0,     0,     0,     0,   474,     0,    36,    37,     0,
       0,     0,    38,    39,    40,    41,    42,    43,    44,    45,
      46,    47,    48,    49,    50,    51,    52,    53,   477,    54,
      55,    56,    57,    58,     0,     0,    59,    60,    61,    62,
      63,    64,     0,     0,    66,     0,     0,    67,     0,   270,
     271,   272,   273,   274,   275,   427,   276,     0,     0,   277,
     278,   279,   564,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   270,   271,   272,   273,   274,   275,     0,   276,
       0,     0,   277,   278,   279,   620,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   280,   281,
     282,   283,   284,   285,   286,   475,   270,   271,   272,   273,
     274,   275,     0,   276,     0,     0,   277,   278,   279,   708,
       0,   280,   281,   282,   283,   284,   285,   286,   478,   270,
     271,   272,   273,   274,   275,     0,   276,     0,     0,   277,
     278,   279,   721,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   280,   281,   282,   283,   284,
     285,   286,   565,   270,   271,   272,   273,   274,   275,     0,
     276,     0,     0,   277,   278,   279,     0,     0,   280,   281,
     282,   283,   284,   285,   286,   621,   270,   271,   272,   273,
     274,   275,     0,   276,     0,     0,   277,   278,   279,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   280,   281,   282,   283,   284,   285,   286,   709,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   280,   281,   282,   283,   284,
     285,   286,   722,     1,     0,     0,     2,     3,     4,     5,
       6,     7,     8,     9,    10,     0,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,     0,    28,    29,    30,    31,    32,    33,
      34,    35,     0,     0,     0,     0,     0,     0,     0,     0,
      36,    37,     0,     0,     0,    38,    39,    40,    41,    42,
      43,    44,    45,    46,    47,    48,    49,    50,    51,    52,
      53,     0,    54,    55,    56,    57,    58,     0,     0,    59,
      60,    61,    62,    63,    64,    65,     0,    66,     0,     0,
      67,     0,     0,     0,     0,     1,     0,     0,    68,     3,
       4,     5,     6,     7,     8,     9,    10,     0,    11,    12,
      13,    14,    15,    16,    17,    18,     0,    20,    21,    22,
      23,    24,    25,    26,    27,     0,    28,    29,    30,    31,
       0,    33,    34,    35,     0,     0,     0,     0,     0,     0,
       0,     0,    36,    37,     0,     0,     0,    38,    39,    40,
      41,    42,    43,    44,    45,    46,    47,    48,    49,    50,
      51,    52,    53,     0,    54,    55,    56,    57,    58,     0,
       0,    59,    60,    61,    62,    63,    64,     0,     0,    66,
       0,     0,    67,     0,     0,     0,     0,     1,     0,     0,
     466,     3,     4,     5,     6,     7,     8,     9,    10,     0,
      11,    12,    13,    14,    15,    16,    17,    18,     0,    20,
      21,    22,    23,    24,    25,    26,    27,     0,    28,    29,
      30,    31,     0,    33,    34,    35,     0,     0,     0,     0,
       0,     0,     0,     0,    36,    37,     0,     0,     0,    38,
      39,    40,    41,    42,    43,    44,    45,    46,    47,    48,
      49,    50,    51,    52,    53,     0,    54,    55,    56,    57,
      58,     0,     0,    59,    60,    61,    62,    63,    64,     0,
       0,    66,     0,     0,    67,     0,     0,     0,     0,     1,
       0,     0,   614,     3,     4,     5,     6,     7,     8,     9,
      10,     0,    11,    12,    13,    14,    15,    16,    17,    18,
       0,    20,    21,    22,    23,    24,    25,    26,    27,     0,
      28,    29,    30,    31,     0,    33,    34,    35,     0,     0,
       0,     0,     0,     0,     0,     0,    36,    37,     0,     0,
       0,    38,    39,    40,    41,    42,    43,    44,    45,    46,
      47,    48,    49,    50,    51,    52,    53,     0,    54,    55,
      56,    57,    58,     0,     0,    59,    60,    61,    62,    63,
      64,     0,     0,    66,     0,     0,    67,     0,     0,     0,
       0,     1,     0,     0,   667,     3,     4,     5,     6,     7,
       8,     9,    10,     0,    11,    12,    13,    14,    15,    16,
      17,    18,     0,    20,    21,    22,    23,    24,    25,    26,
      27,     0,    28,    29,    30,    31,     0,    33,    34,    35,
       0,     0,     0,     0,     0,     0,     0,     0,    36,    37,
       0,     0,     0,    38,    39,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    51,    52,    53,     0,
      54,    55,    56,    57,    58,     0,     0,    59,    60,    61,
      62,    63,    64,     0,     0,     0,     0,     0,    67,     0,
       0,     0,     0,     0,     1,     0,   546,    88,     3,     4,
       5,     6,     7,     8,    89,    10,    90,    91,    12,    92,
      93,    94,    95,    17,    18,    96,    97,    21,    98,    23,
      24,    99,   100,   101,   102,    28,     0,    30,    31,   103,
     104,   105,   106,     0,     0,     0,     0,     0,     0,     0,
       0,    36,    37,     0,     0,     0,    38,    39,    40,    41,
      42,    43,    44,    45,    46,    47,    48,    49,    50,    51,
      52,    53,     0,    54,    55,    56,   107,    58,     0,     0,
      59,    60,    61,    62,   108,   109,   110,   111,     0,     1,
       0,   112,    88,     3,     4,     5,     6,     7,     8,    89,
      10,    90,    91,    12,    92,    93,    94,    95,    17,    18,
      96,    97,    21,    98,    23,    24,    99,   100,   101,   102,
      28,     0,    30,    31,   103,   104,   105,   106,     0,     0,
       0,     0,     0,     0,     0,     0,    36,    37,     0,     0,
       0,    38,    39,    40,    41,    42,    43,    44,    45,    46,
      47,    48,    49,    50,    51,    52,    53,     0,    54,    55,
      56,    57,    58,     0,     0,    59,    60,    61,    62,   108,
     109,   110,   111,     0,     1,     0,   112,    88,     3,     4,
       5,     6,     7,     8,    89,    10,    90,    91,    12,    92,
      93,    94,    95,    17,    18,    96,    97,    21,    98,    23,
      24,    99,   100,   101,   102,    28,     0,    30,    31,   103,
     104,   105,   106,     0,     0,     0,     0,     0,     0,     0,
       0,    36,    37,     0,     0,     0,    38,    39,    40,    41,
      42,    43,    44,    45,   234,   235,   236,   237,   238,    51,
     239,    53,     0,    54,    55,   240,   107,    58,     0,     0,
      59,    60,    61,    62,   108,   109,   110,   111,     0,     1,
       0,   112,    88,   136,   137,     5,     6,   140,   141,    89,
      10,    90,    91,    12,    92,    93,    94,    95,    17,    18,
      96,    97,    21,    98,    23,    24,    99,   100,   101,   102,
      28,     0,    30,    31,   103,   104,   105,   106,     0,     0,
       0,     0,     0,     0,     0,     0,    36,    37,     0,     0,
       0,   145,    39,   146,    41,   147,    43,   148,    45,    46,
      47,    48,    49,    50,    51,    52,    53,     0,    54,    55,
      56,   434,    58,     0,     0,    59,    60,    61,    62,   108,
     109,   110,   111,     1,     0,     0,   112,     3,     4,     5,
       6,     7,     8,     9,    10,     0,    11,    12,    13,    14,
      15,     0,    17,    18,     0,    20,    21,    22,    23,    24,
      25,   100,    27,     0,    28,     0,    30,    31,     0,    33,
      34,    35,     0,     0,     0,     0,     0,     0,     0,     0,
      36,    37,     0,     0,     0,    38,    39,    40,    41,    42,
      43,    44,    45,    46,    47,    48,    49,    50,    51,    52,
      53,     0,    54,    55,    56,    57,    58,   337,     0,    59,
      60,    61,    62,   338,    64,     0,     0,     0,     0,     0,
      67,   270,   271,   272,   273,   274,   275,     0,   276,   339,
       0,   277,   278,   279,     0,   340,     0,     0,     0,     0,
       0,     0,     0,   270,   271,   272,   273,   274,   275,     0,
     276,     0,     0,   277,   278,   279,     0,     0,     0,     0,
       0,     0,     0,   341,     0,     0,     0,     0,     0,   342,
     280,   281,   282,   283,   284,   285,   286,   270,   271,   272,
     273,   274,   275,     0,   276,   343,     0,   277,   278,   279,
       0,   344,   280,   281,   282,   283,   284,   285,   286,   270,
     271,   272,   273,   274,   275,     0,   276,     0,     0,   277,
     278,   279,     0,     0,     0,     0,     0,     0,     0,   589,
       0,     0,     0,     0,     0,     0,   280,   281,   282,   283,
     284,   285,   286,   270,   271,   272,   273,   274,   275,     0,
     276,   590,     0,   277,   278,   279,     0,     0,   280,   281,
     282,   283,   284,   285,   286,   270,   271,   272,   273,   274,
     275,     0,   276,     0,     0,   277,   278,   279,     0,     0,
       0,     0,     0,     0,     0,   591,     0,     0,     0,     0,
       0,     0,   280,   281,   282,   283,   284,   285,   286,   270,
     271,   272,   273,   274,   275,     0,   276,   645,     0,   277,
     278,   279,     0,     0,   280,   281,   282,   283,   284,   285,
     286,   629,   630,     0,   631,   632,   633,     0,   634,     0,
       0,   635,   636,   637,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   293,     0,   280,   281,
     282,   283,   284,   285,   286,   270,   271,   272,   273,   274,
     275,     0,   276,     0,     0,   277,   278,   279,     0,     0,
     638,   639,   640,   641,   642,   643,   644,   270,   271,   272,
     273,   274,   275,     0,   276,     0,     0,   277,   278,   279,
     270,   271,   272,   273,   274,   275,     0,   276,     0,     0,
     277,   278,   279,     0,   280,   281,   282,   283,   284,   285,
     286,   270,   271,   272,   273,   274,   275,     0,   276,     0,
       0,   277,   278,   279,     0,     0,   280,   281,   282,   283,
     284,   285,   286,     0,   371,     0,   372,     0,     0,   280,
     281,   282,   283,   284,   285,   286,     0,   479,     0,   372,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     280,   281,   282,   283,   284,   285,   286,     0,     0,     0,
     372,   388,   389,   390,   391,   392,   393,     0,   394,     0,
       0,   395,   396,   397,   388,   389,   390,   391,   392,   393,
       0,   394,     0,     0,   395,   396,   397,   270,   271,   272,
     273,   274,   275,     0,   276,     0,     0,   277,   278,   279,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     398,   399,   400,   401,   402,   403,   404,     0,   512,     0,
       0,     0,     0,   398,   399,   400,   401,   402,   403,   404,
       0,   606,     0,     0,     0,     0,   280,   281,   282,   283,
     284,   285,   286,   570,   270,   271,   272,   273,   274,   275,
       0,   276,     0,     0,   277,   278,   279,   270,   271,   272,
     273,   274,   275,     0,   276,     0,     0,   277,   278,   279,
     388,   389,   390,   391,   392,   393,     0,   394,     0,     0,
     395,   396,   397,   368,   369,     0,     0,     0,     0,     0,
       0,     0,     0,   280,   281,   282,   283,   284,   285,   286,
       0,     0,     0,     0,     0,     0,   280,   281,   282,   283,
     284,   285,   286,     0,     0,     0,     0,     0,     0,   398,
     399,   400,   401,   402,   403,   404,   629,   630,     0,   631,
     632,   633,     0,   634,     0,     0,   635,   636,   637,   270,
     271,   272,   273,     0,     0,     0,   276,     0,     0,   277,
     278,   279,   629,   630,     0,   631,     0,     0,     0,   634,
       0,     0,   635,   636,   637,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   638,   639,   640,   641,   642,
     643,   644,     0,     0,     0,     0,     0,     0,   280,   281,
     282,   283,   284,   285,   286,     0,     0,     0,     0,     0,
       0,   638,   639,   640,   641,   642,   643,   644
};

static const yytype_int16 yycheck[] =
{
       0,     2,     0,   157,     9,   446,   427,    67,   157,   259,
      15,   545,    13,     1,     1,   157,     1,    35,    19,     1,
       1,   609,     1,     1,    18,     1,    27,   169,    52,     1,
       1,    32,     1,   101,    35,     1,    27,     1,   180,     1,
       1,     1,     1,     1,     1,     1,    64,    34,   190,     1,
       1,    25,    25,   101,     9,    52,    57,    71,    31,    33,
      34,    71,   204,    64,    65,    79,   430,    67,     0,    79,
      70,    25,    70,    97,    98,    99,   100,   231,    71,   443,
     614,   103,   670,    72,    37,   107,    79,    71,    34,   231,
     101,    71,   246,    47,    47,    79,    90,    39,    40,    79,
     464,    75,    99,   100,   246,    31,   102,    10,    11,   473,
     106,    14,    15,   101,   101,   703,   101,    52,    47,   101,
     101,   371,   101,   101,   545,   101,   101,   102,   549,   101,
     101,   101,   101,   667,    89,   101,   103,   101,    52,   101,
     101,   101,   101,   101,   101,   101,   101,    31,   149,   101,
     101,    31,    14,   154,    16,    58,   174,    60,    20,    62,
     101,    64,   153,    25,    99,   100,   102,   494,   495,   496,
     497,    33,    34,   174,   501,    78,   101,   102,    52,   197,
     181,    55,   101,    97,    98,    99,   100,    52,   552,   101,
      55,   101,   102,   614,   101,   102,   197,    31,   562,   303,
     304,    63,    31,    58,   106,    60,   207,    62,   649,    64,
     107,   107,   107,    75,   107,   106,   580,   117,   118,   119,
     102,   370,    96,    97,    98,    99,   100,   228,   101,   479,
     384,    96,    97,    98,    99,   100,   385,   137,   138,   139,
     140,   141,   384,   101,    29,   101,   667,   101,   101,   101,
     101,   101,   101,   101,   101,   101,   697,   621,   120,   121,
     122,   123,   512,   323,   101,   101,    15,    15,   259,    29,
     102,   101,    18,   101,   101,    92,   101,   101,   101,    91,
     142,   143,   104,   145,   146,   147,   148,   101,   150,   104,
     101,   153,   101,   293,   157,   293,   101,   302,   303,   304,
      92,   302,   303,   304,   101,     9,   169,   671,    31,    73,
     172,   302,   303,   304,   678,   104,   104,   180,    90,   101,
     182,   101,    37,   323,   324,    91,   101,   190,    73,     9,
     101,   104,    73,    91,   104,   104,   101,    91,   101,   101,
     202,   204,   101,   205,   101,   709,   208,   711,   101,   116,
     117,   118,   119,    91,    91,    91,   606,   101,   722,   723,
      91,   101,   101,    70,   728,   445,   515,   101,   231,   136,
     137,   138,   139,   140,   141,   524,   451,   144,   379,    34,
     469,   549,   600,   246,   151,   152,    27,   379,    -1,    -1,
     367,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     262,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   270,   271,
     272,   273,   274,   275,   276,   277,   278,   279,   280,   281,
     282,   283,   284,   285,   286,   287,    -1,   427,    -1,    -1,
     430,    -1,    -1,    -1,    -1,    -1,   585,    -1,    -1,    -1,
      -1,    31,    -1,   443,    -1,   446,   447,   309,    -1,    -1,
      -1,    -1,   314,    -1,   603,    45,    46,    47,    48,    49,
      50,    -1,    52,    -1,   464,    55,    56,    57,    -1,   469,
      -1,    -1,    -1,   473,    -1,    -1,   338,    -1,   340,    -1,
     342,    -1,   344,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    94,    95,    96,    97,    98,    99,
     100,   373,   374,   375,   376,   664,   378,   379,    -1,    -1,
     382,   384,    -1,    -1,    -1,    -1,   388,   389,   390,   391,
     392,   393,   394,   395,   396,   397,   398,   399,   400,   401,
     402,   403,   404,    -1,   406,   545,    -1,    -1,    -1,   549,
     568,   551,   552,   551,   321,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   562,    -1,    -1,    -1,    -1,   568,    -1,    -1,
     337,    -1,   339,    -1,   341,    -1,   343,    -1,   440,   441,
     580,    -1,    -1,    -1,    -1,    -1,    -1,    -1,     1,    -1,
      -1,    -1,    -1,    -1,    -1,   458,   459,   460,   461,   366,
     367,   368,   369,    -1,    -1,     1,    -1,    -1,    -1,    -1,
     610,    -1,   610,    -1,   614,   459,   460,   461,    -1,    -1,
      -1,   621,    -1,    -1,    37,    -1,    -1,    -1,    -1,    -1,
      -1,   493,    45,    46,    47,    48,    49,    50,    -1,    52,
      -1,    -1,    55,    56,    57,    -1,    -1,    -1,   649,    45,
      46,    47,    48,    49,    50,    -1,    52,    -1,    -1,    55,
      56,    57,    -1,   525,    -1,    -1,    -1,   667,    -1,    -1,
      -1,   671,    -1,    -1,    -1,    -1,    -1,    -1,   678,    -1,
      -1,    94,    95,    96,    97,    98,    99,   100,   101,    -1,
      -1,   458,   459,   460,   461,    -1,   697,    -1,    94,    95,
      96,    97,    98,    99,   100,   101,    -1,    -1,     1,   709,
      -1,   711,    -1,   480,   481,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   722,   723,    -1,   492,    -1,    -1,   728,    -1,
      -1,   498,    -1,   500,    -1,    -1,    -1,   504,   505,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    45,    46,    47,    48,    49,    50,    -1,    52,
      -1,   623,    55,    56,    57,    -1,   629,   630,   631,   632,
     633,   634,   635,   636,   637,   638,   639,   640,   641,   642,
     643,   644,    -1,    -1,    -1,   629,   630,   631,   632,   633,
     634,   635,   636,   637,   638,   639,   640,   641,   642,   643,
     644,    94,    95,    96,    97,    98,    99,   100,   101,    -1,
      -1,   673,    -1,    -1,    -1,    -1,    -1,    17,    -1,    -1,
      -1,   588,   589,   590,   591,    -1,    -1,   594,   595,   596,
     597,    -1,   695,    -1,    -1,    -1,    -1,    37,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    45,    46,    47,    48,    49,
      50,   695,    52,    -1,    -1,    55,    56,    57,    -1,    -1,
      -1,    -1,   629,   630,   631,   632,   633,   634,   635,   636,
     637,   638,   639,   640,   641,   642,   643,   644,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   660,    94,    95,    96,    97,    98,    99,
     100,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   695,    -1,
      -1,     1,    -1,   700,     4,     5,     6,     7,     8,     9,
      10,    11,    12,    13,    14,    15,    16,    17,    18,    19,
      20,    21,    22,    23,    24,    25,    26,    27,    28,    29,
      30,    31,    32,    33,    34,    35,    36,    37,    -1,    39,
      40,    41,    42,    43,    44,    -1,    -1,    -1,    -1,    -1,
      -1,    51,    -1,    53,    54,    -1,    -1,    -1,    58,    59,
      60,    61,    62,    63,    64,    65,    66,    67,    68,    69,
      70,    71,    72,    73,    -1,    75,    76,    77,    78,    79,
      -1,    -1,    82,    83,    84,    85,    86,    87,    88,    89,
      -1,    -1,    -1,    93,    -1,    -1,    -1,    97,    98,    -1,
      -1,   101,    -1,   103,    -1,   105,     4,     5,     6,     7,
       8,     9,    10,    11,    12,    13,    14,    15,    16,    17,
      18,    19,    20,    21,    22,    23,    24,    25,    26,    27,
      28,    29,    30,    31,    32,    33,    34,    35,    36,    37,
      -1,    39,    40,    41,    42,    43,    44,    -1,    -1,    -1,
      -1,    -1,    -1,    51,    -1,    53,    54,    -1,    -1,    -1,
      58,    59,    60,    61,    62,    63,    64,    65,    66,    67,
      68,    69,    70,    71,    72,    73,    -1,    75,    76,    77,
      78,    79,    -1,    -1,    82,    83,    84,    85,    86,    87,
      88,    89,    -1,    -1,    -1,    93,    -1,    -1,    -1,    97,
      98,    -1,    -1,    -1,    -1,   103,    -1,   105,    -1,   107,
       4,     5,     6,     7,     8,     9,    10,    11,    12,    13,
      14,    15,    16,    17,    18,    19,    20,    21,    22,    23,
      24,    25,    26,    27,    28,    29,    30,    31,    32,    33,
      34,    35,    36,    37,    -1,    39,    40,    41,    42,    43,
      44,    45,    46,    47,    48,    49,    50,    51,    52,    53,
      54,    55,    56,    57,    58,    59,    60,    61,    62,    63,
      64,    65,    66,    67,    68,    69,    70,    71,    72,    73,
      -1,    75,    76,    77,    78,    79,    -1,    -1,    82,    83,
      84,    85,    86,    87,    88,    89,    -1,    -1,    -1,    93,
      94,    95,    96,    97,    98,    99,   100,    -1,   102,   103,
      -1,   105,     4,     5,     6,     7,     8,     9,    10,    11,
      12,    13,    14,    15,    16,    17,    18,    19,    20,    21,
      22,    23,    24,    25,    26,    27,    28,    29,    30,    31,
      32,    33,    34,    35,    36,    37,    -1,    39,    40,    41,
      42,    43,    44,    45,    46,    47,    48,    49,    50,    51,
      52,    53,    54,    55,    56,    57,    58,    59,    60,    61,
      62,    63,    64,    65,    66,    67,    68,    69,    70,    71,
      72,    73,    -1,    75,    76,    77,    78,    79,    -1,    -1,
      82,    83,    84,    85,    86,    87,    88,    89,    -1,    -1,
      -1,    93,    94,    95,    96,    97,    98,    99,   100,    -1,
     102,   103,    -1,   105,     4,     5,     6,     7,     8,     9,
      10,    11,    12,    13,    14,    15,    16,    17,    18,    19,
      20,    21,    22,    23,    24,    25,    26,    27,    28,    29,
      30,    31,    32,    33,    34,    35,    36,    37,    -1,    39,
      40,    41,    42,    43,    44,    45,    46,    47,    48,    49,
      50,    51,    52,    53,    54,    55,    56,    57,    58,    59,
      60,    61,    62,    63,    64,    65,    66,    67,    68,    69,
      70,    71,    72,    73,    -1,    75,    76,    77,    78,    79,
      -1,    -1,    82,    83,    84,    85,    86,    87,    88,    89,
      -1,    -1,    -1,    93,    94,    95,    96,    97,    98,    99,
     100,    -1,   102,   103,    -1,   105,     4,     5,     6,     7,
       8,     9,    10,    11,    12,    13,    14,    15,    16,    17,
      18,    19,    20,    21,    22,    23,    24,    25,    26,    27,
      28,    29,    30,    31,    32,    33,    34,    35,    36,    37,
      -1,    39,    40,    41,    42,    43,    44,    45,    46,    47,
      48,    49,    50,    51,    52,    53,    54,    55,    56,    57,
      58,    59,    60,    61,    62,    63,    64,    65,    66,    67,
      68,    69,    70,    71,    72,    73,    -1,    75,    76,    77,
      78,    79,    -1,    -1,    82,    83,    84,    85,    86,    87,
      88,    89,    -1,    -1,    -1,    93,    94,    95,    96,    97,
      98,    99,   100,    -1,   102,   103,    -1,   105,     4,     5,
       6,     7,     8,     9,    10,    11,    12,    13,    14,    15,
      16,    17,    18,    19,    20,    21,    22,    23,    24,    25,
      26,    27,    28,    29,    30,    31,    32,    33,    34,    35,
      36,    37,    -1,    39,    40,    41,    42,    43,    44,    45,
      46,    47,    48,    49,    50,    51,    52,    53,    54,    55,
      56,    57,    58,    59,    60,    61,    62,    63,    64,    65,
      66,    67,    68,    69,    70,    71,    72,    73,    -1,    75,
      76,    77,    78,    79,    -1,    -1,    82,    83,    84,    85,
      86,    87,    88,    89,    -1,    -1,    -1,    93,    94,    95,
      96,    97,    98,    99,   100,    -1,    -1,   103,    -1,   105,
       4,     5,     6,     7,     8,     9,    10,    11,    12,    13,
      14,    15,    16,    17,    18,    19,    20,    21,    22,    23,
      24,    25,    26,    27,    28,    29,    30,    31,    32,    33,
      34,    35,    36,    37,    -1,    39,    40,    41,    42,    43,
      44,    -1,    -1,    -1,    -1,    -1,    -1,    51,    -1,    53,
      54,    -1,    -1,    -1,    58,    59,    60,    61,    62,    63,
      64,    65,    66,    67,    68,    69,    70,    71,    72,    73,
      74,    75,    76,    77,    78,    79,    80,    81,    82,    83,
      84,    85,    86,    87,    88,    89,    -1,    -1,    -1,    93,
      -1,    -1,    -1,    97,    98,    -1,    -1,    -1,    -1,   103,
      -1,   105,     4,     5,     6,     7,     8,     9,    10,    11,
      12,    13,    14,    15,    16,    17,    18,    19,    20,    21,
      22,    23,    24,    25,    26,    27,    28,    29,    30,    31,
      32,    33,    34,    35,    36,    37,    -1,    39,    40,    41,
      42,    43,    44,    -1,    -1,    47,    -1,    -1,    -1,    51,
      -1,    53,    54,    -1,    -1,    -1,    58,    59,    60,    61,
      62,    63,    64,    65,    66,    67,    68,    69,    70,    71,
      72,    73,    -1,    75,    76,    77,    78,    79,    -1,    -1,
      82,    83,    84,    85,    86,    87,    88,    89,    -1,    -1,
      -1,    93,    -1,    -1,    -1,    97,    98,    -1,    -1,    -1,
      -1,   103,    -1,   105,     4,     5,     6,     7,     8,     9,
      10,    11,    12,    13,    14,    15,    16,    17,    18,    19,
      20,    21,    22,    23,    24,    25,    26,    27,    28,    29,
      30,    31,    32,    33,    34,    35,    36,    37,    -1,    39,
      40,    41,    42,    43,    44,    -1,    -1,    -1,    -1,    -1,
      -1,    51,    -1,    53,    54,    -1,    -1,    -1,    58,    59,
      60,    61,    62,    63,    64,    65,    66,    67,    68,    69,
      70,    71,    72,    73,    -1,    75,    76,    77,    78,    79,
      -1,    -1,    82,    83,    84,    85,    86,    87,    88,    89,
      -1,    -1,    -1,    93,    -1,    -1,    -1,    97,    98,    -1,
      -1,    -1,    -1,   103,   104,   105,     4,     5,     6,     7,
       8,     9,    10,    11,    12,    13,    14,    15,    16,    17,
      18,    19,    20,    21,    22,    23,    24,    25,    26,    27,
      28,    29,    30,    31,    32,    33,    34,    35,    36,    37,
      -1,    39,    40,    41,    42,    43,    44,    -1,    -1,    -1,
      -1,    -1,    -1,    51,    -1,    53,    54,    -1,    -1,    -1,
      58,    59,    60,    61,    62,    63,    64,    65,    66,    67,
      68,    69,    70,    71,    72,    73,    -1,    75,    76,    77,
      78,    79,    -1,    -1,    82,    83,    84,    85,    86,    87,
      88,    89,    -1,    -1,    -1,    93,    -1,    -1,    -1,    97,
      98,    -1,    -1,    -1,    -1,   103,   104,   105,     4,     5,
       6,     7,     8,     9,    10,    11,    12,    13,    14,    15,
      16,    17,    18,    19,    20,    21,    22,    23,    24,    25,
      26,    27,    28,    29,    30,    31,    32,    33,    34,    35,
      36,    37,    -1,    39,    40,    41,    42,    43,    44,    -1,
      -1,    -1,    -1,    -1,    -1,    51,    -1,    53,    54,    -1,
      -1,    -1,    58,    59,    60,    61,    62,    63,    64,    65,
      66,    67,    68,    69,    70,    71,    72,    73,    -1,    75,
      76,    77,    78,    79,    -1,    -1,    82,    83,    84,    85,
      86,    87,    88,    89,    -1,    -1,    -1,    93,    -1,    -1,
      -1,    97,    98,    -1,    -1,    -1,    -1,   103,   104,   105,
       4,     5,     6,     7,     8,     9,    10,    11,    12,    13,
      14,    15,    16,    17,    18,    19,    20,    21,    22,    23,
      24,    25,    26,    27,    28,    29,    30,    31,    32,    33,
      34,    35,    36,    37,    -1,    39,    40,    41,    42,    43,
      44,    -1,    -1,    -1,    -1,    -1,    -1,    51,    -1,    53,
      54,    -1,    -1,    -1,    58,    59,    60,    61,    62,    63,
      64,    65,    66,    67,    68,    69,    70,    71,    72,    73,
      -1,    75,    76,    77,    78,    79,    -1,    -1,    82,    83,
      84,    85,    86,    87,    88,    89,    -1,    -1,    -1,    93,
      -1,    -1,    -1,    97,    98,    -1,    -1,    -1,    -1,   103,
     104,   105,     4,     5,     6,     7,     8,     9,    10,    11,
      12,    13,    14,    15,    16,    17,    18,    19,    20,    21,
      22,    23,    24,    25,    26,    27,    28,    29,    30,    31,
      32,    33,    34,    35,    36,    37,    -1,    39,    40,    41,
      42,    43,    44,    -1,    -1,    -1,    -1,    -1,    -1,    51,
      -1,    53,    54,    -1,    -1,    -1,    58,    59,    60,    61,
      62,    63,    64,    65,    66,    67,    68,    69,    70,    71,
      72,    73,    -1,    75,    76,    77,    78,    79,    -1,    -1,
      82,    83,    84,    85,    86,    87,    88,    89,    -1,    -1,
      -1,    93,    -1,    -1,    -1,    97,    98,    -1,    -1,    -1,
      -1,   103,   104,   105,     4,     5,     6,     7,     8,     9,
      10,    11,    12,    13,    14,    15,    16,    17,    18,    19,
      20,    21,    22,    23,    24,    25,    26,    27,    28,    29,
      30,    31,    32,    33,    34,    35,    36,    37,    -1,    39,
      40,    41,    42,    43,    44,    -1,    -1,    -1,    -1,    -1,
      -1,    51,    -1,    53,    54,    -1,    -1,    -1,    58,    59,
      60,    61,    62,    63,    64,    65,    66,    67,    68,    69,
      70,    71,    72,    73,    -1,    75,    76,    77,    78,    79,
      -1,    -1,    82,    83,    84,    85,    86,    87,    88,    89,
      -1,    -1,    -1,    93,    -1,    -1,    -1,    97,    98,    -1,
      -1,    -1,    -1,   103,    -1,   105,     4,     5,     6,     7,
       8,     9,    10,    11,    12,    13,    14,    15,    16,    17,
      18,    19,    20,    21,    22,    23,    24,    25,    26,    27,
      28,    29,    30,    31,    32,    33,    34,    35,    36,    37,
      -1,    39,    40,    41,    42,    43,    44,    -1,    -1,    -1,
      -1,    -1,    -1,    51,    -1,    53,    54,    -1,    -1,    -1,
      58,    59,    60,    61,    62,    63,    64,    65,    66,    67,
      68,    69,    70,    71,    72,    73,    -1,    75,    76,    77,
      78,    79,    -1,    -1,    82,    83,    84,    85,    86,    87,
      88,    89,    -1,    -1,    -1,    93,    -1,    -1,    -1,    97,
      98,    -1,    -1,    -1,    -1,   103,    -1,   105,     4,     5,
       6,     7,     8,     9,    10,    11,    12,    13,    14,    15,
      16,    17,    18,    19,    20,    21,    22,    23,    24,    25,
      26,    27,    28,    29,    30,    31,    32,    33,    34,    35,
      36,    37,    -1,    39,    40,    41,    42,    43,    44,    -1,
      -1,    -1,    -1,    -1,    -1,    51,    -1,    53,    54,    -1,
      -1,    -1,    58,    59,    60,    61,    62,    63,    64,    65,
      66,    67,    68,    69,    70,    71,    72,    73,    -1,    75,
      76,    77,    78,    79,    -1,    -1,    82,    83,    84,    85,
      86,    87,    88,    89,    -1,    -1,    -1,    93,    -1,    -1,
      -1,    97,    98,    -1,    -1,    -1,    -1,   103,    -1,   105,
       4,     5,     6,     7,     8,     9,    10,    11,    12,    13,
      14,    15,    16,    17,    18,    19,    20,    21,    22,    23,
      24,    25,    26,    27,    28,    29,    30,    31,    32,    33,
      34,    35,    36,    37,    -1,    39,    40,    41,    42,    43,
      44,    -1,    -1,    -1,    -1,    -1,    -1,    51,    -1,    53,
      54,    -1,    -1,    -1,    58,    59,    60,    61,    62,    63,
      64,    65,    66,    67,    68,    69,    70,    71,    72,    73,
      -1,    75,    76,    77,    78,    79,    -1,    -1,    82,    83,
      84,    85,    86,    87,    88,    89,    -1,    -1,    -1,    93,
      -1,    -1,    -1,    97,    98,    -1,    -1,    -1,    -1,   103,
      -1,   105,     4,     5,     6,     7,     8,     9,    10,    11,
      12,    13,    14,    15,    16,    17,    18,    19,    20,    21,
      22,    23,    24,    25,    26,    27,    28,    29,    30,    31,
      32,    33,    34,    35,    36,    37,    -1,    39,    40,    41,
      42,    43,    44,    -1,    -1,    -1,    -1,    -1,    -1,    51,
      -1,    53,    54,    -1,    -1,    -1,    58,    59,    60,    61,
      62,    63,    64,    65,    66,    67,    68,    69,    70,    71,
      72,    73,    -1,    75,    76,    77,    78,    79,    -1,    -1,
      82,    83,    84,    85,    86,    87,    88,    89,    -1,    -1,
      -1,    93,    -1,    -1,    -1,    97,    98,    -1,    -1,    -1,
      -1,   103,    -1,   105,     4,     5,     6,     7,     8,     9,
      10,    11,    12,    13,    14,    15,    16,    17,    18,    19,
      20,    21,    22,    23,    24,    25,    26,    27,    28,    29,
      30,    31,    32,    33,    34,    35,    36,    37,    -1,    39,
      40,    41,    42,    43,    44,    -1,    -1,    -1,    -1,    -1,
      -1,    51,    -1,    53,    54,    -1,    -1,    -1,    58,    59,
      60,    61,    62,    63,    64,    65,    66,    67,    68,    69,
      70,    71,    72,    73,    -1,    75,    76,    77,    78,    79,
      -1,    -1,    82,    83,    84,    85,    86,    87,    88,    89,
      -1,    -1,    -1,    93,    -1,    -1,    -1,    97,    98,    -1,
      -1,    -1,    -1,   103,    -1,   105,     4,     5,     6,     7,
       8,     9,    10,    11,    12,    13,    14,    15,    16,    17,
      18,    19,    20,    21,    22,    23,    24,    25,    26,    27,
      28,    29,    30,    31,    32,    33,    34,    35,    36,    37,
      -1,    39,    40,    41,    42,    43,    44,    -1,    -1,    -1,
      -1,    -1,    -1,    51,    -1,    53,    54,    -1,    -1,    -1,
      58,    59,    60,    61,    62,    63,    64,    65,    66,    67,
      68,    69,    70,    71,    72,    73,    -1,    75,    76,    77,
      78,    79,    -1,    -1,    82,    83,    84,    85,    86,    87,
      88,    89,    -1,    -1,    -1,    93,    -1,    -1,    -1,    97,
      98,    -1,    -1,    -1,    -1,   103,    -1,   105,     4,     5,
       6,     7,     8,     9,    10,    11,    12,    13,    14,    15,
      16,    17,    18,    19,    20,    21,    22,    23,    24,    25,
      26,    27,    28,    29,    30,    31,    32,    33,    34,    35,
      36,    37,    -1,    39,    40,    41,    42,    43,    44,    -1,
      -1,    -1,    -1,    -1,    -1,    51,    -1,    53,    54,    -1,
      -1,    -1,    58,    59,    60,    61,    62,    63,    64,    65,
      66,    67,    68,    69,    70,    71,    72,    73,    -1,    75,
      76,    77,    78,    79,    -1,    -1,    82,    83,    84,    85,
      86,    87,    88,    89,    -1,    -1,    -1,    93,    -1,    -1,
      -1,    97,    98,    -1,    -1,    -1,    -1,   103,    -1,   105,
       4,     5,     6,     7,     8,     9,    10,    11,    12,    13,
      14,    15,    16,    17,    18,    19,    20,    21,    22,    23,
      24,    25,    26,    27,    28,    29,    30,    31,    32,    33,
      34,    35,    36,    37,    -1,    39,    40,    41,    42,    43,
      44,    -1,    -1,    -1,    -1,    -1,    -1,    51,    -1,    53,
      54,    -1,    -1,    -1,    58,    59,    60,    61,    62,    63,
      64,    65,    66,    67,    68,    69,    70,    71,    72,    73,
      -1,    75,    76,    77,    78,    79,    -1,    -1,    82,    83,
      84,    85,    86,    87,    88,    89,    -1,    -1,    -1,    93,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   102,   103,
      -1,   105,     4,     5,     6,     7,     8,     9,    10,    11,
      12,    13,    14,    15,    16,    17,    18,    19,    20,    21,
      22,    23,    24,    25,    26,    27,    28,    29,    30,    31,
      32,    33,    34,    35,    36,    37,    -1,    39,    40,    41,
      42,    43,    44,    -1,    -1,    -1,    -1,    -1,    -1,    51,
      -1,    53,    54,    -1,    -1,    -1,    58,    59,    60,    61,
      62,    63,    64,    65,    66,    67,    68,    69,    70,    71,
      72,    73,    -1,    75,    76,    77,    78,    79,    -1,    -1,
      82,    83,    84,    85,    86,    87,    88,    89,    -1,    -1,
      -1,    93,    -1,    -1,    -1,     1,    -1,    -1,    -1,    -1,
       6,   103,    -1,   105,    10,    11,    12,    13,    14,    15,
      16,    17,    -1,    19,    20,    21,    22,    23,    24,    25,
      26,    -1,    28,    29,    30,    31,    32,    33,    34,    35,
      -1,    37,    38,    39,    40,    -1,    42,    43,    44,    -1,
      -1,    -1,    -1,    -1,    -1,     1,    -1,    53,    54,    -1,
      -1,    -1,    58,    59,    60,    61,    62,    63,    64,    65,
      66,    67,    68,    69,    70,    71,    72,    73,     1,    75,
      76,    77,    78,    79,    -1,    -1,    82,    83,    84,    85,
      86,    87,    -1,    -1,    90,    -1,    -1,    93,    -1,    45,
      46,    47,    48,    49,    50,   101,    52,    -1,    -1,    55,
      56,    57,     1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    45,    46,    47,    48,    49,    50,    -1,    52,
      -1,    -1,    55,    56,    57,     1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    94,    95,
      96,    97,    98,    99,   100,   101,    45,    46,    47,    48,
      49,    50,    -1,    52,    -1,    -1,    55,    56,    57,     1,
      -1,    94,    95,    96,    97,    98,    99,   100,   101,    45,
      46,    47,    48,    49,    50,    -1,    52,    -1,    -1,    55,
      56,    57,     1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    94,    95,    96,    97,    98,
      99,   100,   101,    45,    46,    47,    48,    49,    50,    -1,
      52,    -1,    -1,    55,    56,    57,    -1,    -1,    94,    95,
      96,    97,    98,    99,   100,   101,    45,    46,    47,    48,
      49,    50,    -1,    52,    -1,    -1,    55,    56,    57,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    94,    95,    96,    97,    98,    99,   100,   101,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    94,    95,    96,    97,    98,
      99,   100,   101,     6,    -1,    -1,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    -1,    19,    20,    21,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    -1,    37,    38,    39,    40,    41,    42,
      43,    44,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      53,    54,    -1,    -1,    -1,    58,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    -1,    75,    76,    77,    78,    79,    -1,    -1,    82,
      83,    84,    85,    86,    87,    88,    -1,    90,    -1,    -1,
      93,    -1,    -1,    -1,    -1,     6,    -1,    -1,   101,    10,
      11,    12,    13,    14,    15,    16,    17,    -1,    19,    20,
      21,    22,    23,    24,    25,    26,    -1,    28,    29,    30,
      31,    32,    33,    34,    35,    -1,    37,    38,    39,    40,
      -1,    42,    43,    44,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    53,    54,    -1,    -1,    -1,    58,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    -1,    75,    76,    77,    78,    79,    -1,
      -1,    82,    83,    84,    85,    86,    87,    -1,    -1,    90,
      -1,    -1,    93,    -1,    -1,    -1,    -1,     6,    -1,    -1,
     101,    10,    11,    12,    13,    14,    15,    16,    17,    -1,
      19,    20,    21,    22,    23,    24,    25,    26,    -1,    28,
      29,    30,    31,    32,    33,    34,    35,    -1,    37,    38,
      39,    40,    -1,    42,    43,    44,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    53,    54,    -1,    -1,    -1,    58,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    -1,    75,    76,    77,    78,
      79,    -1,    -1,    82,    83,    84,    85,    86,    87,    -1,
      -1,    90,    -1,    -1,    93,    -1,    -1,    -1,    -1,     6,
      -1,    -1,   101,    10,    11,    12,    13,    14,    15,    16,
      17,    -1,    19,    20,    21,    22,    23,    24,    25,    26,
      -1,    28,    29,    30,    31,    32,    33,    34,    35,    -1,
      37,    38,    39,    40,    -1,    42,    43,    44,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    53,    54,    -1,    -1,
      -1,    58,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    -1,    75,    76,
      77,    78,    79,    -1,    -1,    82,    83,    84,    85,    86,
      87,    -1,    -1,    90,    -1,    -1,    93,    -1,    -1,    -1,
      -1,     6,    -1,    -1,   101,    10,    11,    12,    13,    14,
      15,    16,    17,    -1,    19,    20,    21,    22,    23,    24,
      25,    26,    -1,    28,    29,    30,    31,    32,    33,    34,
      35,    -1,    37,    38,    39,    40,    -1,    42,    43,    44,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    53,    54,
      -1,    -1,    -1,    58,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    -1,
      75,    76,    77,    78,    79,    -1,    -1,    82,    83,    84,
      85,    86,    87,    -1,    -1,    -1,    -1,    -1,    93,    -1,
      -1,    -1,    -1,    -1,     6,    -1,   101,     9,    10,    11,
      12,    13,    14,    15,    16,    17,    18,    19,    20,    21,
      22,    23,    24,    25,    26,    27,    28,    29,    30,    31,
      32,    33,    34,    35,    36,    37,    -1,    39,    40,    41,
      42,    43,    44,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    53,    54,    -1,    -1,    -1,    58,    59,    60,    61,
      62,    63,    64,    65,    66,    67,    68,    69,    70,    71,
      72,    73,    -1,    75,    76,    77,    78,    79,    -1,    -1,
      82,    83,    84,    85,    86,    87,    88,    89,    -1,     6,
      -1,    93,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    19,    20,    21,    22,    23,    24,    25,    26,
      27,    28,    29,    30,    31,    32,    33,    34,    35,    36,
      37,    -1,    39,    40,    41,    42,    43,    44,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    53,    54,    -1,    -1,
      -1,    58,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    -1,    75,    76,
      77,    78,    79,    -1,    -1,    82,    83,    84,    85,    86,
      87,    88,    89,    -1,     6,    -1,    93,     9,    10,    11,
      12,    13,    14,    15,    16,    17,    18,    19,    20,    21,
      22,    23,    24,    25,    26,    27,    28,    29,    30,    31,
      32,    33,    34,    35,    36,    37,    -1,    39,    40,    41,
      42,    43,    44,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    53,    54,    -1,    -1,    -1,    58,    59,    60,    61,
      62,    63,    64,    65,    66,    67,    68,    69,    70,    71,
      72,    73,    -1,    75,    76,    77,    78,    79,    -1,    -1,
      82,    83,    84,    85,    86,    87,    88,    89,    -1,     6,
      -1,    93,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    19,    20,    21,    22,    23,    24,    25,    26,
      27,    28,    29,    30,    31,    32,    33,    34,    35,    36,
      37,    -1,    39,    40,    41,    42,    43,    44,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    53,    54,    -1,    -1,
      -1,    58,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    -1,    75,    76,
      77,    78,    79,    -1,    -1,    82,    83,    84,    85,    86,
      87,    88,    89,     6,    -1,    -1,    93,    10,    11,    12,
      13,    14,    15,    16,    17,    -1,    19,    20,    21,    22,
      23,    -1,    25,    26,    -1,    28,    29,    30,    31,    32,
      33,    34,    35,    -1,    37,    -1,    39,    40,    -1,    42,
      43,    44,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      53,    54,    -1,    -1,    -1,    58,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    -1,    75,    76,    77,    78,    79,    31,    -1,    82,
      83,    84,    85,    37,    87,    -1,    -1,    -1,    -1,    -1,
      93,    45,    46,    47,    48,    49,    50,    -1,    52,    31,
      -1,    55,    56,    57,    -1,    37,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    45,    46,    47,    48,    49,    50,    -1,
      52,    -1,    -1,    55,    56,    57,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    31,    -1,    -1,    -1,    -1,    -1,    37,
      94,    95,    96,    97,    98,    99,   100,    45,    46,    47,
      48,    49,    50,    -1,    52,    31,    -1,    55,    56,    57,
      -1,    37,    94,    95,    96,    97,    98,    99,   100,    45,
      46,    47,    48,    49,    50,    -1,    52,    -1,    -1,    55,
      56,    57,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    31,
      -1,    -1,    -1,    -1,    -1,    -1,    94,    95,    96,    97,
      98,    99,   100,    45,    46,    47,    48,    49,    50,    -1,
      52,    31,    -1,    55,    56,    57,    -1,    -1,    94,    95,
      96,    97,    98,    99,   100,    45,    46,    47,    48,    49,
      50,    -1,    52,    -1,    -1,    55,    56,    57,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    31,    -1,    -1,    -1,    -1,
      -1,    -1,    94,    95,    96,    97,    98,    99,   100,    45,
      46,    47,    48,    49,    50,    -1,    52,    31,    -1,    55,
      56,    57,    -1,    -1,    94,    95,    96,    97,    98,    99,
     100,    45,    46,    -1,    48,    49,    50,    -1,    52,    -1,
      -1,    55,    56,    57,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    36,    -1,    94,    95,
      96,    97,    98,    99,   100,    45,    46,    47,    48,    49,
      50,    -1,    52,    -1,    -1,    55,    56,    57,    -1,    -1,
      94,    95,    96,    97,    98,    99,   100,    45,    46,    47,
      48,    49,    50,    -1,    52,    -1,    -1,    55,    56,    57,
      45,    46,    47,    48,    49,    50,    -1,    52,    -1,    -1,
      55,    56,    57,    -1,    94,    95,    96,    97,    98,    99,
     100,    45,    46,    47,    48,    49,    50,    -1,    52,    -1,
      -1,    55,    56,    57,    -1,    -1,    94,    95,    96,    97,
      98,    99,   100,    -1,   102,    -1,   104,    -1,    -1,    94,
      95,    96,    97,    98,    99,   100,    -1,   102,    -1,   104,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      94,    95,    96,    97,    98,    99,   100,    -1,    -1,    -1,
     104,    45,    46,    47,    48,    49,    50,    -1,    52,    -1,
      -1,    55,    56,    57,    45,    46,    47,    48,    49,    50,
      -1,    52,    -1,    -1,    55,    56,    57,    45,    46,    47,
      48,    49,    50,    -1,    52,    -1,    -1,    55,    56,    57,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      94,    95,    96,    97,    98,    99,   100,    -1,   102,    -1,
      -1,    -1,    -1,    94,    95,    96,    97,    98,    99,   100,
      -1,   102,    -1,    -1,    -1,    -1,    94,    95,    96,    97,
      98,    99,   100,   101,    45,    46,    47,    48,    49,    50,
      -1,    52,    -1,    -1,    55,    56,    57,    45,    46,    47,
      48,    49,    50,    -1,    52,    -1,    -1,    55,    56,    57,
      45,    46,    47,    48,    49,    50,    -1,    52,    -1,    -1,
      55,    56,    57,    84,    85,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    94,    95,    96,    97,    98,    99,   100,
      -1,    -1,    -1,    -1,    -1,    -1,    94,    95,    96,    97,
      98,    99,   100,    -1,    -1,    -1,    -1,    -1,    -1,    94,
      95,    96,    97,    98,    99,   100,    45,    46,    -1,    48,
      49,    50,    -1,    52,    -1,    -1,    55,    56,    57,    45,
      46,    47,    48,    -1,    -1,    -1,    52,    -1,    -1,    55,
      56,    57,    45,    46,    -1,    48,    -1,    -1,    -1,    52,
      -1,    -1,    55,    56,    57,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    94,    95,    96,    97,    98,
      99,   100,    -1,    -1,    -1,    -1,    -1,    -1,    94,    95,
      96,    97,    98,    99,   100,    -1,    -1,    -1,    -1,    -1,
      -1,    94,    95,    96,    97,    98,    99,   100
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_uint8 yystos[] =
{
       0,     6,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    19,    20,    21,    22,    23,    24,    25,    26,    27,
      28,    29,    30,    31,    32,    33,    34,    35,    37,    38,
      39,    40,    41,    42,    43,    44,    53,    54,    58,    59,
      60,    61,    62,    63,    64,    65,    66,    67,    68,    69,
      70,    71,    72,    73,    75,    76,    77,    78,    79,    82,
      83,    84,    85,    86,    87,    88,    90,    93,   101,   109,
     110,   111,   112,   113,   118,   120,   124,   125,   126,   127,
     132,   134,   135,   136,   138,   139,   140,   161,     9,    16,
      18,    19,    21,    22,    23,    24,    27,    28,    30,    33,
      34,    35,    36,    41,    42,    43,    44,    78,    86,    87,
      88,    89,    93,   119,   120,   121,    10,    11,    14,    15,
      58,    60,    62,    64,    78,   151,     1,    34,   101,   121,
     122,   123,     4,     5,     7,     8,    10,    11,    12,    13,
      14,    15,    20,    29,    51,    58,    60,    62,    64,    78,
      83,    97,    98,   103,   105,   121,   128,   129,   131,   147,
     148,   151,   153,   155,   158,   159,   163,   166,   167,   168,
     171,   151,   103,   168,   121,     1,   101,   168,    34,   128,
     168,    39,    40,   121,   148,   150,   161,   101,   121,   128,
     168,   128,   131,   122,   121,   168,   122,   121,   101,   126,
       0,   111,    47,   128,   168,    47,   101,   102,   103,   154,
     167,   154,   167,   154,   167,   154,   168,   168,   168,   168,
      72,     1,   101,   101,     1,   101,     1,   101,   102,   154,
     154,   168,   168,   167,    66,    67,    68,    69,    70,    72,
      77,   121,   168,   167,   167,   104,   148,   168,     4,     5,
       7,     8,   107,   121,   164,   165,   168,   172,   173,   103,
       1,   101,   102,   130,   147,   169,   171,     1,   101,    31,
      45,    46,    47,    48,    49,    50,    52,    55,    56,    57,
      94,    95,    96,    97,    98,    99,   100,   102,   130,   169,
       1,   101,   168,    36,   122,   101,     1,   101,     1,   101,
       1,   101,    26,    53,    54,   121,   168,    37,    47,   133,
       1,   101,     1,   101,    39,     1,   101,     1,   101,     1,
     101,    31,     1,    37,   101,     1,   101,   122,   168,     1,
     101,   168,   121,   104,   168,    31,    31,    31,    37,    31,
      37,    31,    37,    31,    37,    58,    60,    62,    64,   152,
     101,   101,   101,   121,    31,   169,    71,    79,    71,    79,
      71,    79,    71,    79,    71,    79,    31,    31,    84,    85,
     169,   102,   104,   107,   107,   107,   107,   106,   107,   102,
     106,   106,   102,   104,   148,   173,   101,   168,    45,    46,
      47,    48,    49,    50,    52,    55,    56,    57,    94,    95,
      96,    97,    98,    99,   100,   101,    29,   168,   168,   168,
     168,   168,   168,   168,   168,   168,   168,   168,   168,   168,
     168,   168,   168,   168,   168,   101,     1,   101,   124,     1,
     101,   101,   101,   101,    78,   148,   149,   151,   149,   149,
      25,    47,     1,   101,   168,   101,     9,    89,   101,   114,
     115,   116,   117,   101,   168,   101,   101,   101,    73,    75,
      82,    83,   162,   167,   101,   126,   101,   124,   141,   142,
     143,   101,     1,   101,     1,   101,   101,     1,   101,   102,
      15,    15,   167,   168,   167,   168,   167,   168,   167,   168,
      25,    31,   160,    29,    59,    61,    63,    65,    73,    74,
      75,    76,    80,    81,    82,    83,   156,   157,   167,   156,
     167,   167,   102,   130,   104,   173,   168,   168,   168,   168,
     168,   165,   168,   168,   169,   102,   130,   168,   168,   168,
     168,   168,   168,   168,   168,   168,   168,   168,   168,   168,
     168,   168,   168,   168,   168,   101,   101,   125,   144,   145,
     146,    18,   101,   141,     1,   101,     1,   101,     1,   101,
     168,   168,   101,   141,     1,   101,   115,   119,   121,   117,
     101,   167,   170,   171,   170,   170,   170,   141,    92,   143,
     101,   141,   101,   101,   104,   173,   167,   167,    31,    31,
      31,    31,   167,   168,   160,   160,   160,   160,   167,   167,
     160,   167,   167,   173,   104,   130,   102,   130,   104,   144,
      18,    90,   137,   146,   101,   124,   141,   101,   101,   101,
       1,   101,    17,    37,   141,    91,   101,   101,   122,    45,
      46,    48,    49,    50,    52,    55,    56,    57,    94,    95,
      96,    97,    98,    99,   100,    31,    92,   101,   141,     9,
     130,   167,   167,   167,   167,   167,   167,   167,   167,    31,
      73,   157,   130,   104,   173,   104,   137,   101,   124,   101,
     144,   101,   141,    37,   168,    91,   101,     1,   101,   170,
     170,   170,   170,   170,   170,   170,   170,   170,   170,   170,
     170,   170,   170,   170,   170,    73,   101,     9,   119,   104,
      73,   104,   130,   144,   137,   141,    91,   168,     1,   101,
     101,   101,   141,   170,   119,   101,   167,   104,   137,    91,
     101,     1,   101,   101,   141,   141,   101,   101,   101,   141,
     141,    91,   141,    91,    91,   101,    91,   101,   101,   101
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_uint8 yyr1[] =
{
       0,   108,   109,   110,   110,   111,   111,   111,   111,   111,
     111,   112,   112,   113,   113,   114,   114,   115,   115,   116,
     116,   117,   117,   117,   118,   118,   118,   118,   119,   119,
     119,   120,   120,   120,   120,   120,   120,   120,   120,   120,
     120,   120,   120,   120,   120,   120,   120,   120,   120,   120,
     120,   120,   120,   120,   120,   120,   120,   120,   120,   120,
     120,   120,   120,   120,   120,   120,   120,   120,   120,   120,
     120,   120,   120,   120,   120,   120,   120,   120,   120,   120,
     121,   121,   121,   121,   121,   121,   121,   121,   121,   121,
     121,   121,   121,   121,   121,   121,   121,   121,   121,   121,
     122,   122,   122,   123,   123,   124,   124,   125,   125,   125,
     125,   125,   125,   126,   126,   126,   127,   127,   127,   127,
     127,   127,   127,   127,   127,   127,   127,   127,   127,   127,
     127,   127,   127,   127,   127,   127,   127,   127,   127,   127,
     127,   127,   127,   127,   127,   127,   128,   128,   128,   128,
     128,   128,   128,   128,   129,   129,   129,   129,   130,   130,
     131,   131,   131,   131,   131,   132,   132,   132,   132,   132,
     132,   132,   132,   132,   132,   132,   132,   133,   133,   134,
     134,   134,   134,   134,   134,   135,   135,   135,   136,   136,
     136,   136,   137,   137,   138,   138,   138,   138,   138,   138,
     138,   138,   139,   139,   139,   140,   141,   141,   142,   142,
     143,   143,   144,   144,   145,   145,   146,   146,   147,   147,
     147,   147,   147,   147,   147,   147,   147,   147,   147,   147,
     147,   147,   147,   148,   149,   149,   150,   150,   151,   151,
     151,   151,   151,   151,   151,   151,   151,   151,   151,   151,
     151,   151,   151,   152,   152,   152,   152,   153,   153,   154,
     154,   154,   154,   155,   155,   155,   155,   155,   156,   156,
     156,   156,   156,   157,   158,   158,   158,   158,   158,   158,
     158,   158,   158,   158,   159,   159,   159,   159,   159,   159,
     159,   159,   160,   160,   161,   161,   162,   162,   162,   162,
     162,   163,   163,   163,   164,   164,   164,   165,   165,   165,
     165,   165,   166,   166,   167,   167,   168,   168,   168,   168,
     168,   168,   168,   168,   168,   168,   168,   168,   168,   168,
     168,   168,   168,   168,   168,   169,   169,   169,   169,   169,
     169,   169,   169,   169,   169,   169,   169,   169,   169,   169,
     169,   169,   169,   169,   170,   170,   170,   170,   170,   170,
     170,   170,   170,   170,   170,   170,   170,   170,   170,   170,
     170,   170,   171,   171,   172,   172,   173,   173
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
       4,     3,     4,     3,     4,     2,     0,     2,     2,     2,
       4,     6,     5,     7,     3,     2,     3,     2,     0,     1,
       2,     2,     5,     4,     3,     5,     6,     5,     6,     5,
       6,     5,     6,     4,     5,     4,     5,     1,     1,     3,
       4,     3,     4,     3,     4,     4,     6,     7,     6,     8,
       7,     9,     0,     2,     7,     8,    11,    12,    12,    13,
       9,    10,     4,     6,     7,     2,     0,     1,     1,     2,
       1,     1,     0,     1,     1,     2,     1,     1,     1,     1,
       1,     1,     2,     3,     5,     6,     8,     3,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     2,     5,
       2,     5,     2,     2,     4,     6,     4,     6,     4,     6,
       4,     6,     5,     1,     1,     1,     1,     2,     2,     1,
       2,     4,     6,     2,     4,     4,     1,     1,     1,     1,
       5,     2,     2,     2,     3,     3,     3,     3,     3,     3,
       3,     3,     3,     3,     6,     6,     6,     6,     6,     4,
       4,     4,     1,     1,     2,     4,     1,     2,     5,     2,
       2,     3,     3,     3,     1,     3,     3,     3,     3,     3,
       3,     3,     2,     2,     1,     1,     1,     1,     3,     3,
       3,     3,     3,     3,     3,     3,     3,     3,     3,     3,
       3,     3,     3,     3,     3,     1,     1,     3,     3,     3,
       3,     3,     3,     3,     3,     3,     3,     3,     3,     3,
       3,     3,     3,     3,     1,     1,     3,     3,     3,     3,
       3,     3,     3,     3,     3,     3,     3,     3,     3,     3,
       3,     3,     4,     4,     0,     1,     1,     3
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
#line 227 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 2508 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_tSTRING: /* tSTRING  */
#line 227 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 2514 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_tSYMBOL: /* tSYMBOL  */
#line 227 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 2520 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_tENDCLAUSE: /* tENDCLAUSE  */
#line 227 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 2526 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_script: /* script  */
#line 228 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2532 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_scriptpart: /* scriptpart  */
#line 228 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2538 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_macro: /* macro  */
#line 228 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2544 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_factory: /* factory  */
#line 228 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2550 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_method: /* method  */
#line 228 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2556 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_methodlistline: /* methodlistline  */
#line 228 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2562 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_handler: /* handler  */
#line 228 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2568 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_CMDID: /* CMDID  */
#line 227 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 2574 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_ID: /* ID  */
#line 227 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 2580 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_stmt: /* stmt  */
#line 228 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2586 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_stmt_insideif: /* stmt_insideif  */
#line 228 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2592 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_stmtoneliner: /* stmtoneliner  */
#line 228 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2598 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_proc: /* proc  */
#line 228 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2604 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_asgn: /* asgn  */
#line 228 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2610 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_definevars: /* definevars  */
#line 228 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2616 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_ifstmt: /* ifstmt  */
#line 228 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2622 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_ifelsestmt: /* ifelsestmt  */
#line 228 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2628 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_loop: /* loop  */
#line 228 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2634 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_tell: /* tell  */
#line 228 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2640 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_when: /* when  */
#line 228 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2646 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_stmtlistline: /* stmtlistline  */
#line 228 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2652 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_stmtlistline_insideif: /* stmtlistline_insideif  */
#line 228 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2658 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_simpleexpr_nounarymath: /* simpleexpr_nounarymath  */
#line 228 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2664 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_var: /* var  */
#line 228 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2670 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_varorchunk: /* varorchunk  */
#line 228 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2676 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_varorthe: /* varorthe  */
#line 228 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2682 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_chunk: /* chunk  */
#line 228 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2688 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_object: /* object  */
#line 228 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2694 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_the: /* the  */
#line 228 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2700 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_theobj: /* theobj  */
#line 228 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2706 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_menu: /* menu  */
#line 228 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2712 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_thedatetime: /* thedatetime  */
#line 228 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2718 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_thenumberof: /* thenumberof  */
#line 228 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2724 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_writablethe: /* writablethe  */
#line 228 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2730 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_writabletheobj: /* writabletheobj  */
#line 228 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2736 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_list: /* list  */
#line 228 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2742 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_proppair: /* proppair  */
#line 228 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2748 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_unarymath: /* unarymath  */
#line 228 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2754 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_simpleexpr: /* simpleexpr  */
#line 228 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2760 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_expr: /* expr  */
#line 228 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2766 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_expr_nounarymath: /* expr_nounarymath  */
#line 228 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2772 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_expr_noeq: /* expr_noeq  */
#line 228 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2778 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_sprite: /* sprite  */
#line 228 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2784 "engines/director/lingo/lingo-gr.cpp"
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
#line 234 "engines/director/lingo/lingo-gr.y"
                                                        { g_lingo->_compiler->_assemblyAST = Common::SharedPtr<Node>(new ScriptNode((yyvsp[0].nodelist))); (yyval.node) = nullptr; }
#line 3054 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 3: /* scriptpartlist: scriptpart  */
#line 236 "engines/director/lingo/lingo-gr.y"
                                                                {
		NodeList *list = new NodeList;
		if ((yyvsp[0].node)) {
			list->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = list; }
#line 3065 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 4: /* scriptpartlist: scriptpartlist scriptpart  */
#line 242 "engines/director/lingo/lingo-gr.y"
                                                        {
		if ((yyvsp[0].node)) {
			(yyvsp[-1].nodelist)->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = (yyvsp[-1].nodelist); }
#line 3075 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 5: /* scriptpart: '\n'  */
#line 249 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = nullptr; }
#line 3081 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 10: /* scriptpart: tENDCLAUSE endargdef '\n'  */
#line 254 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = nullptr; delete (yyvsp[-2].s); }
#line 3087 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 11: /* macro: tMACRO ID idlist '\n' stmtlist  */
#line 283 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new HandlerNode((yyvsp[-3].s), (yyvsp[-2].idlist), (yyvsp[0].nodelist)); }
#line 3093 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 12: /* macro: tMACRO ID idlist error '\n' stmtlist  */
#line 284 "engines/director/lingo/lingo-gr.y"
                                                { TRIM_GARBAGE((yyval.node), new HandlerNode((yyvsp[-4].s), (yyvsp[-3].idlist), (yyvsp[0].nodelist))); }
#line 3099 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 13: /* factory: tFACTORY ID '\n' methodlist  */
#line 289 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new FactoryNode((yyvsp[-2].s), (yyvsp[0].nodelist)); }
#line 3105 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 14: /* factory: tFACTORY ID error '\n' methodlist  */
#line 290 "engines/director/lingo/lingo-gr.y"
                                                { TRIM_GARBAGE((yyval.node), new FactoryNode((yyvsp[-3].s), (yyvsp[0].nodelist))); }
#line 3111 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 15: /* method: tMETHOD ID idlist '\n' stmtlist  */
#line 293 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new HandlerNode((yyvsp[-3].s), (yyvsp[-2].idlist), (yyvsp[0].nodelist)); }
#line 3117 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 16: /* method: tMETHOD ID idlist error '\n' stmtlist  */
#line 294 "engines/director/lingo/lingo-gr.y"
                                                        { TRIM_GARBAGE((yyval.node), new HandlerNode((yyvsp[-4].s), (yyvsp[-3].idlist), (yyvsp[0].nodelist))); }
#line 3123 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 17: /* methodlist: %empty  */
#line 297 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.nodelist) = new NodeList; }
#line 3129 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 19: /* nonemptymethodlist: methodlistline  */
#line 301 "engines/director/lingo/lingo-gr.y"
                                                                {
		NodeList *list = new NodeList;
		if ((yyvsp[0].node)) {
			list->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = list; }
#line 3140 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 20: /* nonemptymethodlist: nonemptymethodlist methodlistline  */
#line 307 "engines/director/lingo/lingo-gr.y"
                                                        {
		if ((yyvsp[0].node)) {
			(yyvsp[-1].nodelist)->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = (yyvsp[-1].nodelist); }
#line 3150 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 21: /* methodlistline: '\n'  */
#line 314 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = nullptr; }
#line 3156 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 23: /* methodlistline: tENDCLAUSE endargdef '\n'  */
#line 316 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = nullptr; delete (yyvsp[-2].s); }
#line 3162 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 24: /* handler: tON ID idlist '\n' stmtlist tENDCLAUSE endargdef '\n'  */
#line 321 "engines/director/lingo/lingo-gr.y"
                                                               {	// D3
		(yyval.node) = new HandlerNode((yyvsp[-6].s), (yyvsp[-5].idlist), (yyvsp[-3].nodelist));
		checkEnd((yyvsp[-2].s), (yyvsp[-6].s), false);
		delete (yyvsp[-2].s); }
#line 3171 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 25: /* handler: tON ID idlist error '\n' stmtlist tENDCLAUSE endargdef '\n'  */
#line 325 "engines/director/lingo/lingo-gr.y"
                                                                      {	// D3
		TRIM_GARBAGE((yyval.node), new HandlerNode((yyvsp[-7].s), (yyvsp[-6].idlist), (yyvsp[-3].nodelist)));
		checkEnd((yyvsp[-2].s), (yyvsp[-7].s), false);
		delete (yyvsp[-2].s); }
#line 3180 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 26: /* handler: tON ID idlist '\n' stmtlist  */
#line 329 "engines/director/lingo/lingo-gr.y"
                                      {	// D4. No 'end' clause
		(yyval.node) = new HandlerNode((yyvsp[-3].s), (yyvsp[-2].idlist), (yyvsp[0].nodelist)); }
#line 3187 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 27: /* handler: tON ID idlist error '\n' stmtlist  */
#line 331 "engines/director/lingo/lingo-gr.y"
                                            {	// D4. No 'end' clause
		TRIM_GARBAGE((yyval.node), new HandlerNode((yyvsp[-4].s), (yyvsp[-3].idlist), (yyvsp[0].nodelist))); }
#line 3194 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 29: /* endargdef: ID  */
#line 336 "engines/director/lingo/lingo-gr.y"
                                                        { delete (yyvsp[0].s); }
#line 3200 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 30: /* endargdef: endargdef ',' ID  */
#line 337 "engines/director/lingo/lingo-gr.y"
                                                { delete (yyvsp[0].s); }
#line 3206 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 32: /* CMDID: tABBREVIATED  */
#line 345 "engines/director/lingo/lingo-gr.y"
                        { (yyval.s) = new Common::String("abbreviated"); }
#line 3212 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 33: /* CMDID: tABBREV  */
#line 346 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("abbrev"); }
#line 3218 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 34: /* CMDID: tABBR  */
#line 347 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("abbr"); }
#line 3224 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 35: /* CMDID: tAFTER  */
#line 348 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("after"); }
#line 3230 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 36: /* CMDID: tBEFORE  */
#line 349 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("before"); }
#line 3236 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 37: /* CMDID: tCAST  */
#line 350 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("cast"); }
#line 3242 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 38: /* CMDID: tCASTLIB  */
#line 351 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("castLib"); }
#line 3248 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 39: /* CMDID: tCHAR  */
#line 352 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("char"); }
#line 3254 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 40: /* CMDID: tCHARS  */
#line 353 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("chars"); }
#line 3260 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 41: /* CMDID: tDATE  */
#line 354 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("date"); }
#line 3266 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 42: /* CMDID: tDELETE  */
#line 355 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("delete"); }
#line 3272 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 43: /* CMDID: tDOWN  */
#line 356 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("down"); }
#line 3278 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 44: /* CMDID: tFIELD  */
#line 357 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("field"); }
#line 3284 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 45: /* CMDID: tFRAME  */
#line 358 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("frame"); }
#line 3290 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 46: /* CMDID: tHILITE  */
#line 359 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("hilite"); }
#line 3296 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 47: /* CMDID: tIN  */
#line 360 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("in"); }
#line 3302 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 48: /* CMDID: tINTERSECTS  */
#line 361 "engines/director/lingo/lingo-gr.y"
                        { (yyval.s) = new Common::String("intersects"); }
#line 3308 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 49: /* CMDID: tINTO  */
#line 362 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("into"); }
#line 3314 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 50: /* CMDID: tITEM  */
#line 363 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("item"); }
#line 3320 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 51: /* CMDID: tITEMS  */
#line 364 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("items"); }
#line 3326 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 52: /* CMDID: tLAST  */
#line 365 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("last"); }
#line 3332 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 53: /* CMDID: tLINE  */
#line 366 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("line"); }
#line 3338 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 54: /* CMDID: tLINES  */
#line 367 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("lines"); }
#line 3344 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 55: /* CMDID: tLONG  */
#line 368 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("long"); }
#line 3350 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 56: /* CMDID: tMEMBER  */
#line 369 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("member"); }
#line 3356 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 57: /* CMDID: tMENU  */
#line 370 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("menu"); }
#line 3362 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 58: /* CMDID: tMENUITEM  */
#line 371 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("menuItem"); }
#line 3368 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 59: /* CMDID: tMENUITEMS  */
#line 372 "engines/director/lingo/lingo-gr.y"
                        { (yyval.s) = new Common::String("menuItems"); }
#line 3374 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 60: /* CMDID: tMOVIE  */
#line 373 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("movie"); }
#line 3380 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 61: /* CMDID: tNEXT  */
#line 374 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("next"); }
#line 3386 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 62: /* CMDID: tNUMBER  */
#line 375 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("number"); }
#line 3392 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 63: /* CMDID: tOF  */
#line 376 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("of"); }
#line 3398 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 64: /* CMDID: tPREVIOUS  */
#line 377 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("previous"); }
#line 3404 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 65: /* CMDID: tREPEAT  */
#line 378 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("repeat"); }
#line 3410 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 66: /* CMDID: tSCRIPT  */
#line 379 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("script"); }
#line 3416 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 67: /* CMDID: tASSERTERROR  */
#line 380 "engines/director/lingo/lingo-gr.y"
                        { (yyval.s) = new Common::String("scummvmAssertError"); }
#line 3422 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 68: /* CMDID: tSHORT  */
#line 381 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("short"); }
#line 3428 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 69: /* CMDID: tSOUND  */
#line 382 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("sound"); }
#line 3434 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 70: /* CMDID: tSPRITE  */
#line 383 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("sprite"); }
#line 3440 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 71: /* CMDID: tTHE  */
#line 384 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("the"); }
#line 3446 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 72: /* CMDID: tTIME  */
#line 385 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("time"); }
#line 3452 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 73: /* CMDID: tTO  */
#line 386 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("to"); }
#line 3458 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 74: /* CMDID: tWHILE  */
#line 387 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("while"); }
#line 3464 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 75: /* CMDID: tWINDOW  */
#line 388 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("window"); }
#line 3470 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 76: /* CMDID: tWITH  */
#line 389 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("with"); }
#line 3476 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 77: /* CMDID: tWITHIN  */
#line 390 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("within"); }
#line 3482 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 78: /* CMDID: tWORD  */
#line 391 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("word"); }
#line 3488 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 79: /* CMDID: tWORDS  */
#line 392 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("words"); }
#line 3494 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 81: /* ID: tELSE  */
#line 396 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("else"); }
#line 3500 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 82: /* ID: tENDCLAUSE  */
#line 397 "engines/director/lingo/lingo-gr.y"
                        { (yyval.s) = new Common::String("end"); delete (yyvsp[0].s); }
#line 3506 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 83: /* ID: tEXIT  */
#line 398 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("exit"); }
#line 3512 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 84: /* ID: tFACTORY  */
#line 399 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("factory"); }
#line 3518 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 85: /* ID: tGLOBAL  */
#line 400 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("global"); }
#line 3524 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 86: /* ID: tGO  */
#line 401 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("go"); }
#line 3530 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 87: /* ID: tIF  */
#line 402 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("if"); }
#line 3536 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 88: /* ID: tINSTANCE  */
#line 403 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("instance"); }
#line 3542 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 89: /* ID: tMACRO  */
#line 404 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("macro"); }
#line 3548 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 90: /* ID: tMETHOD  */
#line 405 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("method"); }
#line 3554 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 91: /* ID: tON  */
#line 406 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("on"); }
#line 3560 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 92: /* ID: tOPEN  */
#line 407 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("open"); }
#line 3566 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 93: /* ID: tPLAY  */
#line 408 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("play"); }
#line 3572 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 94: /* ID: tPROPERTY  */
#line 409 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("property"); }
#line 3578 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 95: /* ID: tPUT  */
#line 410 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("put"); }
#line 3584 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 96: /* ID: tRETURN  */
#line 411 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("return"); }
#line 3590 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 97: /* ID: tSET  */
#line 412 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("set"); }
#line 3596 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 98: /* ID: tTELL  */
#line 413 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("tell"); }
#line 3602 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 99: /* ID: tTHEN  */
#line 414 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("then"); }
#line 3608 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 100: /* idlist: %empty  */
#line 417 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.idlist) = new IDList; }
#line 3614 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 103: /* nonemptyidlist: ID  */
#line 422 "engines/director/lingo/lingo-gr.y"
                                                                {
		Common::Array<Common::String *> *list = new IDList;
		list->push_back((yyvsp[0].s));
		(yyval.idlist) = list; }
#line 3623 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 104: /* nonemptyidlist: nonemptyidlist ',' ID  */
#line 426 "engines/director/lingo/lingo-gr.y"
                                                        {
		(yyvsp[-2].idlist)->push_back((yyvsp[0].s));
		(yyval.idlist) = (yyvsp[-2].idlist); }
#line 3631 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 106: /* stmt: tENDIF '\n'  */
#line 437 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = nullptr; }
#line 3637 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 116: /* proc: CMDID cmdargs '\n'  */
#line 453 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new CmdNode((yyvsp[-2].s), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 3643 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 117: /* proc: CMDID cmdargs error '\n'  */
#line 454 "engines/director/lingo/lingo-gr.y"
                                                        { TRIM_GARBAGE((yyval.node), new CmdNode((yyvsp[-3].s), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 3649 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 118: /* proc: tPUT cmdargs '\n'  */
#line 455 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new CmdNode(new Common::String("put"), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 3655 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 119: /* proc: tPUT cmdargs error '\n'  */
#line 456 "engines/director/lingo/lingo-gr.y"
                                                                        { TRIM_GARBAGE((yyval.node), new CmdNode(new Common::String("put"), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 3661 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 120: /* proc: tGO cmdargs '\n'  */
#line 457 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new CmdNode(new Common::String("go"), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 3667 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 121: /* proc: tGO cmdargs error '\n'  */
#line 458 "engines/director/lingo/lingo-gr.y"
                                                                        { TRIM_GARBAGE((yyval.node), new CmdNode(new Common::String("go"), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 3673 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 122: /* proc: tGO frameargs '\n'  */
#line 459 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new CmdNode(new Common::String("go"), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 3679 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 123: /* proc: tGO frameargs error '\n'  */
#line 460 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new CmdNode(new Common::String("go"), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 3685 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 124: /* proc: tPLAY cmdargs '\n'  */
#line 461 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new CmdNode(new Common::String("play"), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 3691 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 125: /* proc: tPLAY cmdargs error '\n'  */
#line 462 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new CmdNode(new Common::String("play"), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 3697 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 126: /* proc: tPLAY frameargs '\n'  */
#line 463 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new CmdNode(new Common::String("play"), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 3703 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 127: /* proc: tPLAY frameargs error '\n'  */
#line 464 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new CmdNode(new Common::String("play"), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 3709 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 128: /* proc: tOPEN cmdargs '\n'  */
#line 465 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new CmdNode(new Common::String("open"), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 3715 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 129: /* proc: tOPEN cmdargs error '\n'  */
#line 466 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new CmdNode(new Common::String("open"), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 3721 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 130: /* proc: tOPEN expr tWITH expr '\n'  */
#line 467 "engines/director/lingo/lingo-gr.y"
                                                 {
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back((yyvsp[-1].node));
		(yyval.node) = new CmdNode(new Common::String("open"), args, g_lingo->_compiler->_linenumber - 1); }
#line 3731 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 131: /* proc: tNEXT tREPEAT '\n'  */
#line 472 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new NextRepeatNode(); }
#line 3737 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 132: /* proc: tNEXT tREPEAT error '\n'  */
#line 473 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new NextRepeatNode()); }
#line 3743 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 133: /* proc: tEXIT tREPEAT '\n'  */
#line 474 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new ExitRepeatNode(); }
#line 3749 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 134: /* proc: tEXIT tREPEAT error '\n'  */
#line 475 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new ExitRepeatNode()); }
#line 3755 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 135: /* proc: tEXIT '\n'  */
#line 476 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new ExitNode(); }
#line 3761 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 136: /* proc: tEXIT error '\n'  */
#line 477 "engines/director/lingo/lingo-gr.y"
                                                                        { TRIM_GARBAGE((yyval.node), new ExitNode()); }
#line 3767 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 137: /* proc: tRETURN '\n'  */
#line 478 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new ReturnNode(nullptr); }
#line 3773 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 138: /* proc: tRETURN error '\n'  */
#line 479 "engines/director/lingo/lingo-gr.y"
                                                                        { TRIM_GARBAGE((yyval.node), new ReturnNode(nullptr)); }
#line 3779 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 139: /* proc: tRETURN expr '\n'  */
#line 480 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new ReturnNode((yyvsp[-1].node)); }
#line 3785 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 140: /* proc: tRETURN expr error '\n'  */
#line 481 "engines/director/lingo/lingo-gr.y"
                                                                        { TRIM_GARBAGE((yyval.node), new ReturnNode((yyvsp[-2].node))); }
#line 3791 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 141: /* proc: tDELETE chunk '\n'  */
#line 482 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new DeleteNode((yyvsp[-1].node)); }
#line 3797 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 142: /* proc: tDELETE chunk error '\n'  */
#line 483 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new DeleteNode((yyvsp[-2].node))); }
#line 3803 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 143: /* proc: tHILITE chunk '\n'  */
#line 484 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new HiliteNode((yyvsp[-1].node)); }
#line 3809 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 144: /* proc: tHILITE chunk error '\n'  */
#line 485 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new HiliteNode((yyvsp[-2].node))); }
#line 3815 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 145: /* proc: tASSERTERROR stmtoneliner  */
#line 486 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new AssertErrorNode((yyvsp[0].node)); }
#line 3821 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 146: /* cmdargs: %empty  */
#line 489 "engines/director/lingo/lingo-gr.y"
                                                                                        {
		// This matches `cmd`
		(yyval.nodelist) = new NodeList; }
#line 3829 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 147: /* cmdargs: expr trailingcomma  */
#line 492 "engines/director/lingo/lingo-gr.y"
                                                                                        {
		// This matches `cmd arg` and `cmd(arg)`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-1].node));
		(yyval.nodelist) = args; }
#line 3839 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 149: /* cmdargs: '(' ')'  */
#line 499 "engines/director/lingo/lingo-gr.y"
                                                                        {
		// This matches `cmd()`
		(yyval.nodelist) = new NodeList; }
#line 3847 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 150: /* cmdargs: '(' expr ',' ')'  */
#line 502 "engines/director/lingo/lingo-gr.y"
                           {
		// This matches `cmd(arg,)`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-2].node));
		(yyval.nodelist) = args; }
#line 3857 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 151: /* cmdargs: '(' expr ',' nonemptyexprlist trailingcomma ')'  */
#line 507 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `cmd(arg, ...)`
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-4].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 3866 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 152: /* cmdargs: '(' var expr_nounarymath trailingcomma ')'  */
#line 511 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `obj(method arg)`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back((yyvsp[-2].node));
		(yyval.nodelist) = args; }
#line 3877 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 153: /* cmdargs: '(' var expr_nounarymath ',' nonemptyexprlist trailingcomma ')'  */
#line 517 "engines/director/lingo/lingo-gr.y"
                                                                                        {
		// This matches `obj(method arg, ...)`
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-4].node));
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-5].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 3887 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 154: /* cmdarglist: expr ',' expr  */
#line 527 "engines/director/lingo/lingo-gr.y"
                                                {
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-2].node));
		args->push_back((yyvsp[0].node));
		(yyval.nodelist) = args; }
#line 3897 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 155: /* cmdarglist: expr expr_nounarymath  */
#line 532 "engines/director/lingo/lingo-gr.y"
                                                        {
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-1].node));
		args->push_back((yyvsp[0].node));
		(yyval.nodelist) = args; }
#line 3907 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 156: /* cmdarglist: cmdarglist ',' expr  */
#line 537 "engines/director/lingo/lingo-gr.y"
                                                        {
		(yyvsp[-2].nodelist)->push_back((yyvsp[0].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 3915 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 157: /* cmdarglist: cmdarglist expr_nounarymath  */
#line 540 "engines/director/lingo/lingo-gr.y"
                                                        {
		(yyvsp[-1].nodelist)->push_back((yyvsp[0].node));
		(yyval.nodelist) = (yyvsp[-1].nodelist); }
#line 3923 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 160: /* frameargs: tFRAME expr  */
#line 551 "engines/director/lingo/lingo-gr.y"
                                                                        {
		// This matches `play frame arg`
		NodeList *args = new NodeList;
		args->push_back(new FrameNode((yyvsp[0].node)));
		(yyval.nodelist) = args; }
#line 3933 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 161: /* frameargs: tMOVIE expr  */
#line 556 "engines/director/lingo/lingo-gr.y"
                                                                                {
		// This matches `play movie arg`
		NodeList *args = new NodeList;
		args->push_back(new IntNode(1));
		args->push_back(new MovieNode((yyvsp[0].node)));
		(yyval.nodelist) = args; }
#line 3944 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 162: /* frameargs: tFRAME expr tOF tMOVIE expr  */
#line 562 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `play frame arg of movie arg`
		NodeList *args = new NodeList;
		args->push_back(new FrameNode((yyvsp[-3].node)));
		args->push_back(new MovieNode((yyvsp[0].node)));
		(yyval.nodelist) = args; }
#line 3955 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 163: /* frameargs: expr tOF tMOVIE expr  */
#line 568 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `play arg of movie arg` (weird but valid)
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back(new MovieNode((yyvsp[0].node)));
		(yyval.nodelist) = args; }
#line 3966 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 164: /* frameargs: tFRAME expr expr_nounarymath  */
#line 574 "engines/director/lingo/lingo-gr.y"
                                                        {
		// This matches `play frame arg arg` (also weird but valid)
		NodeList *args = new NodeList;
		args->push_back(new FrameNode((yyvsp[-1].node)));
		args->push_back((yyvsp[0].node));
		(yyval.nodelist) = args; }
#line 3977 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 165: /* asgn: tPUT expr tINTO varorchunk '\n'  */
#line 582 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new PutIntoNode((yyvsp[-3].node), (yyvsp[-1].node)); }
#line 3983 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 166: /* asgn: tPUT expr tINTO varorchunk error '\n'  */
#line 583 "engines/director/lingo/lingo-gr.y"
                                                { TRIM_GARBAGE((yyval.node), new PutIntoNode((yyvsp[-4].node), (yyvsp[-2].node))); }
#line 3989 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 167: /* asgn: tPUT expr tAFTER varorchunk '\n'  */
#line 584 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PutAfterNode((yyvsp[-3].node), (yyvsp[-1].node)); }
#line 3995 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 168: /* asgn: tPUT expr tAFTER varorchunk error '\n'  */
#line 585 "engines/director/lingo/lingo-gr.y"
                                                        { TRIM_GARBAGE((yyval.node), new PutAfterNode((yyvsp[-4].node), (yyvsp[-2].node))); }
#line 4001 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 169: /* asgn: tPUT expr tBEFORE varorchunk '\n'  */
#line 586 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PutBeforeNode((yyvsp[-3].node), (yyvsp[-1].node)); }
#line 4007 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 170: /* asgn: tPUT expr tBEFORE varorchunk error '\n'  */
#line 587 "engines/director/lingo/lingo-gr.y"
                                                        { TRIM_GARBAGE((yyval.node), new PutBeforeNode((yyvsp[-4].node), (yyvsp[-2].node))); }
#line 4013 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 171: /* asgn: tSET varorthe to expr '\n'  */
#line 588 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new SetNode((yyvsp[-3].node), (yyvsp[-1].node)); }
#line 4019 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 172: /* asgn: tSET varorthe to expr error '\n'  */
#line 589 "engines/director/lingo/lingo-gr.y"
                                                { TRIM_GARBAGE((yyval.node), new SetNode((yyvsp[-4].node), (yyvsp[-2].node))); }
#line 4025 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 173: /* asgn: CMDID tEQ expr '\n'  */
#line 592 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SetNode(new VarNode((yyvsp[-3].s)), (yyvsp[-1].node)); }
#line 4031 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 174: /* asgn: CMDID tEQ expr error '\n'  */
#line 593 "engines/director/lingo/lingo-gr.y"
                                                        { TRIM_GARBAGE((yyval.node), new SetNode(new VarNode((yyvsp[-4].s)), (yyvsp[-2].node))); }
#line 4037 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 175: /* asgn: writablethe tEQ expr '\n'  */
#line 594 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SetNode((yyvsp[-3].node), (yyvsp[-1].node)); }
#line 4043 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 176: /* asgn: writablethe tEQ expr error '\n'  */
#line 595 "engines/director/lingo/lingo-gr.y"
                                                { TRIM_GARBAGE((yyval.node), new SetNode((yyvsp[-4].node), (yyvsp[-2].node))); }
#line 4049 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 179: /* definevars: tGLOBAL idlist '\n'  */
#line 600 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new GlobalNode((yyvsp[-1].idlist)); }
#line 4055 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 180: /* definevars: tGLOBAL idlist error '\n'  */
#line 601 "engines/director/lingo/lingo-gr.y"
                                                        { TRIM_GARBAGE((yyval.node), new GlobalNode((yyvsp[-2].idlist))); }
#line 4061 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 181: /* definevars: tPROPERTY idlist '\n'  */
#line 602 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new PropertyNode((yyvsp[-1].idlist)); }
#line 4067 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 182: /* definevars: tPROPERTY idlist error '\n'  */
#line 603 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new PropertyNode((yyvsp[-2].idlist))); }
#line 4073 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 183: /* definevars: tINSTANCE idlist '\n'  */
#line 604 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new InstanceNode((yyvsp[-1].idlist)); }
#line 4079 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 184: /* definevars: tINSTANCE idlist error '\n'  */
#line 605 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new InstanceNode((yyvsp[-2].idlist))); }
#line 4085 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 185: /* ifstmt: tIF expr tTHEN stmt  */
#line 608 "engines/director/lingo/lingo-gr.y"
                            {
		NodeList *stmtlist = new NodeList;
		stmtlist->push_back((yyvsp[0].node));
		(yyval.node) = new IfStmtNode((yyvsp[-2].node), stmtlist); }
#line 4094 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 186: /* ifstmt: tIF expr tTHEN '\n' stmtlist_insideif endif  */
#line 612 "engines/director/lingo/lingo-gr.y"
                                                      {
		(yyval.node) = new IfStmtNode((yyvsp[-4].node), (yyvsp[-1].nodelist)); }
#line 4101 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 187: /* ifstmt: tIF expr tTHEN error '\n' stmtlist_insideif endif  */
#line 614 "engines/director/lingo/lingo-gr.y"
                                                            {
		TRIM_GARBAGE((yyval.node), new IfStmtNode((yyvsp[-5].node), (yyvsp[-1].nodelist))); }
#line 4108 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 188: /* ifelsestmt: tIF expr tTHEN stmt tELSE stmt  */
#line 618 "engines/director/lingo/lingo-gr.y"
                                                         {
		NodeList *stmtlist1 = new NodeList;
		stmtlist1->push_back((yyvsp[-2].node));
		NodeList *stmtlist2 = new NodeList;
		stmtlist2->push_back((yyvsp[0].node));
		(yyval.node) = new IfElseStmtNode((yyvsp[-4].node), stmtlist1, stmtlist2); }
#line 4119 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 189: /* ifelsestmt: tIF expr tTHEN stmt tELSE '\n' stmtlist_insideif endif  */
#line 624 "engines/director/lingo/lingo-gr.y"
                                                                                   {
		NodeList *stmtlist1 = new NodeList;
		stmtlist1->push_back((yyvsp[-4].node));
		(yyval.node) = new IfElseStmtNode((yyvsp[-6].node), stmtlist1, (yyvsp[-1].nodelist)); }
#line 4128 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 190: /* ifelsestmt: tIF expr tTHEN '\n' stmtlist_insideif tELSE stmt  */
#line 628 "engines/director/lingo/lingo-gr.y"
                                                                             {
		NodeList *stmtlist2 = new NodeList;
		stmtlist2->push_back((yyvsp[0].node));
		(yyval.node) = new IfElseStmtNode((yyvsp[-5].node), (yyvsp[-2].nodelist), stmtlist2); }
#line 4137 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 191: /* ifelsestmt: tIF expr tTHEN '\n' stmtlist_insideif tELSE '\n' stmtlist_insideif endif  */
#line 632 "engines/director/lingo/lingo-gr.y"
                                                                                                         {
		(yyval.node) = new IfElseStmtNode((yyvsp[-7].node), (yyvsp[-4].nodelist), (yyvsp[-1].nodelist)); }
#line 4144 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 192: /* endif: %empty  */
#line 636 "engines/director/lingo/lingo-gr.y"
                        {
		LingoCompiler *compiler = g_lingo->_compiler;
		warning("LingoCompiler::parse: no end if at line %d col %d in %s id: %d",
			compiler->_linenumber, compiler->_colnumber, scriptType2str(compiler->_assemblyContext->_scriptType),
			compiler->_assemblyContext->_id);

		}
#line 4156 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 194: /* loop: tREPEAT tWHILE expr '\n' stmtlist tENDREPEAT '\n'  */
#line 645 "engines/director/lingo/lingo-gr.y"
                                                        {
		(yyval.node) = new RepeatWhileNode((yyvsp[-4].node), (yyvsp[-2].nodelist)); }
#line 4163 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 195: /* loop: tREPEAT tWHILE expr error '\n' stmtlist tENDREPEAT '\n'  */
#line 647 "engines/director/lingo/lingo-gr.y"
                                                                  {
		TRIM_GARBAGE((yyval.node), new RepeatWhileNode((yyvsp[-5].node), (yyvsp[-2].nodelist))); }
#line 4170 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 196: /* loop: tREPEAT tWITH ID tEQ expr tTO expr '\n' stmtlist tENDREPEAT '\n'  */
#line 649 "engines/director/lingo/lingo-gr.y"
                                                                                       {
		(yyval.node) = new RepeatWithToNode((yyvsp[-8].s), (yyvsp[-6].node), false, (yyvsp[-4].node), (yyvsp[-2].nodelist)); }
#line 4177 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 197: /* loop: tREPEAT tWITH ID tEQ expr tTO expr error '\n' stmtlist tENDREPEAT '\n'  */
#line 651 "engines/director/lingo/lingo-gr.y"
                                                                                             {
		TRIM_GARBAGE((yyval.node), new RepeatWithToNode((yyvsp[-9].s), (yyvsp[-7].node), false, (yyvsp[-5].node), (yyvsp[-2].nodelist))); }
#line 4184 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 198: /* loop: tREPEAT tWITH ID tEQ expr tDOWN tTO expr '\n' stmtlist tENDREPEAT '\n'  */
#line 653 "engines/director/lingo/lingo-gr.y"
                                                                                             {
		(yyval.node) = new RepeatWithToNode((yyvsp[-9].s), (yyvsp[-7].node), true, (yyvsp[-4].node), (yyvsp[-2].nodelist)); }
#line 4191 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 199: /* loop: tREPEAT tWITH ID tEQ expr tDOWN tTO expr error '\n' stmtlist tENDREPEAT '\n'  */
#line 655 "engines/director/lingo/lingo-gr.y"
                                                                                                   {
		TRIM_GARBAGE((yyval.node), new RepeatWithToNode((yyvsp[-10].s), (yyvsp[-8].node), true, (yyvsp[-5].node), (yyvsp[-2].nodelist))); }
#line 4198 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 200: /* loop: tREPEAT tWITH ID tIN expr '\n' stmtlist tENDREPEAT '\n'  */
#line 657 "engines/director/lingo/lingo-gr.y"
                                                                  {
		(yyval.node) = new RepeatWithInNode((yyvsp[-6].s), (yyvsp[-4].node), (yyvsp[-2].nodelist)); }
#line 4205 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 201: /* loop: tREPEAT tWITH ID tIN expr error '\n' stmtlist tENDREPEAT '\n'  */
#line 659 "engines/director/lingo/lingo-gr.y"
                                                                        {
		TRIM_GARBAGE((yyval.node), new RepeatWithInNode((yyvsp[-7].s), (yyvsp[-5].node), (yyvsp[-2].nodelist))); }
#line 4212 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 202: /* tell: tTELL expr tTO stmtoneliner  */
#line 663 "engines/director/lingo/lingo-gr.y"
                                                                {
		NodeList *stmtlist = new NodeList;
		stmtlist->push_back((yyvsp[0].node));
		(yyval.node) = new TellNode((yyvsp[-2].node), stmtlist); }
#line 4221 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 203: /* tell: tTELL expr '\n' stmtlist tENDTELL '\n'  */
#line 667 "engines/director/lingo/lingo-gr.y"
                                                        {
		(yyval.node) = new TellNode((yyvsp[-4].node), (yyvsp[-2].nodelist)); }
#line 4228 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 204: /* tell: tTELL expr error '\n' stmtlist tENDTELL '\n'  */
#line 669 "engines/director/lingo/lingo-gr.y"
                                                        {
		TRIM_GARBAGE((yyval.node), new TellNode((yyvsp[-5].node), (yyvsp[-2].nodelist))); }
#line 4235 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 205: /* when: tWHEN '\n'  */
#line 673 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new WhenNode((yyvsp[-1].w).eventName, (yyvsp[-1].w).stmt); }
#line 4241 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 206: /* stmtlist: %empty  */
#line 675 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.nodelist) = new NodeList; }
#line 4247 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 208: /* nonemptystmtlist: stmtlistline  */
#line 680 "engines/director/lingo/lingo-gr.y"
                                                                {
		NodeList *list = new NodeList;
		if ((yyvsp[0].node)) {
			list->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = list; }
#line 4258 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 209: /* nonemptystmtlist: nonemptystmtlist stmtlistline  */
#line 686 "engines/director/lingo/lingo-gr.y"
                                                        {
		if ((yyvsp[0].node)) {
			(yyvsp[-1].nodelist)->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = (yyvsp[-1].nodelist); }
#line 4268 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 210: /* stmtlistline: '\n'  */
#line 693 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = nullptr; }
#line 4274 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 212: /* stmtlist_insideif: %empty  */
#line 697 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.nodelist) = new NodeList; }
#line 4280 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 214: /* nonemptystmtlist_insideif: stmtlistline_insideif  */
#line 702 "engines/director/lingo/lingo-gr.y"
                                                {
		NodeList *list = new NodeList;
		if ((yyvsp[0].node)) {
			list->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = list; }
#line 4291 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 215: /* nonemptystmtlist_insideif: nonemptystmtlist_insideif stmtlistline_insideif  */
#line 708 "engines/director/lingo/lingo-gr.y"
                                                                        {
		if ((yyvsp[0].node)) {
			(yyvsp[-1].nodelist)->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = (yyvsp[-1].nodelist); }
#line 4301 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 216: /* stmtlistline_insideif: '\n'  */
#line 715 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = nullptr; }
#line 4307 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 218: /* simpleexpr_nounarymath: tINT  */
#line 722 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new IntNode((yyvsp[0].i)); }
#line 4313 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 219: /* simpleexpr_nounarymath: tFLOAT  */
#line 723 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new FloatNode((yyvsp[0].f)); }
#line 4319 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 220: /* simpleexpr_nounarymath: tSYMBOL  */
#line 724 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new SymbolNode((yyvsp[0].s)); }
#line 4325 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 221: /* simpleexpr_nounarymath: tSTRING  */
#line 725 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new StringNode((yyvsp[0].s)); }
#line 4331 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 222: /* simpleexpr_nounarymath: tNOT simpleexpr  */
#line 726 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new UnaryOpNode(LC::c_not, (yyvsp[0].node)); }
#line 4337 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 223: /* simpleexpr_nounarymath: ID '(' ')'  */
#line 727 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new FuncNode((yyvsp[-2].s), new NodeList); }
#line 4343 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 224: /* simpleexpr_nounarymath: ID '(' nonemptyexprlist trailingcomma ')'  */
#line 728 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new FuncNode((yyvsp[-4].s), (yyvsp[-2].nodelist)); }
#line 4349 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 225: /* simpleexpr_nounarymath: ID '(' var expr_nounarymath trailingcomma ')'  */
#line 729 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `obj(method arg)`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back((yyvsp[-2].node));
		(yyval.node) = new FuncNode((yyvsp[-5].s), args); }
#line 4360 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 226: /* simpleexpr_nounarymath: ID '(' var expr_nounarymath ',' nonemptyexprlist trailingcomma ')'  */
#line 735 "engines/director/lingo/lingo-gr.y"
                                                                                                {
		// This matches `obj(method arg, ...)`
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-4].node));
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-5].node));
		(yyval.node) = new FuncNode((yyvsp[-7].s), (yyvsp[-2].nodelist)); }
#line 4370 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 227: /* simpleexpr_nounarymath: '(' expr ')'  */
#line 740 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = (yyvsp[-1].node); }
#line 4376 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 233: /* var: ID  */
#line 748 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new VarNode((yyvsp[0].s)); }
#line 4382 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 238: /* chunk: tFIELD refargs  */
#line 758 "engines/director/lingo/lingo-gr.y"
                                { (yyval.node) = new FuncNode(new Common::String("field"), (yyvsp[0].nodelist)); }
#line 4388 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 239: /* chunk: tCAST simpleexpr tOF tCASTLIB simpleexpr  */
#line 759 "engines/director/lingo/lingo-gr.y"
                                                         {
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back((yyvsp[0].node));
		(yyval.node) = new FuncNode(new Common::String("cast"), args);	}
#line 4398 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 240: /* chunk: tCAST refargs  */
#line 764 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new FuncNode(new Common::String("cast"), (yyvsp[0].nodelist)); }
#line 4404 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 241: /* chunk: tMEMBER simpleexpr tOF tCASTLIB simpleexpr  */
#line 765 "engines/director/lingo/lingo-gr.y"
                                                           {
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back((yyvsp[0].node));
		(yyval.node) = new FuncNode(new Common::String("member"), args);	}
#line 4414 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 242: /* chunk: tMEMBER refargs  */
#line 770 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new FuncNode(new Common::String("member"), (yyvsp[0].nodelist)); }
#line 4420 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 243: /* chunk: tCASTLIB refargs  */
#line 771 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new FuncNode(new Common::String("castLib"), (yyvsp[0].nodelist)); }
#line 4426 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 244: /* chunk: tCHAR expr tOF simpleexpr  */
#line 772 "engines/director/lingo/lingo-gr.y"
                                                {
		(yyval.node) = new ChunkExprNode(kChunkChar, (yyvsp[-2].node), nullptr, (yyvsp[0].node)); }
#line 4433 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 245: /* chunk: tCHAR expr tTO expr tOF simpleexpr  */
#line 774 "engines/director/lingo/lingo-gr.y"
                                                                {
		(yyval.node) = new ChunkExprNode(kChunkChar, (yyvsp[-4].node), (yyvsp[-2].node), (yyvsp[0].node)); }
#line 4440 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 246: /* chunk: tWORD expr tOF simpleexpr  */
#line 776 "engines/director/lingo/lingo-gr.y"
                                                {
		(yyval.node) = new ChunkExprNode(kChunkWord, (yyvsp[-2].node), nullptr, (yyvsp[0].node)); }
#line 4447 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 247: /* chunk: tWORD expr tTO expr tOF simpleexpr  */
#line 778 "engines/director/lingo/lingo-gr.y"
                                                                {
		(yyval.node) = new ChunkExprNode(kChunkWord, (yyvsp[-4].node), (yyvsp[-2].node), (yyvsp[0].node)); }
#line 4454 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 248: /* chunk: tITEM expr tOF simpleexpr  */
#line 780 "engines/director/lingo/lingo-gr.y"
                                                {
		(yyval.node) = new ChunkExprNode(kChunkItem, (yyvsp[-2].node), nullptr, (yyvsp[0].node)); }
#line 4461 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 249: /* chunk: tITEM expr tTO expr tOF simpleexpr  */
#line 782 "engines/director/lingo/lingo-gr.y"
                                                                {
		(yyval.node) = new ChunkExprNode(kChunkItem, (yyvsp[-4].node), (yyvsp[-2].node), (yyvsp[0].node)); }
#line 4468 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 250: /* chunk: tLINE expr tOF simpleexpr  */
#line 784 "engines/director/lingo/lingo-gr.y"
                                                {
		(yyval.node) = new ChunkExprNode(kChunkLine, (yyvsp[-2].node), nullptr, (yyvsp[0].node)); }
#line 4475 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 251: /* chunk: tLINE expr tTO expr tOF simpleexpr  */
#line 786 "engines/director/lingo/lingo-gr.y"
                                                                {
		(yyval.node) = new ChunkExprNode(kChunkLine, (yyvsp[-4].node), (yyvsp[-2].node), (yyvsp[0].node)); }
#line 4482 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 252: /* chunk: tTHE tLAST chunktype inof simpleexpr  */
#line 788 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new TheLastNode((yyvsp[-2].chunktype), (yyvsp[0].node)); }
#line 4488 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 253: /* chunktype: tCHAR  */
#line 791 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.chunktype) = kChunkChar; }
#line 4494 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 254: /* chunktype: tWORD  */
#line 792 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.chunktype) = kChunkWord; }
#line 4500 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 255: /* chunktype: tITEM  */
#line 793 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.chunktype) = kChunkItem; }
#line 4506 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 256: /* chunktype: tLINE  */
#line 794 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.chunktype) = kChunkLine; }
#line 4512 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 257: /* object: tSCRIPT refargs  */
#line 797 "engines/director/lingo/lingo-gr.y"
                                { (yyval.node) = new FuncNode(new Common::String("script"), (yyvsp[0].nodelist)); }
#line 4518 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 258: /* object: tWINDOW refargs  */
#line 798 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new FuncNode(new Common::String("window"), (yyvsp[0].nodelist)); }
#line 4524 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 259: /* refargs: simpleexpr  */
#line 801 "engines/director/lingo/lingo-gr.y"
                                                                                {
		// This matches `ref arg` and `ref(arg)`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[0].node));
		(yyval.nodelist) = args; }
#line 4534 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 260: /* refargs: '(' ')'  */
#line 806 "engines/director/lingo/lingo-gr.y"
                                                                                        {
		// This matches `ref()`
		(yyval.nodelist) = new NodeList; }
#line 4542 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 261: /* refargs: '(' expr ',' ')'  */
#line 809 "engines/director/lingo/lingo-gr.y"
                           {
		// This matches `ref(arg,)`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-2].node));
		(yyval.nodelist) = args; }
#line 4552 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 262: /* refargs: '(' expr ',' nonemptyexprlist trailingcomma ')'  */
#line 814 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `ref(arg, ...)`
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-4].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 4561 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 263: /* the: tTHE ID  */
#line 820 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheNode((yyvsp[0].s)); }
#line 4567 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 264: /* the: tTHE ID tOF theobj  */
#line 821 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheOfNode((yyvsp[-2].s), (yyvsp[0].node)); }
#line 4573 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 265: /* the: tTHE tNUMBER tOF theobj  */
#line 822 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheOfNode(new Common::String("number"), (yyvsp[0].node)); }
#line 4579 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 270: /* theobj: tMENUITEM simpleexpr tOF tMENU simpleexpr  */
#line 829 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new MenuItemNode((yyvsp[-3].node), (yyvsp[0].node)); }
#line 4585 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 271: /* theobj: tSOUND simpleexpr  */
#line 830 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SoundNode((yyvsp[0].node)); }
#line 4591 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 272: /* theobj: tSPRITE simpleexpr  */
#line 831 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SpriteNode((yyvsp[0].node)); }
#line 4597 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 273: /* menu: tMENU simpleexpr  */
#line 834 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new MenuNode((yyvsp[0].node)); }
#line 4603 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 274: /* thedatetime: tTHE tABBREVIATED tDATE  */
#line 836 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new TheDateTimeNode(kTheAbbr, kTheDate); }
#line 4609 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 275: /* thedatetime: tTHE tABBREVIATED tTIME  */
#line 837 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheDateTimeNode(kTheAbbr, kTheTime); }
#line 4615 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 276: /* thedatetime: tTHE tABBREV tDATE  */
#line 838 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheDateTimeNode(kTheAbbr, kTheDate); }
#line 4621 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 277: /* thedatetime: tTHE tABBREV tTIME  */
#line 839 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheDateTimeNode(kTheAbbr, kTheTime); }
#line 4627 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 278: /* thedatetime: tTHE tABBR tDATE  */
#line 840 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheDateTimeNode(kTheAbbr, kTheDate); }
#line 4633 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 279: /* thedatetime: tTHE tABBR tTIME  */
#line 841 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheDateTimeNode(kTheAbbr, kTheTime); }
#line 4639 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 280: /* thedatetime: tTHE tLONG tDATE  */
#line 842 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheDateTimeNode(kTheLong, kTheDate); }
#line 4645 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 281: /* thedatetime: tTHE tLONG tTIME  */
#line 843 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheDateTimeNode(kTheLong, kTheTime); }
#line 4651 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 282: /* thedatetime: tTHE tSHORT tDATE  */
#line 844 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheDateTimeNode(kTheShort, kTheDate); }
#line 4657 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 283: /* thedatetime: tTHE tSHORT tTIME  */
#line 845 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheDateTimeNode(kTheShort, kTheTime); }
#line 4663 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 284: /* thenumberof: tTHE tNUMBER tOF tCHARS inof simpleexpr  */
#line 849 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfChars, (yyvsp[0].node)); }
#line 4669 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 285: /* thenumberof: tTHE tNUMBER tOF tWORDS inof simpleexpr  */
#line 850 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfWords, (yyvsp[0].node)); }
#line 4675 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 286: /* thenumberof: tTHE tNUMBER tOF tITEMS inof simpleexpr  */
#line 851 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfItems, (yyvsp[0].node)); }
#line 4681 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 287: /* thenumberof: tTHE tNUMBER tOF tLINES inof simpleexpr  */
#line 852 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfLines, (yyvsp[0].node)); }
#line 4687 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 288: /* thenumberof: tTHE tNUMBER tOF tMENUITEMS inof menu  */
#line 853 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfMenuItems, (yyvsp[0].node)); }
#line 4693 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 289: /* thenumberof: tTHE tNUMBER tOF tMENUS  */
#line 854 "engines/director/lingo/lingo-gr.y"
                                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfMenus, nullptr); }
#line 4699 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 290: /* thenumberof: tTHE tNUMBER tOF tXTRAS  */
#line 855 "engines/director/lingo/lingo-gr.y"
                                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfXtras, nullptr); }
#line 4705 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 291: /* thenumberof: tTHE tNUMBER tOF tCASTLIBS  */
#line 856 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheNumberOfNode(kNumberOfCastlibs, nullptr); }
#line 4711 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 294: /* writablethe: tTHE ID  */
#line 861 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNode((yyvsp[0].s)); }
#line 4717 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 295: /* writablethe: tTHE ID tOF writabletheobj  */
#line 862 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new TheOfNode((yyvsp[-2].s), (yyvsp[0].node)); }
#line 4723 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 297: /* writabletheobj: tMENU expr_noeq  */
#line 866 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new MenuNode((yyvsp[0].node)); }
#line 4729 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 298: /* writabletheobj: tMENUITEM expr_noeq tOF tMENU expr_noeq  */
#line 867 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new MenuItemNode((yyvsp[-3].node), (yyvsp[0].node)); }
#line 4735 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 299: /* writabletheobj: tSOUND expr_noeq  */
#line 868 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SoundNode((yyvsp[0].node)); }
#line 4741 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 300: /* writabletheobj: tSPRITE expr_noeq  */
#line 869 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SpriteNode((yyvsp[0].node)); }
#line 4747 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 301: /* list: '[' exprlist ']'  */
#line 872 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new ListNode((yyvsp[-1].nodelist)); }
#line 4753 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 302: /* list: '[' ':' ']'  */
#line 873 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PropListNode(new NodeList); }
#line 4759 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 303: /* list: '[' proplist ']'  */
#line 874 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PropListNode((yyvsp[-1].nodelist)); }
#line 4765 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 304: /* proplist: proppair  */
#line 880 "engines/director/lingo/lingo-gr.y"
                                                        {
		NodeList *list = new NodeList;
		list->push_back((yyvsp[0].node));
		(yyval.nodelist) = list; }
#line 4774 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 305: /* proplist: proplist ',' proppair  */
#line 884 "engines/director/lingo/lingo-gr.y"
                                                {
		(yyvsp[-2].nodelist)->push_back((yyvsp[0].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 4782 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 306: /* proplist: proplist ',' expr  */
#line 887 "engines/director/lingo/lingo-gr.y"
                                        {
		(yyvsp[-2].nodelist)->push_back((yyvsp[0].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 4790 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 307: /* proppair: tSYMBOL ':' expr  */
#line 892 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new PropPairNode(new SymbolNode((yyvsp[-2].s)), (yyvsp[0].node)); }
#line 4796 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 308: /* proppair: ID ':' expr  */
#line 893 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PropPairNode(new SymbolNode((yyvsp[-2].s)), (yyvsp[0].node)); }
#line 4802 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 309: /* proppair: tSTRING ':' expr  */
#line 894 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PropPairNode(new StringNode((yyvsp[-2].s)), (yyvsp[0].node)); }
#line 4808 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 310: /* proppair: tINT ':' expr  */
#line 895 "engines/director/lingo/lingo-gr.y"
                                    { (yyval.node) = new PropPairNode(new IntNode((yyvsp[-2].i)), (yyvsp[0].node)); }
#line 4814 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 311: /* proppair: tFLOAT ':' expr  */
#line 896 "engines/director/lingo/lingo-gr.y"
                                    { (yyval.node) = new PropPairNode(new FloatNode((yyvsp[-2].f)), (yyvsp[0].node)); }
#line 4820 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 312: /* unarymath: '+' simpleexpr  */
#line 899 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = (yyvsp[0].node); }
#line 4826 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 313: /* unarymath: '-' simpleexpr  */
#line 900 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new UnaryOpNode(LC::c_negate, (yyvsp[0].node)); }
#line 4832 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 318: /* expr: expr '+' expr  */
#line 910 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_add, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 4838 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 319: /* expr: expr '-' expr  */
#line 911 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_sub, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 4844 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 320: /* expr: expr '*' expr  */
#line 912 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_mul, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 4850 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 321: /* expr: expr '/' expr  */
#line 913 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_div, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 4856 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 322: /* expr: expr tMOD expr  */
#line 914 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_mod, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 4862 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 323: /* expr: expr '>' expr  */
#line 915 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_gt, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 4868 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 324: /* expr: expr '<' expr  */
#line 916 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_lt, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 4874 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 325: /* expr: expr tEQ expr  */
#line 917 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_eq, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 4880 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 326: /* expr: expr tNEQ expr  */
#line 918 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_neq, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 4886 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 327: /* expr: expr tGE expr  */
#line 919 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_ge, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 4892 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 328: /* expr: expr tLE expr  */
#line 920 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_le, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 4898 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 329: /* expr: expr tAND expr  */
#line 921 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_and, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 4904 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 330: /* expr: expr tOR expr  */
#line 922 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_or, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 4910 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 331: /* expr: expr '&' expr  */
#line 923 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_ampersand, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 4916 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 332: /* expr: expr tCONCAT expr  */
#line 924 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_concat, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 4922 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 333: /* expr: expr tCONTAINS expr  */
#line 925 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_contains, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 4928 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 334: /* expr: expr tSTARTS expr  */
#line 926 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_starts, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 4934 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 337: /* expr_nounarymath: expr_nounarymath '+' expr  */
#line 935 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_add, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 4940 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 338: /* expr_nounarymath: expr_nounarymath '-' expr  */
#line 936 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_sub, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 4946 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 339: /* expr_nounarymath: expr_nounarymath '*' expr  */
#line 937 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_mul, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 4952 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 340: /* expr_nounarymath: expr_nounarymath '/' expr  */
#line 938 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_div, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 4958 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 341: /* expr_nounarymath: expr_nounarymath tMOD expr  */
#line 939 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_mod, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 4964 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 342: /* expr_nounarymath: expr_nounarymath '>' expr  */
#line 940 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_gt, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 4970 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 343: /* expr_nounarymath: expr_nounarymath '<' expr  */
#line 941 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_lt, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 4976 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 344: /* expr_nounarymath: expr_nounarymath tEQ expr  */
#line 942 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_eq, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 4982 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 345: /* expr_nounarymath: expr_nounarymath tNEQ expr  */
#line 943 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_neq, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 4988 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 346: /* expr_nounarymath: expr_nounarymath tGE expr  */
#line 944 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_ge, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 4994 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 347: /* expr_nounarymath: expr_nounarymath tLE expr  */
#line 945 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_le, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5000 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 348: /* expr_nounarymath: expr_nounarymath tAND expr  */
#line 946 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_and, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5006 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 349: /* expr_nounarymath: expr_nounarymath tOR expr  */
#line 947 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_or, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5012 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 350: /* expr_nounarymath: expr_nounarymath '&' expr  */
#line 948 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_ampersand, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5018 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 351: /* expr_nounarymath: expr_nounarymath tCONCAT expr  */
#line 949 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new BinaryOpNode(LC::c_concat, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5024 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 352: /* expr_nounarymath: expr_nounarymath tCONTAINS expr  */
#line 950 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new BinaryOpNode(LC::c_contains, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5030 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 353: /* expr_nounarymath: expr_nounarymath tSTARTS expr  */
#line 951 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new BinaryOpNode(LC::c_starts, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5036 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 356: /* expr_noeq: expr_noeq '+' expr_noeq  */
#line 956 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_add, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5042 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 357: /* expr_noeq: expr_noeq '-' expr_noeq  */
#line 957 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_sub, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5048 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 358: /* expr_noeq: expr_noeq '*' expr_noeq  */
#line 958 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_mul, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5054 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 359: /* expr_noeq: expr_noeq '/' expr_noeq  */
#line 959 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_div, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5060 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 360: /* expr_noeq: expr_noeq tMOD expr_noeq  */
#line 960 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_mod, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5066 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 361: /* expr_noeq: expr_noeq '>' expr_noeq  */
#line 961 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_gt, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5072 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 362: /* expr_noeq: expr_noeq '<' expr_noeq  */
#line 962 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_lt, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5078 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 363: /* expr_noeq: expr_noeq tNEQ expr_noeq  */
#line 963 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_neq, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5084 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 364: /* expr_noeq: expr_noeq tGE expr_noeq  */
#line 964 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_ge, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5090 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 365: /* expr_noeq: expr_noeq tLE expr_noeq  */
#line 965 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_le, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5096 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 366: /* expr_noeq: expr_noeq tAND expr_noeq  */
#line 966 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_and, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5102 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 367: /* expr_noeq: expr_noeq tOR expr_noeq  */
#line 967 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_or, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5108 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 368: /* expr_noeq: expr_noeq '&' expr_noeq  */
#line 968 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_ampersand, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5114 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 369: /* expr_noeq: expr_noeq tCONCAT expr_noeq  */
#line 969 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_concat, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5120 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 370: /* expr_noeq: expr_noeq tCONTAINS expr_noeq  */
#line 970 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new BinaryOpNode(LC::c_contains, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5126 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 371: /* expr_noeq: expr_noeq tSTARTS expr_noeq  */
#line 971 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_starts, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5132 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 372: /* sprite: tSPRITE expr tINTERSECTS simpleexpr  */
#line 974 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new IntersectsNode((yyvsp[-2].node), (yyvsp[0].node)); }
#line 5138 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 373: /* sprite: tSPRITE expr tWITHIN simpleexpr  */
#line 975 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new WithinNode((yyvsp[-2].node), (yyvsp[0].node)); }
#line 5144 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 374: /* exprlist: %empty  */
#line 978 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.nodelist) = new NodeList; }
#line 5150 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 376: /* nonemptyexprlist: expr  */
#line 982 "engines/director/lingo/lingo-gr.y"
                                                        {
		NodeList *list = new NodeList;
		list->push_back((yyvsp[0].node));
		(yyval.nodelist) = list; }
#line 5159 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 377: /* nonemptyexprlist: nonemptyexprlist ',' expr  */
#line 986 "engines/director/lingo/lingo-gr.y"
                                                {
		(yyvsp[-2].nodelist)->push_back((yyvsp[0].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 5167 "engines/director/lingo/lingo-gr.cpp"
    break;


#line 5171 "engines/director/lingo/lingo-gr.cpp"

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

#line 991 "engines/director/lingo/lingo-gr.y"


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
