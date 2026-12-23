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
  YYSYMBOL_95_ = 95,                       /* '<'  */
  YYSYMBOL_96_ = 96,                       /* '>'  */
  YYSYMBOL_97_ = 97,                       /* '&'  */
  YYSYMBOL_98_ = 98,                       /* '+'  */
  YYSYMBOL_99_ = 99,                       /* '-'  */
  YYSYMBOL_100_ = 100,                     /* '*'  */
  YYSYMBOL_101_ = 101,                     /* '/'  */
  YYSYMBOL_102_n_ = 102,                   /* '\n'  */
  YYSYMBOL_103_ = 103,                     /* ','  */
  YYSYMBOL_104_ = 104,                     /* '('  */
  YYSYMBOL_105_ = 105,                     /* ')'  */
  YYSYMBOL_106_ = 106,                     /* '['  */
  YYSYMBOL_107_ = 107,                     /* ']'  */
  YYSYMBOL_108_ = 108,                     /* ':'  */
  YYSYMBOL_YYACCEPT = 109,                 /* $accept  */
  YYSYMBOL_script = 110,                   /* script  */
  YYSYMBOL_scriptpartlist = 111,           /* scriptpartlist  */
  YYSYMBOL_scriptpart = 112,               /* scriptpart  */
  YYSYMBOL_macro = 113,                    /* macro  */
  YYSYMBOL_factory = 114,                  /* factory  */
  YYSYMBOL_method = 115,                   /* method  */
  YYSYMBOL_methodlist = 116,               /* methodlist  */
  YYSYMBOL_nonemptymethodlist = 117,       /* nonemptymethodlist  */
  YYSYMBOL_methodlistline = 118,           /* methodlistline  */
  YYSYMBOL_handler = 119,                  /* handler  */
  YYSYMBOL_endargdef = 120,                /* endargdef  */
  YYSYMBOL_CMDID = 121,                    /* CMDID  */
  YYSYMBOL_ID = 122,                       /* ID  */
  YYSYMBOL_idlist = 123,                   /* idlist  */
  YYSYMBOL_nonemptyidlist = 124,           /* nonemptyidlist  */
  YYSYMBOL_stmt = 125,                     /* stmt  */
  YYSYMBOL_stmt_insideif = 126,            /* stmt_insideif  */
  YYSYMBOL_stmtoneliner = 127,             /* stmtoneliner  */
  YYSYMBOL_proc = 128,                     /* proc  */
  YYSYMBOL_cmdargs = 129,                  /* cmdargs  */
  YYSYMBOL_cmdarglist = 130,               /* cmdarglist  */
  YYSYMBOL_trailingcomma = 131,            /* trailingcomma  */
  YYSYMBOL_frameargs = 132,                /* frameargs  */
  YYSYMBOL_asgn = 133,                     /* asgn  */
  YYSYMBOL_to = 134,                       /* to  */
  YYSYMBOL_definevars = 135,               /* definevars  */
  YYSYMBOL_ifstmt = 136,                   /* ifstmt  */
  YYSYMBOL_ifelsestmt = 137,               /* ifelsestmt  */
  YYSYMBOL_endif = 138,                    /* endif  */
  YYSYMBOL_loop = 139,                     /* loop  */
  YYSYMBOL_tell = 140,                     /* tell  */
  YYSYMBOL_when = 141,                     /* when  */
  YYSYMBOL_stmtlist = 142,                 /* stmtlist  */
  YYSYMBOL_nonemptystmtlist = 143,         /* nonemptystmtlist  */
  YYSYMBOL_stmtlistline = 144,             /* stmtlistline  */
  YYSYMBOL_stmtlist_insideif = 145,        /* stmtlist_insideif  */
  YYSYMBOL_nonemptystmtlist_insideif = 146, /* nonemptystmtlist_insideif  */
  YYSYMBOL_stmtlistline_insideif = 147,    /* stmtlistline_insideif  */
  YYSYMBOL_simpleexpr_nounarymath = 148,   /* simpleexpr_nounarymath  */
  YYSYMBOL_call = 149,                     /* call  */
  YYSYMBOL_dotted = 150,                   /* dotted  */
  YYSYMBOL_dotobj = 151,                   /* dotobj  */
  YYSYMBOL_stmtdotobj = 152,               /* stmtdotobj  */
  YYSYMBOL_var = 153,                      /* var  */
  YYSYMBOL_varorchunk = 154,               /* varorchunk  */
  YYSYMBOL_varorthe = 155,                 /* varorthe  */
  YYSYMBOL_chunk = 156,                    /* chunk  */
  YYSYMBOL_chunktype = 157,                /* chunktype  */
  YYSYMBOL_object = 158,                   /* object  */
  YYSYMBOL_refargs = 159,                  /* refargs  */
  YYSYMBOL_the = 160,                      /* the  */
  YYSYMBOL_theobj = 161,                   /* theobj  */
  YYSYMBOL_menu = 162,                     /* menu  */
  YYSYMBOL_thedatetime = 163,              /* thedatetime  */
  YYSYMBOL_thenumberof = 164,              /* thenumberof  */
  YYSYMBOL_inof = 165,                     /* inof  */
  YYSYMBOL_writablethe = 166,              /* writablethe  */
  YYSYMBOL_writabletheobj = 167,           /* writabletheobj  */
  YYSYMBOL_list = 168,                     /* list  */
  YYSYMBOL_proplist = 169,                 /* proplist  */
  YYSYMBOL_proppair = 170,                 /* proppair  */
  YYSYMBOL_unarymath = 171,                /* unarymath  */
  YYSYMBOL_simpleexpr = 172,               /* simpleexpr  */
  YYSYMBOL_expr = 173,                     /* expr  */
  YYSYMBOL_expr_nounarymath = 174,         /* expr_nounarymath  */
  YYSYMBOL_expr_noeq = 175,                /* expr_noeq  */
  YYSYMBOL_sprite = 176,                   /* sprite  */
  YYSYMBOL_spriteref = 177,                /* spriteref  */
  YYSYMBOL_exprlist = 178,                 /* exprlist  */
  YYSYMBOL_nonemptyexprlist = 179          /* nonemptyexprlist  */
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
#define YYFINAL  214
/* YYLAST -- Last index in YYTABLE.  */
#define YYLAST   6650

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  109
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  71
/* YYNRULES -- Number of rules.  */
#define YYNRULES  403
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  834

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   349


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
     102,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,    97,     2,
     104,   105,   100,    98,   103,    99,     2,   101,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,   108,     2,
      95,     2,    96,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,   106,     2,   107,     2,     2,     2,     2,     2,     2,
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
      85,    86,    87,    88,    89,    90,    91,    92,    93,    94
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,   240,   240,   242,   248,   255,   256,   257,   258,   259,
     260,   289,   290,   295,   296,   299,   300,   303,   304,   307,
     313,   320,   321,   322,   327,   331,   335,   337,   341,   342,
     343,   350,   351,   352,   353,   354,   355,   356,   357,   358,
     359,   360,   361,   362,   363,   364,   365,   366,   367,   368,
     369,   370,   371,   372,   373,   374,   375,   376,   377,   378,
     379,   380,   381,   382,   383,   384,   385,   386,   387,   388,
     389,   390,   391,   392,   393,   394,   395,   396,   397,   398,
     401,   402,   403,   404,   405,   406,   407,   408,   409,   410,
     411,   412,   413,   414,   415,   416,   417,   418,   419,   420,
     423,   424,   425,   428,   432,   442,   443,   446,   447,   448,
     449,   450,   451,   454,   455,   456,   459,   460,   461,   462,
     463,   464,   465,   466,   467,   468,   469,   470,   471,   472,
     473,   478,   479,   480,   481,   482,   483,   484,   485,   486,
     487,   488,   489,   490,   491,   492,   493,   494,   495,   498,
     501,   506,   508,   511,   516,   520,   526,   536,   541,   546,
     549,   554,   554,   560,   565,   571,   577,   583,   591,   592,
     593,   594,   595,   596,   597,   598,   601,   602,   603,   604,
     605,   608,   608,   610,   611,   612,   613,   614,   615,   618,
     622,   624,   628,   634,   638,   642,   646,   653,   655,   657,
     659,   661,   663,   665,   667,   669,   673,   677,   679,   683,
     685,   686,   690,   696,   703,   704,   707,   708,   712,   718,
     725,   726,   732,   733,   734,   735,   736,   737,   738,   739,
     745,   750,   751,   752,   753,   754,   755,   758,   759,   763,
     764,   765,   768,   769,   770,   771,   772,   775,   776,   777,
     778,   782,   783,   784,   787,   788,   791,   793,   794,   797,
     798,   799,   802,   803,   808,   809,   814,   815,   816,   818,
     820,   822,   824,   826,   828,   830,   832,   835,   836,   837,
     838,   841,   842,   843,   846,   851,   854,   859,   865,   866,
     867,   868,   869,   872,   873,   874,   875,   876,   879,   881,
     882,   883,   884,   885,   886,   887,   888,   889,   890,   894,
     895,   896,   897,   898,   899,   900,   901,   904,   904,   906,
     907,   910,   911,   912,   913,   914,   917,   918,   919,   925,
     929,   932,   937,   938,   939,   940,   941,   944,   945,   948,
     949,   953,   954,   955,   956,   957,   958,   959,   960,   961,
     962,   963,   964,   965,   966,   967,   968,   969,   970,   971,
     978,   979,   980,   981,   982,   983,   984,   985,   986,   987,
     988,   989,   990,   991,   992,   993,   994,   995,   996,   999,
    1000,  1001,  1002,  1003,  1004,  1005,  1006,  1007,  1008,  1009,
    1010,  1011,  1012,  1013,  1014,  1015,  1016,  1019,  1020,  1025,
    1028,  1029,  1032,  1036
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
  "simpleexpr_nounarymath", "call", "dotted", "dotobj", "stmtdotobj",
  "var", "varorchunk", "varorthe", "chunk", "chunktype", "object",
  "refargs", "the", "theobj", "menu", "thedatetime", "thenumberof", "inof",
  "writablethe", "writabletheobj", "list", "proplist", "proppair",
  "unarymath", "simpleexpr", "expr", "expr_nounarymath", "expr_noeq",
  "sprite", "spriteref", "exprlist", "nonemptyexprlist", YY_NULLPTR
  };
  return yy_sname[yysymbol];
}
#endif

#define YYPACT_NINF (-675)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-342)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
    4869,  -675,  5330,  -675,  -675,  -675,  -675,  -675,  -675,   218,
    -675,    23,  -675,  5330,  3032,   218,  3135,  -675,  -675,  5330,
    1279,  -675,   -14,  -675,  -675,  3238,   110,  5415,  -675,   -64,
    -675,  -675,  5330,  3238,  3032,  5330,  -675,  -675,  -675,  -675,
    -675,  -675,  -675,  -675,  -675,  -675,  -675,  -675,  -675,  -675,
    -675,  -675,  -675,  -675,  -675,  -675,  -675,  5330,  -675,  -675,
    -675,  -675,  -675,  3135,  5330,  5330,   -40,  5670,  -675,    65,
    4869,  -675,  -675,  -675,  -675,  2105,  -675,  -675,  -675,  -675,
    -675,  -675,  -675,  -675,  -675,  -675,  -675,    69,    36,  -675,
    -675,  -675,  -675,  -675,  -675,  -675,  -675,  -675,  -675,  -675,
    -675,  -675,  -675,  -675,  -675,  -675,  -675,  -675,  -675,  -675,
    -675,  -675,  -675,  -675,   100,  -675,  -675,  3341,  3341,  3341,
    3341,  3135,  3135,  3135,  3135,    14,    35,     7,    51,  -675,
    -675,    54,    21,  -675,  -675,  -675,  -675,  3341,  3444,  3547,
    3650,  3753,  3856,  3135,  3135,  3959,  3135,  3135,  3135,  3135,
    5500,  4062,  3959,  3959,  2208,  1382,    22,    56,  4577,    59,
    -675,   120,   122,   124,  -675,  -675,  -675,  -675,  -675,  -675,
    -675,  -675,  -675,  1487,  -675,  -675,    70,  3135,  5831,  5330,
      46,  -675,   117,    74,    75,  1590,  5330,  3135,    67,    89,
      92,    94,   133,   154,   156,  -675,  -675,   151,  -675,     6,
    -675,  -675,    78,    79,  1693,    85,    87,    88,   137,    44,
      95,  5330,  -675,  -675,  -675,  -675,  3135,  2311,    97,  1796,
      26,  3135,  -675,  5330,  4165,  2414,  -675,   150,  -675,  -675,
    -675,   159,  -675,  1061,  1134,  1169,  5719,   219,   109,  -675,
    -675,   119,  -675,   149,  -675,  5330,  2414,  2414,  -675,  2414,
    -675,  2414,  2414,  1899,  6467,  -675,   -39,   -19,    -3,    34,
      41,   219,   194,   233,  3135,  6436,  6453,  -675,  -675,  -675,
    4680,  5844,   158,   160,   166,   179,   181,    12,   182,  -675,
    6467,   193,   211,  2517,   207,  -675,  3135,  -675,  -675,  6523,
    -675,   213,  -675,   215,   287,  3135,  3135,  3135,  3135,  3135,
    3135,  3135,  3135,  3135,  3135,  3135,  3135,  3135,  3135,  3135,
    3135,  3135,  3135,  -675,  6523,   228,  -675,  6110,  4776,   102,
    -675,   229,  -675,   231,  -675,   232,  -675,  5585,  5585,  5585,
      25,   206,  3135,  3135,  3135,  3135,  3135,  3135,  2517,     8,
    -675,  -675,  3135,   240,    33,   241,  -675,  3135,   242,  -675,
     243,  -675,   246,  -675,  4268,   247,  5670,  4961,   248,  -675,
     103,   731,   312,  5865,   249,  -675,  3135,  -675,  2620,   824,
    -675,  -675,  -675,  5925,   325,   337,  3959,  3135,  3959,  3135,
    3959,  3135,  3959,  3135,  -675,  -675,  -675,  -675,    16,  -675,
    -675,  -675,  -675,  5938,  5951,  6011,  6024,  6037,   324,  6523,
    -675,  -675,  -675,  -675,  -675,  -675,  -675,  -675,  -675,  -675,
    2002,  4371,  6123,  3959,  3959,  6295,  2723,  -675,  3135,  3135,
    3135,  3135,  -675,  3135,  4474,  -675,  -675,  3135,  -675,  4680,
     252,  -675,  6467,  3135,  3135,  3135,  3135,  3135,  3135,  3135,
    3135,  3135,  3135,  3135,  3135,  3135,  3135,  3135,  3135,  3135,
    -675,  2826,  3135,   172,   172,   172,   172,  6549,  6549,  -675,
     147,   172,   172,   172,   172,   147,    83,    83,  -675,  -675,
    6467,  -675,   264,  5237,   346,   265,  4961,  -675,  -675,  -675,
    3341,  3341,  3341,    14,  -675,  -675,   104,  -675,   106,   107,
    3135,  3135,   266,  4961,  6183,  6196,  6209,  6097,  6269,  6282,
     883,    33,  5330,  5330,  -675,  -675,  -675,    33,  -675,  -675,
    6366,  -675,  -675,  -675,  3135,  3135,  3135,  4062,  -675,  -675,
    4961,  -675,  -675,  -675,   278,  4961,  -675,  -675,   270,  4961,
     271,  -675,  2723,   365,  -675,  6379,   279,   252,   280,  -675,
    2929,  3959,  3959,  -675,   940,  -675,  5739,  -675,  5752,  -675,
    5775,  -675,  -675,  3959,   371,   375,   376,  2929,   377,   378,
    3135,    16,    16,    16,    16,  3959,  -675,  3959,    16,  -675,
    -675,  3959,  4165,  -675,  -675,  -675,  -675,   379,  -675,  -675,
    3135,   284,  -675,   252,  6467,  6467,  6467,  6467,  6467,  -675,
    6467,  6467,  6353,  3135,   285,   172,   172,   172,   172,  6549,
    6549,  -675,   147,   172,   172,   172,   172,   147,    83,    83,
    -675,  -675,  -675,   252,  6467,  5237,  -675,  -675,    20,  5237,
    -675,  5053,  4961,  -675,   290,  -675,   291,  -675,   292,  -675,
     904,   357,  4961,   304,  -675,  -675,  -675,  3135,  -675,  -675,
    -675,   295,  -675,  -675,   121,  5330,  -675,  -675,  -675,  6536,
    -675,  5809,  6536,  -675,  6536,   305,   298,  -675,  4961,   391,
    -675,   252,  -675,  -675,   297,  -675,  -675,   252,  -675,  -675,
    3959,  3959,  3959,  3959,  -675,   252,  6467,  3959,  3959,  3959,
    3959,  -675,   380,   335,  -675,  -675,   252,  -675,   306,  3135,
     313,  -675,   314,   326,  5145,   318,  -675,  -675,  5237,  -675,
    -675,  -675,  -675,  -675,   319,  4961,   384,  3135,   332,   323,
     252,  -675,  -675,   118,  3135,  3135,  3135,  3135,  3135,  3135,
    3135,  3135,  3135,  3135,  3135,  3135,  3135,  3135,  3135,  3135,
     352,   328,  -675,   418,  5330,   322,   330,   329,  -675,  -675,
    -675,  -675,   331,  -675,  -675,  -675,  -675,   361,  3959,  -675,
     336,  -675,   252,  -675,  -675,  -675,  5237,  -675,  -675,   326,
    4961,   348,  3135,   970,   341,  -675,   339,   343,  4961,   239,
     239,   239,  5004,  5004,  -675,   263,   239,   239,   239,   239,
     263,   139,   139,  -675,  -675,  3135,  -675,  5330,   129,   437,
    -675,  -675,   438,  3959,  -675,   344,   326,  -675,   356,   358,
    1031,   359,  4961,  -675,  -675,  4961,  -675,  6536,   140,  -675,
    -675,  -675,  -675,   360,  -675,   362,  4961,  4961,   373,  -675,
    -675,  -675,  4961,   374,   382,   366,   383,   367,   368,  -675,
     369,  -675,  -675,  -675
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int16 yydefact[] =
{
       0,    31,    28,    37,    44,    66,    75,    56,    38,    42,
      43,     0,    45,   100,   149,    46,     0,    47,    49,     0,
       0,    60,    61,    63,    64,   149,    65,     0,    73,     0,
      76,    74,     0,   149,   149,   100,    35,    36,    39,    40,
      50,    51,    53,    54,    78,    79,    32,    33,    34,    55,
      68,    41,    52,    57,    58,    59,    62,    71,    72,    69,
      70,    48,    77,     0,   100,     0,     0,    67,     5,     0,
       2,     3,     6,     7,     8,   149,     9,   105,   107,   113,
     114,   115,   108,   109,   110,   111,   112,     0,     0,    82,
      42,    81,    83,    85,    86,    46,    87,    89,    96,    61,
      95,    65,    97,    99,    84,    92,    93,    88,    71,    98,
      94,    91,    90,    67,     0,    80,    29,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   135,
     103,     0,   101,   222,   223,   225,   224,    37,    44,    66,
      75,    56,    38,    45,    60,     0,    39,    50,    53,    78,
      71,    70,     0,     0,     0,   400,   256,     0,   161,     0,
     339,   227,   228,     0,   232,   233,   234,   235,   291,   292,
     236,   340,   341,   161,   342,   283,     0,     0,     0,   100,
       0,   137,     0,     0,     0,   161,     0,     0,    44,    66,
      75,    56,    38,    70,   256,   242,   243,     0,   259,     0,
     260,   209,     0,     0,   161,     0,     0,     0,   319,     0,
       0,   100,   106,   148,     1,     4,     0,     0,     0,   161,
       0,     0,    10,     0,    70,     0,   264,   284,   262,   284,
     266,   284,   267,     0,     0,     0,     0,     0,     0,   141,
     136,     0,   133,     0,   183,   102,     0,     0,   281,     0,
     282,     0,     0,   163,   164,   226,    32,    33,    34,    55,
      68,    52,    62,   288,     0,   399,     0,   337,   338,   152,
     232,     0,   222,   223,   225,   224,     0,   256,     0,   329,
     402,     0,   401,     0,     0,   120,   162,   151,   360,   160,
     361,     0,   122,   239,    63,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   162,   150,   158,     0,   143,     0,     0,     0,
     138,     0,   139,     0,   131,     0,   118,    49,    35,    36,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   261,
     181,   182,     0,     0,    17,     0,   128,    76,     0,   124,
       0,   126,     0,   187,     0,     0,     0,   210,     0,   185,
       0,     0,   152,     0,     0,   116,     0,   145,     0,     0,
      30,   399,   285,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   277,   279,   280,   278,     0,   142,
     134,   184,   104,     0,     0,     0,     0,     0,    63,   167,
     299,   300,   301,   302,   303,   304,   305,   306,   307,   308,
       0,     0,     0,     0,     0,   161,     0,   231,     0,     0,
       0,     0,   327,     0,     0,   328,   326,     0,   237,   232,
     161,   121,   159,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     123,     0,     0,   352,   353,   350,   351,   354,   355,   347,
     357,   358,   359,   349,   348,   356,   343,   344,   345,   346,
     157,   144,     0,   216,   189,     0,   210,   140,   132,   119,
      44,    56,    38,    71,   256,   257,     0,   258,     0,     0,
       0,     0,     0,   210,     0,     0,     0,     0,     0,     0,
       0,    17,    28,     0,    21,    22,    13,    18,    19,   129,
       0,   125,   127,   188,    57,    58,    69,    70,   320,   321,
     210,   206,   214,   215,     0,   211,   212,   186,     0,   210,
       0,   176,     0,   231,   117,     0,   254,   161,     0,   179,
       0,     0,     0,   268,     0,   272,     0,   274,     0,   270,
       0,   317,   318,     0,   231,   231,   231,     0,   231,   231,
       0,    40,    51,    54,    79,    57,   314,    58,    59,   315,
     316,    69,    70,   290,   294,   293,   289,   231,   397,   398,
     162,     0,   153,   161,   335,   336,   334,   332,   333,   330,
     331,   403,   161,   162,     0,   371,   372,   369,   370,   373,
     374,   366,   376,   377,   378,   368,   367,   375,   362,   363,
     364,   365,   240,   161,   166,   216,   220,   221,   196,   217,
     218,     0,   210,    11,     0,   168,     0,   170,     0,   172,
       0,     0,   210,     0,   250,   248,   249,     0,   245,   247,
     244,     0,   174,    14,     0,   100,    20,   130,   379,   322,
     380,     0,   324,   379,   325,     0,     0,   213,   210,    26,
     177,   161,   178,   146,     0,   180,   286,   161,   263,   265,
       0,     0,     0,     0,   276,   161,   165,     0,     0,     0,
       0,   298,     0,     0,   296,   297,   161,   155,     0,   162,
       0,   238,     0,   196,     0,     0,   190,   219,   216,   192,
      12,   169,   171,   173,     0,   210,     0,     0,     0,     0,
     161,   175,    23,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   207,    27,    28,     0,   255,     0,   269,   273,
     275,   271,     0,   309,   311,   312,   310,     0,     0,   313,
       0,   154,   161,   229,   241,   191,   216,   194,   197,   196,
     210,     0,     0,     0,     0,   198,     0,     0,   210,   389,
     390,   388,   391,   392,   385,   394,   395,   396,   387,   386,
     393,   381,   382,   383,   384,     0,   208,    28,     0,   154,
     147,   287,   287,     0,   156,     0,   196,   193,     0,     0,
       0,     0,   210,   199,   246,   210,    15,   323,     0,    24,
     295,   230,   195,     0,   204,     0,   210,   210,     0,    16,
      25,   205,   210,     0,     0,     0,     0,     0,     0,   200,
       0,   202,   201,   203
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -675,  -675,  -675,   393,  -675,  -675,  -675,   -34,  -675,   -35,
    -675,  -493,     0,    -1,   -32,  -675,     2,  -460,   -57,  -675,
     161,  -675,  -154,   443,  -675,  -675,  -675,  -675,  -675,  -674,
    -675,  -675,  -675,  -470,  -675,   -47,  -599,  -675,  -140,  -136,
     454,   455,   456,  -675,   -16,   -79,  -675,    31,  -675,  -675,
    -112,  -675,    73,  -198,  -675,  -675,  -239,   459,  -675,  -675,
    -675,    63,  -675,   533,   417,  -143,   174,  -138,  -675,  -675,
    -141
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
       0,    69,    70,    71,    72,    73,   505,   506,   507,   508,
      74,   114,   115,   156,   131,   132,   523,    77,    78,    79,
     157,   158,   313,   159,    80,   342,    81,    82,    83,   696,
      84,    85,    86,   524,   525,   526,   618,   619,   620,   160,
     161,   162,   163,    87,   164,   486,   199,   165,   388,   166,
     228,   167,   573,   574,   168,   169,   553,    88,   518,   170,
     278,   279,   171,   172,   280,   314,   649,   174,   175,   281,
     430
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
      75,   116,    76,   207,   287,   226,   623,   230,   232,   644,
     213,   198,   130,   617,   282,   289,   693,  -239,   179,   755,
     290,   183,   288,   633,   127,   226,   194,   248,   250,   230,
     232,   202,   210,   400,   130,   290,   238,   288,   201,   694,
     126,   401,   551,   502,   340,   355,   176,   290,   552,   288,
     655,   490,   241,   402,   341,   243,   208,   284,   128,   659,
     291,   403,   212,   130,   211,   214,   290,    75,   288,   404,
      75,   315,    76,   491,   366,   323,   325,   405,   220,   343,
     345,   290,   356,   288,   221,   797,   348,   237,   350,   352,
     295,   296,   297,   298,   299,   300,   358,   301,   364,   759,
     302,   303,   304,   475,   528,   624,   406,   626,   628,   240,
     399,   695,   451,   408,   407,   290,   283,   288,   321,   767,
     423,   409,   812,   503,   245,   129,   283,   415,   367,  -242,
     368,  -243,   290,   293,   288,   504,   301,   239,   270,   305,
     306,   307,   308,   309,   310,   311,   357,   319,   320,   263,
     186,   187,   700,   242,   277,   617,   244,   796,   285,   617,
     339,   292,   708,   295,   296,   297,   298,   299,   300,   354,
     301,   332,   316,   302,   303,   304,   324,   326,   130,   360,
     344,   346,   374,   310,   311,   330,   184,   349,   733,   351,
     353,   375,   719,   333,   203,   205,   334,   359,   335,   365,
     301,   270,   222,   223,   476,   529,   625,   492,   627,   629,
     130,   389,   305,   306,   307,   308,   309,   310,   311,   322,
     768,   390,   370,   712,   223,   301,   410,   537,   302,   117,
     118,   809,   223,   119,   120,   761,   218,   336,   617,   728,
     729,   788,   820,   223,   392,   308,   309,   310,   311,   488,
     489,   391,   295,   296,   297,   298,   299,   300,   337,   301,
     338,   581,   302,   303,   304,   411,   418,   429,   419,   307,
     308,   309,   310,   311,   420,   583,   594,   121,   384,   122,
     385,   123,   386,   124,   387,   424,   592,   421,   422,   425,
     798,   290,   719,   288,   808,   720,   617,   125,   806,   521,
     426,   305,   306,   307,   308,   309,   310,   311,   493,   431,
     613,   485,   485,   485,   427,   450,   719,   452,    75,   451,
     474,  -251,   677,   678,   679,   680,   484,   484,   484,   683,
     471,   477,   818,   478,   479,   819,   725,   726,   727,   728,
     729,   541,   501,   509,   511,   512,   823,   824,   513,   520,
     527,   534,   826,   542,   560,   593,    75,    75,   487,   487,
     487,   726,   727,   728,   729,   621,   615,   622,   632,   230,
     232,   656,   658,   660,  -252,   706,   650,   650,   650,   650,
    -250,   663,   665,   664,  -248,  -249,  -245,  -247,  -244,   687,
     691,   661,   701,   702,   703,   707,   709,   711,   731,   667,
     732,   734,   736,   295,   296,   297,   298,   299,   300,   748,
     301,   751,   747,   302,   303,   304,   675,   695,   753,   754,
     758,   760,   762,   277,   764,   765,   785,   789,   787,   688,
     786,   173,   790,   178,   791,   793,   792,   182,   690,   686,
     799,   794,   185,   803,   804,   805,  -253,  -246,   813,   811,
     204,   173,   305,   306,   307,   308,   309,   310,   311,   692,
     814,   817,   821,   215,   822,   825,   827,   643,   829,   831,
     832,   833,   646,    75,   828,   830,    75,   206,   657,   697,
     209,   195,   196,   197,   576,   749,   200,   589,     0,     0,
       0,     0,   219,    75,     0,     0,   710,     0,     0,     0,
       0,   116,   645,     0,     0,     0,     0,   735,     0,     0,
       0,     0,     0,   737,     0,     0,     0,     0,     0,     0,
      75,   742,     0,     0,     0,    75,     0,     0,     0,    75,
       0,     0,   750,     0,     0,     0,     0,     0,   233,   234,
     235,   236,     0,     0,     0,     0,     0,     0,   752,     0,
       0,     0,     0,     0,     0,     0,   766,     0,     0,     0,
     253,   254,     0,   233,   234,   235,   236,     0,   266,     0,
       0,   271,     0,     0,     0,     0,   650,   650,   650,   650,
     650,   650,   650,   650,   650,   650,   650,   650,   650,   650,
     650,   650,     0,     0,   317,     0,     0,     0,   795,     0,
       0,     0,     0,     0,   331,     0,     0,     0,     0,     0,
       0,     0,     0,   713,     0,    75,     0,     0,     0,    75,
       0,    75,    75,   699,     0,     0,     0,     0,     0,     0,
       0,     0,    75,   361,   363,     0,     0,     0,   369,     0,
       0,     0,   373,     0,   130,     0,     0,   650,     0,     0,
     227,   229,   231,   229,     0,     0,     0,     0,    75,     0,
       0,     0,     0,   393,   394,     0,   395,     0,   396,   397,
     227,   229,   229,   229,   231,   229,     0,     0,   255,     0,
       0,   412,     0,     0,   265,   267,   268,     0,     0,   651,
     652,   654,     0,     0,    75,     0,   757,     0,    75,     0,
       0,     0,     0,   432,     0,    75,     0,     0,     0,     0,
       0,     0,   453,   454,   455,   456,   457,   458,   459,   460,
     461,   462,   463,   464,   465,   466,   467,   468,   469,   470,
       0,     0,   530,   116,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   494,
     495,   496,   497,   498,   499,     0,    75,   371,     0,   500,
      75,     0,     0,     0,   510,     0,     0,     0,    75,     0,
       0,     0,     0,     0,     0,     0,     0,   295,   296,   297,
     298,   299,   300,   535,   301,     0,   116,   302,   303,   304,
       0,     0,     0,     0,   544,     0,   546,     0,   548,     0,
     550,     0,    75,     0,     0,    75,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,    75,    75,     0,     0,
       0,     0,    75,     0,     0,   538,   305,   306,   307,   308,
     309,   310,   311,   531,     0,   584,   585,   586,   587,     0,
     588,   590,     0,     0,   591,     0,     0,     0,     0,     0,
     595,   596,   597,   598,   599,   600,   601,   602,   603,   604,
     605,   606,   607,   608,   609,   610,   611,     0,     0,   614,
     295,   296,   297,   298,   299,   300,     0,   301,     0,     0,
     302,   303,   304,     0,   641,     0,     0,   519,   769,   770,
     771,   772,   773,   774,   775,   776,   777,   778,   779,   780,
     781,   782,   783,   784,     0,   704,     0,   630,   631,   543,
       0,   545,     0,   547,     0,   549,     0,     0,     0,   305,
     306,   307,   308,   309,   310,   311,   539,     0,     0,   295,
     296,   297,   298,   299,   300,     0,   301,     0,     0,   302,
     303,   304,     0,   575,   575,     0,   578,   579,     0,     0,
     295,   296,   297,   298,   299,   300,     0,   301,     0,   807,
     302,   303,   304,     0,     0,     0,     0,     0,     0,     0,
       0,   801,   670,     0,     0,     0,     0,   676,   305,   306,
     307,   308,   309,   310,   311,   642,   295,   296,   297,   298,
     299,   300,     0,   301,     0,     0,   302,   303,   304,   305,
     306,   307,   308,   309,   310,   311,   705,     0,     0,     0,
     591,     0,     0,   229,   231,   229,   295,   296,   297,   298,
     299,   300,     0,   301,     0,     0,   302,   303,   304,     0,
       0,     0,   815,     0,     0,   305,   306,   307,   308,   309,
     310,   311,     0,     0,     0,     0,     0,   648,   648,   648,
     653,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   305,   306,   307,   308,   309,
     310,   311,   802,     0,   668,   669,     0,   295,   296,   297,
     298,   299,   300,     0,   301,     0,   674,   302,   303,   304,
       0,     0,     0,   376,     0,     0,     0,     0,   681,   377,
     682,     0,     0,     0,   684,   685,     0,   295,   296,   297,
     298,   299,   300,     0,   301,     0,     0,   302,   303,   304,
       0,     0,     0,     0,   763,     0,   305,   306,   307,   308,
     309,   310,   311,   816,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   305,   306,   307,   308,
     309,   310,   311,     0,     0,     0,   378,     0,     0,     0,
       0,     0,   379,     0,     0,     0,     0,     0,     0,   800,
     295,   296,   297,   298,   299,   300,     0,   301,     0,     0,
     302,   303,   304,     0,     0,     0,     0,     0,     0,     0,
       0,   380,     0,   738,   739,   740,   741,   381,     0,     0,
     743,   744,   745,   746,     0,   295,   296,   297,   298,   299,
     300,     0,   301,     0,     0,   302,   303,   304,     0,   305,
     306,   307,   308,   309,   310,   311,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   648,   648,   648,
     648,   648,   648,   648,   648,   648,   648,   648,   648,   648,
     648,   648,   648,     0,   305,   306,   307,   308,   309,   310,
     311,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     180,   681,     0,   133,   134,     1,   135,   136,     0,    89,
     137,   138,   139,   140,   141,   142,    90,    10,    91,    92,
      12,    93,    94,    95,    96,    17,    18,    97,    98,    21,
      99,    23,    24,   100,   101,   102,   103,    28,   648,    30,
      31,   104,   105,   106,   107,     0,   810,     0,     0,     0,
       0,   145,     0,    36,    37,     0,     0,     0,   146,    39,
     147,    41,   148,    43,   149,    45,    46,    47,    48,    49,
      50,    51,    52,    53,     0,    54,    55,    56,   150,    58,
       0,     0,    59,   151,    61,    62,   109,   110,   111,   112,
       0,     0,     0,   113,     0,     0,     0,   152,   153,     0,
       0,   181,     0,   177,     0,   155,   272,   273,     1,   274,
     275,     0,    89,   137,   138,   139,   140,   141,   142,    90,
      10,    91,    92,    12,    93,    94,    95,    96,    17,    18,
      97,    98,    21,    99,    23,    24,   100,   101,   102,   103,
      28,     0,    30,    31,   104,   105,   106,   107,     0,     0,
       0,     0,     0,     0,   145,     0,    36,    37,     0,     0,
       0,   146,    39,   147,    41,   148,    43,   149,    45,    46,
      47,    48,    49,    50,    51,    52,    53,     0,    54,    55,
      56,   150,    58,     0,     0,    59,   151,    61,    62,   109,
     110,   111,   112,     0,     0,     0,   113,     0,     0,     0,
     152,   153,     0,     0,     0,     0,   177,     0,   155,     0,
     276,   133,   134,     1,   135,   136,     0,    89,   137,   138,
     139,   140,   141,   142,    90,    10,    91,    92,    12,    93,
      94,    95,    96,    17,    18,    97,    98,    21,    99,   294,
      24,   100,   101,   102,   103,    28,     0,    30,    31,   104,
     105,   106,   107,   295,   296,   297,   298,   299,   300,   145,
     301,    36,    37,   302,   303,   304,   146,    39,   147,    41,
     148,    43,   149,    45,    46,    47,    48,    49,    50,    51,
      52,    53,     0,    54,    55,    56,   150,    58,     0,     0,
      59,   151,    61,    62,   109,   110,   111,   112,     0,     0,
       0,   113,   305,   306,   307,   308,   309,   310,   311,     0,
     312,   177,     0,   155,   133,   134,     1,   135,   136,     0,
      89,   137,   138,   139,   140,   141,   142,    90,    10,    91,
      92,    12,    93,    94,    95,    96,    17,   327,    97,    98,
      21,    99,    23,    24,   100,   101,   102,   103,    28,     0,
      30,    31,   104,   105,   106,   107,   295,   296,   297,   298,
     299,   300,   145,   301,   328,   329,   302,   303,   304,   146,
      39,   147,    41,   148,    43,   149,    45,    46,    47,    48,
      49,    50,    51,    52,    53,     0,    54,    55,    56,   150,
      58,     0,     0,    59,   151,    61,    62,   109,   110,   111,
     112,     0,     0,     0,   113,   305,   306,   307,   308,   309,
     310,   311,     0,   312,   177,     0,   155,   133,   134,     1,
     135,   136,     0,    89,   137,   138,   139,   140,   141,   142,
      90,    10,    91,    92,    12,    93,    94,    95,    96,    17,
      18,    97,    98,    21,    99,    23,    24,   100,   101,   102,
     103,    28,     0,   347,    31,   104,   105,   106,   107,   295,
     296,   297,   298,   299,   300,   145,   301,    36,    37,   302,
     303,   304,   146,    39,   147,    41,   148,    43,   149,    45,
      46,    47,    48,    49,    50,    51,    52,    53,     0,    54,
      55,    56,   150,    58,     0,     0,    59,   151,    61,    62,
     109,   110,   111,   112,     0,     0,     0,   113,   305,   306,
     307,   308,   309,   310,   311,     0,   312,   177,     0,   155,
     133,   134,     1,   135,   136,     0,    89,   137,   138,   139,
     140,   141,   142,    90,    10,    91,    92,    12,    93,    94,
      95,    96,    17,    18,    97,    98,    21,    99,    23,    24,
     100,   101,   102,   103,    28,     0,    30,    31,   104,   105,
     106,   107,   295,   296,   297,   298,   299,   300,   145,   301,
      36,    37,   302,   303,   304,   146,    39,   147,    41,   148,
      43,   149,    45,    46,    47,    48,    49,    50,    51,    52,
      53,     0,    54,    55,    56,   150,    58,     0,     0,    59,
     151,    61,    62,   109,   110,   111,   112,     0,     0,     0,
     113,   305,   306,   307,   308,   309,   310,   311,     0,   312,
     177,     0,   155,   133,   134,     1,   135,   136,     0,    89,
     137,   138,   139,   140,   141,   142,    90,    10,    91,    92,
      12,    93,    94,    95,    96,    17,    18,    97,    98,    21,
      99,   398,    24,   100,   101,   102,   103,    28,     0,    30,
      31,   104,   105,   106,   107,   295,   296,   297,   298,   299,
     300,   145,   301,    36,    37,   302,   303,   304,   146,    39,
     147,    41,   148,    43,   149,    45,    46,    47,    48,    49,
      50,    51,    52,    53,     0,    54,    55,    56,   150,    58,
       0,     0,    59,   151,    61,    62,   109,   110,   111,   112,
       0,     0,     0,   113,   305,   306,   307,   308,   309,   310,
     311,     0,     0,   177,     0,   155,   133,   134,     1,   135,
     136,     0,    89,   137,   138,   139,   140,   141,   142,    90,
      10,    91,    92,    12,    93,    94,    95,    96,    17,    18,
      97,    98,    21,    99,    23,    24,   100,   101,   102,   103,
      28,     0,    30,    31,   104,   105,   106,   107,     0,     0,
       0,     0,     0,     0,   145,     0,    36,    37,     0,     0,
       0,   146,   561,   147,   562,   148,   563,   149,   564,    46,
      47,    48,    49,    50,    51,    52,   565,   566,   567,   568,
      56,   150,    58,   569,   570,   571,   572,    61,    62,   109,
     110,   111,   112,     0,     0,     0,   113,     0,     0,     0,
     152,   153,     0,     0,     0,     0,   177,     0,   155,   133,
     134,     1,   135,   136,     0,    89,   137,   138,   139,   140,
     141,   142,    90,    10,    91,    92,    12,    93,    94,    95,
      96,    17,    18,    97,    98,    21,    99,    23,    24,   100,
     101,   102,   103,    28,     0,    30,    31,   104,   105,   106,
     107,     0,     0,   216,     0,     0,     0,   145,     0,    36,
      37,     0,     0,     0,   146,    39,   147,    41,   148,    43,
     149,    45,    46,    47,    48,    49,    50,    51,    52,    53,
       0,    54,    55,    56,   150,    58,     0,     0,    59,   151,
      61,    62,   109,   110,   111,   112,     0,     0,     0,   113,
       0,     0,     0,   152,   153,     0,     0,     0,     0,   217,
       0,   155,   133,   134,     1,   135,   136,     0,    89,   137,
     138,   139,   140,   141,   142,    90,    10,    91,    92,    12,
      93,    94,    95,    96,    17,    18,    97,    98,    21,    99,
      23,    24,   100,   101,   102,   103,    28,     0,    30,    31,
     104,   105,   106,   107,     0,     0,     0,     0,     0,     0,
     145,     0,    36,    37,     0,     0,     0,   146,    39,   147,
      41,   148,    43,   149,    45,    46,    47,    48,    49,    50,
      51,    52,    53,     0,    54,    55,    56,   150,    58,     0,
       0,    59,   151,    61,    62,   109,   110,   111,   112,     0,
       0,     0,   113,     0,     0,     0,   152,   153,     0,     0,
       0,     0,   177,   269,   155,   133,   134,     1,   135,   136,
       0,    89,   137,   138,   139,   140,   141,   142,    90,    10,
      91,    92,    12,    93,    94,    95,    96,    17,    18,    97,
      98,    21,    99,    23,    24,   100,   101,   102,   103,    28,
       0,    30,    31,   104,   105,   106,   107,     0,     0,     0,
       0,     0,     0,   145,     0,    36,    37,     0,     0,     0,
     146,    39,   147,    41,   148,    43,   149,    45,    46,    47,
      48,    49,    50,    51,    52,    53,     0,    54,    55,    56,
     150,    58,     0,     0,    59,   151,    61,    62,   109,   110,
     111,   112,     0,     0,     0,   113,     0,     0,     0,   152,
     153,     0,     0,     0,     0,   177,   362,   155,   133,   134,
       1,   135,   136,     0,    89,   137,   138,   139,   140,   141,
     142,    90,    10,    91,    92,    12,    93,    94,    95,    96,
      17,    18,    97,    98,    21,    99,    23,    24,   100,   101,
     102,   103,    28,     0,    30,    31,   104,   105,   106,   107,
       0,     0,     0,     0,     0,     0,   145,     0,    36,    37,
       0,     0,     0,   146,    39,   147,    41,   148,    43,   149,
      45,    46,    47,    48,    49,    50,    51,    52,    53,     0,
      54,    55,    56,   150,    58,     0,     0,    59,   151,    61,
      62,   109,   110,   111,   112,     0,     0,     0,   113,     0,
       0,     0,   152,   153,     0,     0,     0,     0,   177,   372,
     155,   133,   134,     1,   135,   136,     0,    89,   137,   138,
     139,   140,   141,   142,    90,    10,    91,    92,    12,    93,
      94,    95,    96,    17,    18,    97,    98,    21,    99,    23,
      24,   100,   101,   102,   103,    28,     0,    30,    31,   104,
     105,   106,   107,     0,     0,     0,     0,     0,     0,   145,
       0,    36,    37,     0,     0,     0,   146,    39,   147,    41,
     148,    43,   149,    45,    46,    47,    48,    49,    50,    51,
      52,    53,     0,    54,    55,    56,   150,    58,     0,     0,
      59,   151,    61,    62,   109,   110,   111,   112,     0,     0,
       0,   113,     0,     0,     0,   152,   153,     0,     0,     0,
       0,   177,   428,   155,   133,   134,     1,   135,   136,     0,
      89,   137,   138,   139,   140,   141,   142,    90,    10,    91,
      92,    12,    93,    94,    95,    96,    17,    18,    97,    98,
      21,    99,    23,    24,   100,   101,   102,   103,    28,     0,
      30,    31,   104,   105,   106,   107,     0,     0,     0,     0,
       0,     0,   145,     0,    36,    37,     0,     0,     0,   146,
      39,   147,    41,   148,    43,   149,    45,    46,    47,    48,
      49,    50,    51,    52,    53,     0,    54,    55,    56,   150,
      58,     0,     0,    59,   151,    61,    62,   109,   110,   111,
     112,     0,     0,     0,   113,     0,     0,     0,   152,   153,
       0,     0,     0,     0,   177,   536,   155,   133,   134,     1,
     135,   136,     0,    89,   137,   138,   139,   140,   141,   142,
      90,    10,    91,    92,    12,    93,    94,    95,    96,    17,
      18,    97,    98,    21,    99,    23,    24,   100,   101,   102,
     103,    28,     0,    30,    31,   104,   105,   106,   107,     0,
       0,     0,     0,     0,     0,   145,     0,    36,    37,     0,
       0,     0,   146,    39,   147,    41,   148,    43,   149,    45,
      46,    47,    48,    49,    50,    51,    52,    53,     0,    54,
      55,    56,   150,    58,     0,     0,    59,   151,    61,    62,
     109,   110,   111,   112,     0,     0,     0,   113,     0,     0,
       0,   152,   153,     0,     0,     0,     0,   177,   582,   155,
     133,   134,     1,   135,   136,     0,    89,   137,   138,   139,
     140,   141,   142,    90,    10,    91,    92,    12,    93,    94,
      95,    96,    17,    18,    97,    98,    21,    99,    23,    24,
     100,   101,   102,   103,    28,     0,    30,    31,   104,   105,
     106,   107,     0,     0,     0,     0,     0,     0,   145,     0,
      36,    37,     0,     0,     0,   146,    39,   147,    41,   148,
      43,   149,    45,    46,    47,    48,    49,    50,    51,    52,
      53,     0,    54,    55,    56,   150,    58,     0,     0,    59,
     151,    61,    62,   109,   110,   111,   112,     0,     0,     0,
     113,     0,     0,     0,   152,   153,     0,     0,     0,     0,
     177,   612,   155,   133,   134,     1,   135,   136,     0,    89,
     137,   138,   139,   140,   141,   142,    90,    10,    91,    92,
      12,    93,    94,    95,    96,    17,    18,    97,    98,    21,
      99,    23,    24,   100,   101,   102,   103,    28,     0,    30,
      31,   104,   105,   106,   107,     0,     0,     0,     0,     0,
       0,   145,     0,    36,    37,     0,     0,     0,   146,    39,
     147,    41,   148,    43,   149,    45,    46,    47,    48,    49,
      50,    51,    52,    53,     0,    54,    55,    56,   150,    58,
       0,     0,    59,   151,    61,    62,   109,   110,   111,   112,
       0,     0,     0,   113,     0,     0,     0,   152,   153,     0,
       0,     0,     0,   177,   666,   155,   133,   134,     1,   135,
     136,     0,    89,   137,   138,   139,   140,   141,   142,    90,
      10,    91,    92,   143,    93,    94,    95,    96,    17,    18,
      97,    98,   144,    99,    23,    24,   100,   101,   102,   103,
      28,     0,    30,    31,   104,   105,   106,   107,     0,     0,
       0,     0,     0,     0,   145,     0,    36,    37,     0,     0,
       0,   146,    39,   147,    41,   148,    43,   149,    45,    46,
      47,    48,    49,    50,    51,    52,    53,     0,    54,    55,
      56,   150,    58,     0,     0,    59,   151,    61,    62,   109,
     110,   111,   112,     0,     0,     0,   113,     0,     0,     0,
     152,   153,     0,     0,     0,     0,   154,     0,   155,   133,
     134,     1,   135,   136,     0,    89,   137,   138,   139,   140,
     141,   142,    90,    10,    91,    92,    12,    93,    94,    95,
      96,    17,    18,    97,    98,    21,    99,    23,    24,   100,
     101,   102,   103,    28,     0,    30,    31,   104,   105,   106,
     107,     0,     0,     0,     0,     0,     0,   145,     0,    36,
      37,     0,     0,     0,   146,    39,   147,    41,   148,    43,
     149,    45,    46,    47,    48,    49,    50,    51,    52,    53,
       0,    54,    55,    56,   150,    58,     0,     0,    59,   151,
      61,    62,   109,   110,   111,   112,     0,     0,     0,   113,
       0,     0,     0,   152,   153,     0,     0,     0,     0,   177,
       0,   155,   133,   134,     1,   135,   136,     0,    89,   137,
     138,   139,   140,   141,   142,    90,    10,    91,    92,    12,
      93,    94,    95,    96,    17,    18,    97,    98,    21,    99,
      23,    24,   100,   101,   102,   103,    28,     0,    30,    31,
     104,   105,   106,   107,     0,     0,     0,     0,     0,     0,
     145,     0,    36,    37,     0,     0,     0,   146,    39,   147,
      41,   148,    43,   149,    45,    46,    47,    48,    49,    50,
      51,    52,    53,     0,    54,    55,    56,   150,    58,     0,
       0,    59,   151,    61,    62,   109,   110,   111,   112,     0,
       0,     0,   113,     0,     0,     0,   152,   153,     0,     0,
       0,     0,   154,     0,   155,   133,   134,     1,   135,   136,
       0,    89,   137,   138,   139,   140,   141,   142,    90,    10,
      91,    92,    12,    93,    94,    95,    96,    17,    18,    97,
      98,    21,    99,    23,    24,   100,   101,   102,   103,    28,
       0,    30,    31,   104,   105,   106,   107,     0,     0,     0,
       0,     0,     0,   145,     0,    36,    37,     0,     0,     0,
     146,    39,   147,    41,   148,    43,   149,    45,    46,    47,
      48,    49,    50,    51,    52,    53,     0,    54,    55,    56,
     150,    58,     0,     0,    59,   224,    61,    62,   109,   110,
     111,   112,     0,     0,     0,   113,     0,     0,     0,   152,
     153,     0,     0,     0,     0,   225,     0,   155,   133,   134,
       1,   135,   136,     0,    89,   137,   138,   139,   140,   141,
     142,    90,    10,    91,    92,    12,    93,    94,    95,    96,
      17,    18,    97,    98,    21,    99,    23,    24,   100,   101,
     102,   103,    28,     0,    30,    31,   104,   105,   106,   107,
       0,     0,     0,     0,     0,     0,   145,     0,    36,    37,
       0,     0,     0,   146,    39,   147,    41,   148,    43,   149,
      45,    46,    47,    48,    49,    50,    51,    52,    53,     0,
      54,    55,    56,   150,    58,     0,     0,    59,   224,    61,
      62,   109,   110,   111,   112,     0,     0,     0,   113,     0,
       0,     0,   152,   153,     0,     0,     0,     0,   246,     0,
     155,   133,   134,     1,   135,   136,     0,    89,   137,   138,
     139,   140,   141,   142,    90,    10,    91,    92,    12,    93,
      94,    95,    96,    17,    18,    97,    98,    21,    99,    23,
      24,   100,   101,   102,   103,    28,     0,    30,    31,   104,
     105,   106,   107,     0,     0,     0,     0,     0,     0,   145,
       0,    36,    37,     0,     0,     0,   146,    39,   147,    41,
     148,    43,   149,    45,    46,    47,    48,    49,    50,    51,
      52,    53,     0,    54,    55,    56,   150,    58,     0,     0,
      59,   224,    61,    62,   109,   110,   111,   112,     0,     0,
       0,   113,     0,     0,     0,   152,   153,     0,     0,     0,
       0,   247,     0,   155,   133,   134,     1,   135,   136,     0,
      89,   137,   138,   139,   140,   141,   142,    90,    10,    91,
      92,    12,    93,    94,    95,    96,    17,    18,    97,    98,
      21,    99,    23,    24,   100,   101,   102,   103,    28,     0,
      30,    31,   104,   105,   106,   107,     0,     0,     0,     0,
       0,     0,   145,     0,    36,    37,     0,     0,     0,   146,
      39,   147,    41,   148,    43,   149,    45,    46,    47,    48,
      49,    50,    51,    52,    53,     0,    54,    55,    56,   150,
      58,     0,     0,    59,   224,    61,    62,   109,   110,   111,
     112,     0,     0,     0,   113,     0,     0,     0,   152,   153,
       0,     0,     0,     0,   249,     0,   155,   133,   134,     1,
     135,   136,     0,    89,   137,   138,   139,   140,   141,   142,
      90,    10,    91,    92,    12,    93,    94,    95,    96,    17,
      18,    97,    98,    21,    99,    23,    24,   100,   101,   102,
     103,    28,     0,    30,    31,   104,   105,   106,   107,     0,
       0,     0,     0,     0,     0,   145,     0,    36,    37,     0,
       0,     0,   146,    39,   147,    41,   148,    43,   149,    45,
      46,    47,    48,    49,    50,    51,    52,    53,     0,    54,
      55,    56,   150,    58,     0,     0,    59,   224,    61,    62,
     109,   110,   111,   112,     0,     0,     0,   113,     0,     0,
       0,   152,   153,     0,     0,     0,     0,   251,     0,   155,
     133,   134,     1,   135,   136,     0,    89,   137,   138,   139,
     140,   141,   142,    90,    10,    91,    92,    12,    93,    94,
      95,    96,    17,    18,    97,    98,    21,    99,    23,    24,
     100,   101,   102,   103,    28,     0,    30,    31,   104,   105,
     106,   107,     0,     0,     0,     0,     0,     0,   145,     0,
      36,    37,     0,     0,     0,   146,    39,   147,    41,   148,
      43,   149,    45,    46,    47,    48,    49,    50,    51,    52,
      53,     0,    54,    55,    56,   150,    58,     0,     0,    59,
     224,    61,    62,   109,   110,   111,   112,     0,     0,     0,
     113,     0,     0,     0,   152,   153,     0,     0,     0,     0,
     252,     0,   155,   133,   134,     1,   135,   136,     0,    89,
     137,   138,   139,   140,   141,   142,    90,    10,    91,    92,
      12,    93,    94,    95,    96,    17,    18,    97,    98,    21,
      99,    23,    24,   100,   101,   102,   103,    28,     0,    30,
      31,   104,   105,   106,   107,     0,     0,     0,     0,     0,
       0,   145,     0,    36,    37,     0,     0,     0,   146,    39,
     147,    41,   148,    43,   149,    45,    46,    47,    48,    49,
      50,    51,    52,    53,     0,    54,    55,    56,   150,    58,
       0,     0,    59,   224,    61,    62,   109,   110,   111,   112,
       0,     0,     0,   113,     0,     0,     0,   152,   153,     0,
       0,     0,     0,   177,     0,   155,   133,   134,     1,   135,
     136,     0,    89,   137,   138,   139,   140,   141,   142,    90,
      10,    91,    92,    12,    93,    94,    95,    96,    17,    18,
      97,    98,    21,    99,    23,    24,   100,   101,   102,   103,
      28,     0,    30,    31,   104,   105,   106,   107,     0,     0,
       0,     0,     0,     0,   145,     0,    36,    37,     0,     0,
       0,   146,    39,   147,    41,   148,    43,   149,    45,    46,
      47,    48,    49,    50,    51,    52,    53,     0,    54,    55,
      56,   150,    58,     0,     0,    59,   151,    61,    62,   109,
     110,   111,   112,     0,     0,     0,   113,     0,     0,     0,
     152,   153,     0,     0,     0,     0,   264,     0,   155,   133,
     134,     1,   135,   136,     0,    89,   137,   138,   139,   140,
     141,   142,    90,    10,    91,    92,    12,    93,    94,    95,
      96,    17,    18,    97,    98,    21,    99,    23,    24,   100,
     101,   102,   103,    28,     0,    30,    31,   104,   105,   106,
     107,     0,     0,     0,     0,     0,     0,   145,     0,    36,
      37,     0,     0,     0,   146,    39,   147,    41,   148,    43,
     149,    45,    46,    47,    48,    49,    50,    51,    52,    53,
       0,    54,    55,    56,   150,    58,     0,     0,    59,   224,
      61,    62,   109,   110,   111,   112,     0,     0,     0,   113,
       0,     0,     0,   152,   153,     0,     0,     0,     0,   264,
       0,   155,   133,   134,     1,   135,   136,     0,    89,   137,
     138,   139,   140,   141,   142,    90,    10,    91,    92,    12,
      93,    94,    95,    96,    17,    18,    97,    98,    21,    99,
      23,    24,   100,   101,   102,   103,    28,     0,    30,    31,
     104,   105,   106,   107,     0,     0,     0,     0,     0,     0,
     145,     0,    36,    37,     0,     0,     0,   146,    39,   147,
      41,   148,    43,   149,    45,    46,    47,    48,    49,    50,
      51,    52,   514,     0,   515,    55,    56,   150,    58,     0,
       0,   516,   517,    61,    62,   109,   110,   111,   112,     0,
       0,     0,   113,     0,     0,     0,   152,   153,     0,     0,
       0,     0,   177,     0,   155,   133,   134,     1,   135,   136,
       0,    89,   137,   138,   139,   140,   141,   142,    90,    10,
      91,    92,    12,    93,    94,    95,    96,    17,    18,    97,
      98,    21,    99,    23,    24,   100,   101,   102,   103,    28,
       0,    30,    31,   104,   105,   106,   107,     0,     0,     0,
       0,     0,     0,   145,     0,    36,    37,     0,     0,     0,
     146,    39,   147,    41,   148,    43,   149,    45,    46,    47,
      48,    49,    50,    51,    52,   565,     0,   567,    55,    56,
     150,    58,     0,     0,   571,   572,    61,    62,   109,   110,
     111,   112,     0,     0,     0,   113,     0,     0,     0,   152,
     153,     0,     0,     0,     0,   177,     0,   155,   272,   273,
       1,   274,   275,     0,    89,   137,   138,   139,   140,   141,
     142,    90,    10,    91,    92,    12,    93,    94,    95,    96,
      17,    18,    97,    98,    21,    99,    23,    24,   100,   101,
     102,   103,    28,     0,    30,    31,   104,   105,   106,   107,
       0,     0,     0,     0,     0,     0,   145,     0,    36,    37,
       0,     0,     0,   146,    39,   147,    41,   148,    43,   149,
      45,    46,    47,    48,    49,    50,    51,    52,    53,     0,
      54,    55,    56,   150,    58,     0,     0,    59,   151,    61,
      62,   109,   110,   111,   112,     0,     0,     0,   113,     0,
       0,     0,   152,   153,     0,     0,     0,     0,   177,     0,
     155,   133,   134,     1,   135,   136,     0,    89,   137,   138,
     139,   140,   141,   142,    90,    10,    91,    92,    12,    93,
      94,    95,    96,    17,    18,    97,    98,    21,    99,    23,
      24,   100,   101,   102,   103,    28,     0,    30,    31,   104,
     105,   106,   107,     0,     0,     0,     0,     0,     0,   145,
       0,    36,    37,     0,     0,     0,   146,    39,   147,    41,
     148,    43,   149,    45,    46,    47,    48,    49,    50,    51,
      52,    53,     0,    54,    55,    56,   150,    58,     0,     0,
      59,   151,    61,    62,   109,   110,   111,   112,     0,     0,
       0,   113,     0,     0,     0,     0,     0,     0,     0,     0,
     286,   177,     0,   155,   133,   134,     1,   135,   136,     0,
      89,   137,   138,   139,   140,   141,   142,    90,    10,    91,
      92,    12,    93,    94,    95,    96,    17,    18,    97,    98,
      21,    99,    23,    24,   100,   101,   102,   103,    28,     0,
      30,    31,   104,   105,   106,   107,     0,     0,     0,     0,
       0,     0,   145,     0,    36,    37,     0,     0,     0,   146,
      39,   147,    41,   148,    43,   149,    45,    46,    47,    48,
      49,    50,    51,    52,    53,     0,    54,    55,    56,   150,
      58,     0,     0,    59,   151,    61,    62,   109,   110,   111,
     112,     0,     0,     0,   113,     0,     0,   472,     0,     0,
       0,     0,     1,     0,   177,     0,   155,     3,     4,     5,
       6,     7,     8,     9,    10,     0,    11,    12,    13,    14,
      15,    16,    17,    18,     0,    20,    21,    22,    23,    24,
      25,    26,    27,     0,    28,    29,    30,    31,     0,    33,
      34,    35,     0,     0,     0,     0,     0,     0,     0,     0,
      36,    37,     0,     0,     0,    38,    39,    40,    41,    42,
      43,    44,    45,    46,    47,    48,    49,    50,    51,    52,
      53,     0,    54,    55,    56,    57,    58,     0,     0,    59,
      60,    61,    62,    63,    64,     0,     0,    66,     0,     0,
      67,     0,     0,     0,     0,     1,     0,     0,   473,     2,
       3,     4,     5,     6,     7,     8,     9,    10,     0,    11,
      12,    13,    14,    15,    16,    17,    18,    19,    20,    21,
      22,    23,    24,    25,    26,    27,     0,    28,    29,    30,
      31,    32,    33,    34,    35,     0,     0,     0,     0,     0,
       0,     0,     0,    36,    37,     0,     0,     0,    38,    39,
      40,    41,    42,    43,    44,    45,    46,    47,    48,    49,
      50,    51,    52,    53,     0,    54,    55,    56,    57,    58,
       0,     0,    59,    60,    61,    62,    63,    64,    65,     0,
      66,     0,     0,    67,     0,     0,     0,     1,     0,     0,
       0,    68,     3,     4,     5,     6,     7,     8,     9,    10,
       0,    11,    12,    13,    14,    15,    16,    17,    18,     0,
      20,    21,    22,    23,    24,    25,    26,    27,     0,    28,
      29,    30,    31,     0,    33,    34,    35,     0,     0,     0,
       0,     0,     0,     0,     0,    36,    37,     0,     0,     0,
      38,    39,    40,    41,    42,    43,    44,    45,    46,    47,
      48,    49,    50,    51,    52,    53,     0,    54,    55,    56,
      57,    58,     0,     0,    59,    60,    61,    62,    63,    64,
     714,   715,    66,   716,     0,    67,     0,   719,     0,     1,
     720,   721,   722,   522,     3,     4,     5,     6,     7,     8,
       9,    10,     0,    11,    12,    13,    14,    15,    16,    17,
      18,     0,    20,    21,    22,    23,    24,    25,    26,    27,
       0,    28,    29,    30,    31,     0,    33,    34,    35,   723,
     724,   725,   726,   727,   728,   729,     0,    36,    37,     0,
       0,     0,    38,    39,    40,    41,    42,    43,    44,    45,
      46,    47,    48,    49,    50,    51,    52,    53,     0,    54,
      55,    56,    57,    58,     0,     0,    59,    60,    61,    62,
      63,    64,     0,     0,    66,     0,     0,    67,     0,     0,
       0,     1,     0,     0,     0,   698,     3,     4,     5,     6,
       7,     8,     9,    10,     0,    11,    12,    13,    14,    15,
      16,    17,    18,     0,    20,    21,    22,    23,    24,    25,
      26,    27,     0,    28,    29,    30,    31,     0,    33,    34,
      35,     0,     0,     0,     0,     0,     0,     0,     0,    36,
      37,     0,     0,     0,    38,    39,    40,    41,    42,    43,
      44,    45,    46,    47,    48,    49,    50,    51,    52,    53,
       0,    54,    55,    56,    57,    58,     0,     0,    59,    60,
      61,    62,    63,    64,     0,     0,    66,     0,     0,    67,
       0,     0,     0,     1,     0,     0,     0,   756,     3,     4,
       5,     6,     7,     8,     9,    10,     0,    11,    12,    13,
      14,    15,    16,    17,    18,     0,    20,    21,    22,    23,
      24,    25,    26,    27,     0,    28,    29,    30,    31,     0,
      33,    34,    35,     0,     0,     0,     0,     0,     0,     0,
       0,    36,    37,     0,     0,     0,    38,    39,    40,    41,
      42,    43,    44,    45,    46,    47,    48,    49,    50,    51,
      52,    53,     0,    54,    55,    56,    57,    58,     0,     0,
      59,    60,    61,    62,    63,    64,     0,     0,     0,     0,
       0,    67,     0,     0,     0,     0,     1,     0,     0,   616,
      89,     3,     4,     5,     6,     7,     8,    90,    10,    91,
      92,    12,    93,    94,    95,    96,    17,    18,    97,    98,
      21,    99,    23,    24,   100,   101,   102,   103,    28,     0,
      30,    31,   104,   105,   106,   107,     0,     0,     0,     0,
       0,     0,     0,     0,    36,    37,     0,     0,     0,    38,
      39,    40,    41,    42,    43,    44,    45,    46,    47,    48,
      49,    50,    51,    52,    53,     0,    54,    55,    56,   108,
      58,     0,     0,    59,    60,    61,    62,   109,   110,   111,
     112,     1,     0,     0,   113,    89,     3,   188,   189,   190,
     191,   192,    90,    10,    91,    92,    12,    93,    94,    95,
      96,    17,    18,    97,    98,    21,    99,    23,    24,   100,
     101,   102,   103,    28,     0,    30,    31,   104,   105,   106,
     107,     0,     0,     0,     0,     0,     0,     0,     0,    36,
      37,     0,     0,     0,    38,    39,    40,    41,    42,    43,
      44,    45,    46,    47,    48,    49,    50,    51,    52,    53,
       0,    54,    55,    56,    57,    58,     0,     0,    59,   193,
      61,    62,   109,   110,   111,   112,     1,     0,     0,   113,
      89,     3,     4,     5,     6,     7,     8,    90,    10,    91,
      92,    12,    93,    94,    95,    96,    17,    18,    97,    98,
      21,    99,    23,    24,   100,   101,   102,   103,    28,     0,
      30,    31,   104,   105,   106,   107,     0,     0,     0,     0,
       0,     0,     0,     0,    36,    37,     0,     0,     0,    38,
      39,    40,    41,    42,    43,    44,    45,   256,   257,   258,
     259,   260,    51,   261,    53,     0,    54,    55,   262,   108,
      58,     0,     0,    59,    60,    61,    62,   109,   110,   111,
     112,     1,     0,     0,   113,    89,   137,   480,     5,     6,
     481,   482,    90,    10,    91,    92,    12,    93,    94,    95,
      96,    17,    18,    97,    98,    21,    99,    23,    24,   100,
     101,   102,   103,    28,     0,    30,    31,   104,   105,   106,
     107,     0,     0,     0,     0,     0,     0,     0,     0,    36,
      37,     0,     0,     0,   146,    39,   147,    41,   148,    43,
     149,    45,    46,    47,    48,    49,    50,    51,    52,    53,
       0,    54,    55,    56,   483,    58,     0,     0,    59,    60,
      61,    62,   109,   110,   111,   112,     1,     0,     0,   113,
       0,     3,     4,     5,     6,     7,     8,     9,    10,     0,
      11,    12,    13,    14,    15,     0,    17,    18,     0,    20,
      21,    22,    23,    24,    25,   101,    27,     0,    28,     0,
      30,    31,     0,    33,    34,    35,     0,     0,     0,     0,
       0,     0,     0,     0,    36,    37,     0,     0,     0,    38,
      39,    40,    41,    42,    43,    44,    45,    46,    47,    48,
      49,    50,    51,    52,    53,     0,    54,    55,    56,    57,
      58,   382,     0,    59,    60,    61,    62,   383,    64,     0,
       0,     0,     0,     0,    67,   295,   296,   297,   298,   299,
     300,   671,   301,     0,     0,   302,   303,   304,     0,     0,
       0,     0,     0,     0,   672,   295,   296,   297,   298,   299,
     300,     0,   301,     0,     0,   302,   303,   304,   295,   296,
     297,   298,   299,   300,     0,   301,     0,   673,   302,   303,
     304,     0,     0,     0,   305,   306,   307,   308,   309,   310,
     311,   295,   296,   297,   298,   299,   300,     0,   301,     0,
       0,   302,   303,   304,   305,   306,   307,   308,   309,   310,
     311,   730,     0,     0,     0,     0,     0,   305,   306,   307,
     308,   309,   310,   311,     0,   714,   715,     0,   716,   717,
     718,     0,   719,     0,     0,   720,   721,   722,   318,     0,
     305,   306,   307,   308,   309,   310,   311,   295,   296,   297,
     298,   299,   300,     0,   301,     0,     0,   302,   303,   304,
     295,   296,   297,   298,   299,   300,     0,   301,     0,     0,
     302,   303,   304,     0,   723,   724,   725,   726,   727,   728,
     729,   295,   296,   297,   298,   299,   300,     0,   301,     0,
       0,   302,   303,   304,     0,     0,   305,   306,   307,   308,
     309,   310,   311,     0,     0,     0,     0,     0,     0,   305,
     306,   307,   308,   309,   310,   311,     0,   416,     0,   417,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     305,   306,   307,   308,   309,   310,   311,     0,   532,     0,
     533,   295,   296,   297,   298,   299,   300,     0,   301,     0,
       0,   302,   303,   304,   295,   296,   297,   298,   299,   300,
       0,   301,     0,     0,   302,   303,   304,   295,   296,   297,
     298,   299,   300,     0,   301,     0,     0,   302,   303,   304,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     305,   306,   307,   308,   309,   310,   311,     0,   540,     0,
     417,     0,     0,   305,   306,   307,   308,   309,   310,   311,
       0,   540,     0,   554,     0,     0,   305,   306,   307,   308,
     309,   310,   311,     0,   540,     0,   555,   295,   296,   297,
     298,   299,   300,     0,   301,     0,     0,   302,   303,   304,
     295,   296,   297,   298,   299,   300,     0,   301,     0,     0,
     302,   303,   304,   295,   296,   297,   298,   299,   300,     0,
     301,     0,     0,   302,   303,   304,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   305,   306,   307,   308,
     309,   310,   311,     0,   540,     0,   556,     0,     0,   305,
     306,   307,   308,   309,   310,   311,     0,   557,     0,   558,
       0,     0,   305,   306,   307,   308,   309,   310,   311,     0,
     540,     0,   559,   295,   296,   297,   298,   299,   300,     0,
     301,     0,     0,   302,   303,   304,   295,   296,   297,   298,
     299,   300,     0,   301,     0,     0,   302,   303,   304,   295,
     296,   297,   298,   299,   300,     0,   301,     0,     0,   302,
     303,   304,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   305,   306,   307,   308,   309,   310,   311,     0,
     637,     0,   638,     0,     0,   305,   306,   307,   308,   309,
     310,   311,     0,     0,     0,   417,     0,     0,   305,   306,
     307,   308,   309,   310,   311,     0,     0,     0,   577,   295,
     296,   297,   298,   299,   300,     0,   301,     0,     0,   302,
     303,   304,   295,   296,   297,   298,   299,   300,     0,   301,
       0,     0,   302,   303,   304,   295,   296,   297,   298,   299,
     300,     0,   301,     0,     0,   302,   303,   304,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   305,   306,
     307,   308,   309,   310,   311,     0,     0,     0,   634,     0,
       0,   305,   306,   307,   308,   309,   310,   311,     0,     0,
       0,   635,     0,     0,   305,   306,   307,   308,   309,   310,
     311,     0,     0,     0,   636,   295,   296,   297,   298,   299,
     300,     0,   301,     0,     0,   302,   303,   304,   295,   296,
     297,   298,   299,   300,     0,   301,     0,     0,   302,   303,
     304,   433,   434,   435,   436,   437,   438,     0,   439,     0,
       0,   440,   441,   442,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   305,   306,   307,   308,   309,   310,
     311,     0,     0,     0,   639,     0,     0,   305,   306,   307,
     308,   309,   310,   311,     0,     0,     0,   640,     0,     0,
     443,   444,   445,   446,   447,   448,   449,     0,   580,   433,
     434,   435,   436,   437,   438,     0,   439,     0,     0,   440,
     441,   442,   295,   296,   297,   298,   299,   300,     0,   301,
       0,     0,   302,   303,   304,   295,   296,   297,   298,   299,
     300,     0,   301,     0,     0,   302,   303,   304,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   443,   444,
     445,   446,   447,   448,   449,     0,   689,     0,     0,     0,
       0,   305,   306,   307,   308,   309,   310,   311,   647,     0,
       0,     0,     0,     0,   305,   306,   307,   308,   309,   310,
     311,   662,  -341,  -341,  -341,  -341,  -341,  -341,     0,  -341,
       0,     0,  -341,  -341,  -341,     0,     0,     0,     0,   295,
     296,   297,   298,   299,   300,     0,   301,     0,     0,   302,
     303,   304,     0,   295,   296,   297,   298,   299,   300,     0,
     301,  -341,  -341,   302,   303,   304,     0,     0,     0,     0,
       0,  -341,  -341,  -341,  -341,  -341,  -341,  -341,   413,   414,
       0,     0,     0,     0,     0,     0,     0,     0,   305,   306,
     307,   308,   309,   310,   311,     0,     0,     0,     0,     0,
       0,     0,   305,   306,   307,   308,   309,   310,   311,   433,
     434,   435,   436,   437,   438,     0,   439,     0,     0,   440,
     441,   442,   714,   715,     0,   716,   717,   718,     0,   719,
       0,     0,   720,   721,   722,   295,   296,   297,   298,     0,
       0,     0,   301,     0,     0,   302,   303,   304,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   443,   444,
     445,   446,   447,   448,   449,     0,     0,     0,     0,     0,
       0,   723,   724,   725,   726,   727,   728,   729,     0,     0,
       0,     0,     0,     0,   305,   306,   307,   308,   309,   310,
     311
};

static const yytype_int16 yycheck[] =
{
       0,     2,     0,    35,   158,   117,   476,   119,   120,   502,
      67,    27,    13,   473,   155,   158,   615,     9,    19,   693,
     158,    35,   158,   493,     1,   137,    27,   139,   140,   141,
     142,    32,    64,    72,    35,   173,     1,   173,   102,    19,
       9,    80,    26,    10,    38,     1,    15,   185,    32,   185,
     520,    26,     1,    72,    48,     1,    57,     1,    35,   529,
       1,    80,   102,    64,    65,     0,   204,    67,   204,    72,
      70,     1,    70,    48,    48,     1,     1,    80,     9,     1,
       1,   219,    38,   219,    48,   759,     1,    73,     1,     1,
      46,    47,    48,    49,    50,    51,     1,    53,     1,   698,
      56,    57,    58,     1,     1,     1,    72,     1,     1,   102,
     253,    91,   104,    72,    80,   253,   104,   253,     1,     1,
     108,    80,   796,    90,   103,   102,   104,   270,   102,     9,
     104,     9,   270,     9,   270,   102,    53,   102,   154,    95,
      96,    97,    98,    99,   100,   101,   102,   179,   102,   150,
      40,    41,   622,   102,   155,   615,   102,   756,   102,   619,
       9,   102,   632,    46,    47,    48,    49,    50,    51,    32,
      53,   104,   102,    56,    57,    58,   102,   102,   179,   211,
     102,   102,    32,   100,   101,   186,    25,   102,   658,   102,
     102,    32,    53,   104,    33,    34,   104,   102,   104,   102,
      53,   217,   102,   103,   102,   102,   102,     1,   102,   102,
     211,   102,    95,    96,    97,    98,    99,   100,   101,   102,
     102,   102,   223,   102,   103,    53,    32,   368,    56,    11,
      12,   102,   103,    15,    16,   705,    75,   104,   698,   100,
     101,   734,   102,   103,   245,    98,    99,   100,   101,   328,
     329,   102,    46,    47,    48,    49,    50,    51,   104,    53,
     104,   415,    56,    57,    58,    32,   108,   283,   108,    97,
      98,    99,   100,   101,   108,   416,   430,    59,    59,    61,
      61,    63,    63,    65,    65,   103,   429,   108,   107,   107,
     760,   429,    53,   429,   787,    56,   756,    79,   768,   356,
     107,    95,    96,    97,    98,    99,   100,   101,   102,   102,
     451,   327,   328,   329,   103,   102,    53,    30,   318,   104,
     318,     9,   561,   562,   563,   564,   327,   328,   329,   568,
     102,   102,   802,   102,   102,   805,    97,    98,    99,   100,
     101,    16,   102,   102,   102,   102,   816,   817,   102,   102,
     102,   102,   822,    16,    30,   103,   356,   357,   327,   328,
     329,    98,    99,   100,   101,    19,   102,   102,   102,   481,
     482,    93,   102,   102,     9,    18,   514,   515,   516,   517,
       9,   102,   102,   537,     9,     9,     9,     9,     9,   105,
     105,   532,   102,   102,   102,    38,    92,   102,    93,   540,
     102,    10,   105,    46,    47,    48,    49,    50,    51,    74,
      53,   105,    32,    56,    57,    58,   557,    91,   105,   105,
     102,   102,    38,   424,    92,   102,    74,   105,    10,   583,
     102,    14,   102,    16,   105,    74,   105,    20,   592,   580,
      92,   105,    25,   102,   105,   102,     9,     9,    92,   105,
      33,    34,    95,    96,    97,    98,    99,   100,   101,   613,
     102,   102,   102,    70,   102,    92,    92,   501,   102,   102,
     102,   102,   507,   473,    92,    92,   476,    34,   525,   619,
      63,    27,    27,    27,   411,   683,    27,   424,    -1,    -1,
      -1,    -1,    75,   493,    -1,    -1,   637,    -1,    -1,    -1,
      -1,   502,   503,    -1,    -1,    -1,    -1,   661,    -1,    -1,
      -1,    -1,    -1,   667,    -1,    -1,    -1,    -1,    -1,    -1,
     520,   675,    -1,    -1,    -1,   525,    -1,    -1,    -1,   529,
      -1,    -1,   686,    -1,    -1,    -1,    -1,    -1,   121,   122,
     123,   124,    -1,    -1,    -1,    -1,    -1,    -1,   689,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   710,    -1,    -1,    -1,
     143,   144,    -1,   146,   147,   148,   149,    -1,   151,    -1,
      -1,   154,    -1,    -1,    -1,    -1,   714,   715,   716,   717,
     718,   719,   720,   721,   722,   723,   724,   725,   726,   727,
     728,   729,    -1,    -1,   177,    -1,    -1,    -1,   752,    -1,
      -1,    -1,    -1,    -1,   187,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   645,    -1,   615,    -1,    -1,    -1,   619,
      -1,   621,   622,   621,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   632,   216,   217,    -1,    -1,    -1,   221,    -1,
      -1,    -1,   225,    -1,   645,    -1,    -1,   785,    -1,    -1,
     117,   118,   119,   120,    -1,    -1,    -1,    -1,   658,    -1,
      -1,    -1,    -1,   246,   247,    -1,   249,    -1,   251,   252,
     137,   138,   139,   140,   141,   142,    -1,    -1,   145,    -1,
      -1,   264,    -1,    -1,   151,   152,   153,    -1,    -1,   515,
     516,   517,    -1,    -1,   694,    -1,   694,    -1,   698,    -1,
      -1,    -1,    -1,   286,    -1,   705,    -1,    -1,    -1,    -1,
      -1,    -1,   295,   296,   297,   298,   299,   300,   301,   302,
     303,   304,   305,   306,   307,   308,   309,   310,   311,   312,
      -1,    -1,     1,   734,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   332,
     333,   334,   335,   336,   337,    -1,   756,   224,    -1,   342,
     760,    -1,    -1,    -1,   347,    -1,    -1,    -1,   768,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    46,    47,    48,
      49,    50,    51,   366,    53,    -1,   787,    56,    57,    58,
      -1,    -1,    -1,    -1,   377,    -1,   379,    -1,   381,    -1,
     383,    -1,   802,    -1,    -1,   805,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   816,   817,    -1,    -1,
      -1,    -1,   822,    -1,    -1,     1,    95,    96,    97,    98,
      99,   100,   101,   102,    -1,   418,   419,   420,   421,    -1,
     423,   424,    -1,    -1,   427,    -1,    -1,    -1,    -1,    -1,
     433,   434,   435,   436,   437,   438,   439,   440,   441,   442,
     443,   444,   445,   446,   447,   448,   449,    -1,    -1,   452,
      46,    47,    48,    49,    50,    51,    -1,    53,    -1,    -1,
      56,    57,    58,    -1,     1,    -1,    -1,   354,   714,   715,
     716,   717,   718,   719,   720,   721,   722,   723,   724,   725,
     726,   727,   728,   729,    -1,     1,    -1,   490,   491,   376,
      -1,   378,    -1,   380,    -1,   382,    -1,    -1,    -1,    95,
      96,    97,    98,    99,   100,   101,   102,    -1,    -1,    46,
      47,    48,    49,    50,    51,    -1,    53,    -1,    -1,    56,
      57,    58,    -1,   410,   411,    -1,   413,   414,    -1,    -1,
      46,    47,    48,    49,    50,    51,    -1,    53,    -1,   785,
      56,    57,    58,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,     1,    32,    -1,    -1,    -1,    -1,   560,    95,    96,
      97,    98,    99,   100,   101,   102,    46,    47,    48,    49,
      50,    51,    -1,    53,    -1,    -1,    56,    57,    58,    95,
      96,    97,    98,    99,   100,   101,   102,    -1,    -1,    -1,
     593,    -1,    -1,   480,   481,   482,    46,    47,    48,    49,
      50,    51,    -1,    53,    -1,    -1,    56,    57,    58,    -1,
      -1,    -1,     1,    -1,    -1,    95,    96,    97,    98,    99,
     100,   101,    -1,    -1,    -1,    -1,    -1,   514,   515,   516,
     517,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    95,    96,    97,    98,    99,
     100,   101,   102,    -1,   541,   542,    -1,    46,    47,    48,
      49,    50,    51,    -1,    53,    -1,   553,    56,    57,    58,
      -1,    -1,    -1,    32,    -1,    -1,    -1,    -1,   565,    38,
     567,    -1,    -1,    -1,   571,   572,    -1,    46,    47,    48,
      49,    50,    51,    -1,    53,    -1,    -1,    56,    57,    58,
      -1,    -1,    -1,    -1,   707,    -1,    95,    96,    97,    98,
      99,   100,   101,   102,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    95,    96,    97,    98,
      99,   100,   101,    -1,    -1,    -1,    32,    -1,    -1,    -1,
      -1,    -1,    38,    -1,    -1,    -1,    -1,    -1,    -1,   762,
      46,    47,    48,    49,    50,    51,    -1,    53,    -1,    -1,
      56,    57,    58,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    32,    -1,   670,   671,   672,   673,    38,    -1,    -1,
     677,   678,   679,   680,    -1,    46,    47,    48,    49,    50,
      51,    -1,    53,    -1,    -1,    56,    57,    58,    -1,    95,
      96,    97,    98,    99,   100,   101,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   714,   715,   716,
     717,   718,   719,   720,   721,   722,   723,   724,   725,   726,
     727,   728,   729,    -1,    95,    96,    97,    98,    99,   100,
     101,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
       1,   748,    -1,     4,     5,     6,     7,     8,    -1,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    38,   785,    40,
      41,    42,    43,    44,    45,    -1,   793,    -1,    -1,    -1,
      -1,    52,    -1,    54,    55,    -1,    -1,    -1,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    74,    -1,    76,    77,    78,    79,    80,
      -1,    -1,    83,    84,    85,    86,    87,    88,    89,    90,
      -1,    -1,    -1,    94,    -1,    -1,    -1,    98,    99,    -1,
      -1,   102,    -1,   104,    -1,   106,     4,     5,     6,     7,
       8,    -1,    10,    11,    12,    13,    14,    15,    16,    17,
      18,    19,    20,    21,    22,    23,    24,    25,    26,    27,
      28,    29,    30,    31,    32,    33,    34,    35,    36,    37,
      38,    -1,    40,    41,    42,    43,    44,    45,    -1,    -1,
      -1,    -1,    -1,    -1,    52,    -1,    54,    55,    -1,    -1,
      -1,    59,    60,    61,    62,    63,    64,    65,    66,    67,
      68,    69,    70,    71,    72,    73,    74,    -1,    76,    77,
      78,    79,    80,    -1,    -1,    83,    84,    85,    86,    87,
      88,    89,    90,    -1,    -1,    -1,    94,    -1,    -1,    -1,
      98,    99,    -1,    -1,    -1,    -1,   104,    -1,   106,    -1,
     108,     4,     5,     6,     7,     8,    -1,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    19,    20,    21,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    38,    -1,    40,    41,    42,
      43,    44,    45,    46,    47,    48,    49,    50,    51,    52,
      53,    54,    55,    56,    57,    58,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    74,    -1,    76,    77,    78,    79,    80,    -1,    -1,
      83,    84,    85,    86,    87,    88,    89,    90,    -1,    -1,
      -1,    94,    95,    96,    97,    98,    99,   100,   101,    -1,
     103,   104,    -1,   106,     4,     5,     6,     7,     8,    -1,
      10,    11,    12,    13,    14,    15,    16,    17,    18,    19,
      20,    21,    22,    23,    24,    25,    26,    27,    28,    29,
      30,    31,    32,    33,    34,    35,    36,    37,    38,    -1,
      40,    41,    42,    43,    44,    45,    46,    47,    48,    49,
      50,    51,    52,    53,    54,    55,    56,    57,    58,    59,
      60,    61,    62,    63,    64,    65,    66,    67,    68,    69,
      70,    71,    72,    73,    74,    -1,    76,    77,    78,    79,
      80,    -1,    -1,    83,    84,    85,    86,    87,    88,    89,
      90,    -1,    -1,    -1,    94,    95,    96,    97,    98,    99,
     100,   101,    -1,   103,   104,    -1,   106,     4,     5,     6,
       7,     8,    -1,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    19,    20,    21,    22,    23,    24,    25,    26,
      27,    28,    29,    30,    31,    32,    33,    34,    35,    36,
      37,    38,    -1,    40,    41,    42,    43,    44,    45,    46,
      47,    48,    49,    50,    51,    52,    53,    54,    55,    56,
      57,    58,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    74,    -1,    76,
      77,    78,    79,    80,    -1,    -1,    83,    84,    85,    86,
      87,    88,    89,    90,    -1,    -1,    -1,    94,    95,    96,
      97,    98,    99,   100,   101,    -1,   103,   104,    -1,   106,
       4,     5,     6,     7,     8,    -1,    10,    11,    12,    13,
      14,    15,    16,    17,    18,    19,    20,    21,    22,    23,
      24,    25,    26,    27,    28,    29,    30,    31,    32,    33,
      34,    35,    36,    37,    38,    -1,    40,    41,    42,    43,
      44,    45,    46,    47,    48,    49,    50,    51,    52,    53,
      54,    55,    56,    57,    58,    59,    60,    61,    62,    63,
      64,    65,    66,    67,    68,    69,    70,    71,    72,    73,
      74,    -1,    76,    77,    78,    79,    80,    -1,    -1,    83,
      84,    85,    86,    87,    88,    89,    90,    -1,    -1,    -1,
      94,    95,    96,    97,    98,    99,   100,   101,    -1,   103,
     104,    -1,   106,     4,     5,     6,     7,     8,    -1,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    38,    -1,    40,
      41,    42,    43,    44,    45,    46,    47,    48,    49,    50,
      51,    52,    53,    54,    55,    56,    57,    58,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    74,    -1,    76,    77,    78,    79,    80,
      -1,    -1,    83,    84,    85,    86,    87,    88,    89,    90,
      -1,    -1,    -1,    94,    95,    96,    97,    98,    99,   100,
     101,    -1,    -1,   104,    -1,   106,     4,     5,     6,     7,
       8,    -1,    10,    11,    12,    13,    14,    15,    16,    17,
      18,    19,    20,    21,    22,    23,    24,    25,    26,    27,
      28,    29,    30,    31,    32,    33,    34,    35,    36,    37,
      38,    -1,    40,    41,    42,    43,    44,    45,    -1,    -1,
      -1,    -1,    -1,    -1,    52,    -1,    54,    55,    -1,    -1,
      -1,    59,    60,    61,    62,    63,    64,    65,    66,    67,
      68,    69,    70,    71,    72,    73,    74,    75,    76,    77,
      78,    79,    80,    81,    82,    83,    84,    85,    86,    87,
      88,    89,    90,    -1,    -1,    -1,    94,    -1,    -1,    -1,
      98,    99,    -1,    -1,    -1,    -1,   104,    -1,   106,     4,
       5,     6,     7,     8,    -1,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    -1,    40,    41,    42,    43,    44,
      45,    -1,    -1,    48,    -1,    -1,    -1,    52,    -1,    54,
      55,    -1,    -1,    -1,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    74,
      -1,    76,    77,    78,    79,    80,    -1,    -1,    83,    84,
      85,    86,    87,    88,    89,    90,    -1,    -1,    -1,    94,
      -1,    -1,    -1,    98,    99,    -1,    -1,    -1,    -1,   104,
      -1,   106,     4,     5,     6,     7,     8,    -1,    10,    11,
      12,    13,    14,    15,    16,    17,    18,    19,    20,    21,
      22,    23,    24,    25,    26,    27,    28,    29,    30,    31,
      32,    33,    34,    35,    36,    37,    38,    -1,    40,    41,
      42,    43,    44,    45,    -1,    -1,    -1,    -1,    -1,    -1,
      52,    -1,    54,    55,    -1,    -1,    -1,    59,    60,    61,
      62,    63,    64,    65,    66,    67,    68,    69,    70,    71,
      72,    73,    74,    -1,    76,    77,    78,    79,    80,    -1,
      -1,    83,    84,    85,    86,    87,    88,    89,    90,    -1,
      -1,    -1,    94,    -1,    -1,    -1,    98,    99,    -1,    -1,
      -1,    -1,   104,   105,   106,     4,     5,     6,     7,     8,
      -1,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      19,    20,    21,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    38,
      -1,    40,    41,    42,    43,    44,    45,    -1,    -1,    -1,
      -1,    -1,    -1,    52,    -1,    54,    55,    -1,    -1,    -1,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    74,    -1,    76,    77,    78,
      79,    80,    -1,    -1,    83,    84,    85,    86,    87,    88,
      89,    90,    -1,    -1,    -1,    94,    -1,    -1,    -1,    98,
      99,    -1,    -1,    -1,    -1,   104,   105,   106,     4,     5,
       6,     7,     8,    -1,    10,    11,    12,    13,    14,    15,
      16,    17,    18,    19,    20,    21,    22,    23,    24,    25,
      26,    27,    28,    29,    30,    31,    32,    33,    34,    35,
      36,    37,    38,    -1,    40,    41,    42,    43,    44,    45,
      -1,    -1,    -1,    -1,    -1,    -1,    52,    -1,    54,    55,
      -1,    -1,    -1,    59,    60,    61,    62,    63,    64,    65,
      66,    67,    68,    69,    70,    71,    72,    73,    74,    -1,
      76,    77,    78,    79,    80,    -1,    -1,    83,    84,    85,
      86,    87,    88,    89,    90,    -1,    -1,    -1,    94,    -1,
      -1,    -1,    98,    99,    -1,    -1,    -1,    -1,   104,   105,
     106,     4,     5,     6,     7,     8,    -1,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    19,    20,    21,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    38,    -1,    40,    41,    42,
      43,    44,    45,    -1,    -1,    -1,    -1,    -1,    -1,    52,
      -1,    54,    55,    -1,    -1,    -1,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    74,    -1,    76,    77,    78,    79,    80,    -1,    -1,
      83,    84,    85,    86,    87,    88,    89,    90,    -1,    -1,
      -1,    94,    -1,    -1,    -1,    98,    99,    -1,    -1,    -1,
      -1,   104,   105,   106,     4,     5,     6,     7,     8,    -1,
      10,    11,    12,    13,    14,    15,    16,    17,    18,    19,
      20,    21,    22,    23,    24,    25,    26,    27,    28,    29,
      30,    31,    32,    33,    34,    35,    36,    37,    38,    -1,
      40,    41,    42,    43,    44,    45,    -1,    -1,    -1,    -1,
      -1,    -1,    52,    -1,    54,    55,    -1,    -1,    -1,    59,
      60,    61,    62,    63,    64,    65,    66,    67,    68,    69,
      70,    71,    72,    73,    74,    -1,    76,    77,    78,    79,
      80,    -1,    -1,    83,    84,    85,    86,    87,    88,    89,
      90,    -1,    -1,    -1,    94,    -1,    -1,    -1,    98,    99,
      -1,    -1,    -1,    -1,   104,   105,   106,     4,     5,     6,
       7,     8,    -1,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    19,    20,    21,    22,    23,    24,    25,    26,
      27,    28,    29,    30,    31,    32,    33,    34,    35,    36,
      37,    38,    -1,    40,    41,    42,    43,    44,    45,    -1,
      -1,    -1,    -1,    -1,    -1,    52,    -1,    54,    55,    -1,
      -1,    -1,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    74,    -1,    76,
      77,    78,    79,    80,    -1,    -1,    83,    84,    85,    86,
      87,    88,    89,    90,    -1,    -1,    -1,    94,    -1,    -1,
      -1,    98,    99,    -1,    -1,    -1,    -1,   104,   105,   106,
       4,     5,     6,     7,     8,    -1,    10,    11,    12,    13,
      14,    15,    16,    17,    18,    19,    20,    21,    22,    23,
      24,    25,    26,    27,    28,    29,    30,    31,    32,    33,
      34,    35,    36,    37,    38,    -1,    40,    41,    42,    43,
      44,    45,    -1,    -1,    -1,    -1,    -1,    -1,    52,    -1,
      54,    55,    -1,    -1,    -1,    59,    60,    61,    62,    63,
      64,    65,    66,    67,    68,    69,    70,    71,    72,    73,
      74,    -1,    76,    77,    78,    79,    80,    -1,    -1,    83,
      84,    85,    86,    87,    88,    89,    90,    -1,    -1,    -1,
      94,    -1,    -1,    -1,    98,    99,    -1,    -1,    -1,    -1,
     104,   105,   106,     4,     5,     6,     7,     8,    -1,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    38,    -1,    40,
      41,    42,    43,    44,    45,    -1,    -1,    -1,    -1,    -1,
      -1,    52,    -1,    54,    55,    -1,    -1,    -1,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    74,    -1,    76,    77,    78,    79,    80,
      -1,    -1,    83,    84,    85,    86,    87,    88,    89,    90,
      -1,    -1,    -1,    94,    -1,    -1,    -1,    98,    99,    -1,
      -1,    -1,    -1,   104,   105,   106,     4,     5,     6,     7,
       8,    -1,    10,    11,    12,    13,    14,    15,    16,    17,
      18,    19,    20,    21,    22,    23,    24,    25,    26,    27,
      28,    29,    30,    31,    32,    33,    34,    35,    36,    37,
      38,    -1,    40,    41,    42,    43,    44,    45,    -1,    -1,
      -1,    -1,    -1,    -1,    52,    -1,    54,    55,    -1,    -1,
      -1,    59,    60,    61,    62,    63,    64,    65,    66,    67,
      68,    69,    70,    71,    72,    73,    74,    -1,    76,    77,
      78,    79,    80,    -1,    -1,    83,    84,    85,    86,    87,
      88,    89,    90,    -1,    -1,    -1,    94,    -1,    -1,    -1,
      98,    99,    -1,    -1,    -1,    -1,   104,    -1,   106,     4,
       5,     6,     7,     8,    -1,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    -1,    40,    41,    42,    43,    44,
      45,    -1,    -1,    -1,    -1,    -1,    -1,    52,    -1,    54,
      55,    -1,    -1,    -1,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    74,
      -1,    76,    77,    78,    79,    80,    -1,    -1,    83,    84,
      85,    86,    87,    88,    89,    90,    -1,    -1,    -1,    94,
      -1,    -1,    -1,    98,    99,    -1,    -1,    -1,    -1,   104,
      -1,   106,     4,     5,     6,     7,     8,    -1,    10,    11,
      12,    13,    14,    15,    16,    17,    18,    19,    20,    21,
      22,    23,    24,    25,    26,    27,    28,    29,    30,    31,
      32,    33,    34,    35,    36,    37,    38,    -1,    40,    41,
      42,    43,    44,    45,    -1,    -1,    -1,    -1,    -1,    -1,
      52,    -1,    54,    55,    -1,    -1,    -1,    59,    60,    61,
      62,    63,    64,    65,    66,    67,    68,    69,    70,    71,
      72,    73,    74,    -1,    76,    77,    78,    79,    80,    -1,
      -1,    83,    84,    85,    86,    87,    88,    89,    90,    -1,
      -1,    -1,    94,    -1,    -1,    -1,    98,    99,    -1,    -1,
      -1,    -1,   104,    -1,   106,     4,     5,     6,     7,     8,
      -1,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      19,    20,    21,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    38,
      -1,    40,    41,    42,    43,    44,    45,    -1,    -1,    -1,
      -1,    -1,    -1,    52,    -1,    54,    55,    -1,    -1,    -1,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    74,    -1,    76,    77,    78,
      79,    80,    -1,    -1,    83,    84,    85,    86,    87,    88,
      89,    90,    -1,    -1,    -1,    94,    -1,    -1,    -1,    98,
      99,    -1,    -1,    -1,    -1,   104,    -1,   106,     4,     5,
       6,     7,     8,    -1,    10,    11,    12,    13,    14,    15,
      16,    17,    18,    19,    20,    21,    22,    23,    24,    25,
      26,    27,    28,    29,    30,    31,    32,    33,    34,    35,
      36,    37,    38,    -1,    40,    41,    42,    43,    44,    45,
      -1,    -1,    -1,    -1,    -1,    -1,    52,    -1,    54,    55,
      -1,    -1,    -1,    59,    60,    61,    62,    63,    64,    65,
      66,    67,    68,    69,    70,    71,    72,    73,    74,    -1,
      76,    77,    78,    79,    80,    -1,    -1,    83,    84,    85,
      86,    87,    88,    89,    90,    -1,    -1,    -1,    94,    -1,
      -1,    -1,    98,    99,    -1,    -1,    -1,    -1,   104,    -1,
     106,     4,     5,     6,     7,     8,    -1,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    19,    20,    21,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    38,    -1,    40,    41,    42,
      43,    44,    45,    -1,    -1,    -1,    -1,    -1,    -1,    52,
      -1,    54,    55,    -1,    -1,    -1,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    74,    -1,    76,    77,    78,    79,    80,    -1,    -1,
      83,    84,    85,    86,    87,    88,    89,    90,    -1,    -1,
      -1,    94,    -1,    -1,    -1,    98,    99,    -1,    -1,    -1,
      -1,   104,    -1,   106,     4,     5,     6,     7,     8,    -1,
      10,    11,    12,    13,    14,    15,    16,    17,    18,    19,
      20,    21,    22,    23,    24,    25,    26,    27,    28,    29,
      30,    31,    32,    33,    34,    35,    36,    37,    38,    -1,
      40,    41,    42,    43,    44,    45,    -1,    -1,    -1,    -1,
      -1,    -1,    52,    -1,    54,    55,    -1,    -1,    -1,    59,
      60,    61,    62,    63,    64,    65,    66,    67,    68,    69,
      70,    71,    72,    73,    74,    -1,    76,    77,    78,    79,
      80,    -1,    -1,    83,    84,    85,    86,    87,    88,    89,
      90,    -1,    -1,    -1,    94,    -1,    -1,    -1,    98,    99,
      -1,    -1,    -1,    -1,   104,    -1,   106,     4,     5,     6,
       7,     8,    -1,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    19,    20,    21,    22,    23,    24,    25,    26,
      27,    28,    29,    30,    31,    32,    33,    34,    35,    36,
      37,    38,    -1,    40,    41,    42,    43,    44,    45,    -1,
      -1,    -1,    -1,    -1,    -1,    52,    -1,    54,    55,    -1,
      -1,    -1,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    74,    -1,    76,
      77,    78,    79,    80,    -1,    -1,    83,    84,    85,    86,
      87,    88,    89,    90,    -1,    -1,    -1,    94,    -1,    -1,
      -1,    98,    99,    -1,    -1,    -1,    -1,   104,    -1,   106,
       4,     5,     6,     7,     8,    -1,    10,    11,    12,    13,
      14,    15,    16,    17,    18,    19,    20,    21,    22,    23,
      24,    25,    26,    27,    28,    29,    30,    31,    32,    33,
      34,    35,    36,    37,    38,    -1,    40,    41,    42,    43,
      44,    45,    -1,    -1,    -1,    -1,    -1,    -1,    52,    -1,
      54,    55,    -1,    -1,    -1,    59,    60,    61,    62,    63,
      64,    65,    66,    67,    68,    69,    70,    71,    72,    73,
      74,    -1,    76,    77,    78,    79,    80,    -1,    -1,    83,
      84,    85,    86,    87,    88,    89,    90,    -1,    -1,    -1,
      94,    -1,    -1,    -1,    98,    99,    -1,    -1,    -1,    -1,
     104,    -1,   106,     4,     5,     6,     7,     8,    -1,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    37,    38,    -1,    40,
      41,    42,    43,    44,    45,    -1,    -1,    -1,    -1,    -1,
      -1,    52,    -1,    54,    55,    -1,    -1,    -1,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    74,    -1,    76,    77,    78,    79,    80,
      -1,    -1,    83,    84,    85,    86,    87,    88,    89,    90,
      -1,    -1,    -1,    94,    -1,    -1,    -1,    98,    99,    -1,
      -1,    -1,    -1,   104,    -1,   106,     4,     5,     6,     7,
       8,    -1,    10,    11,    12,    13,    14,    15,    16,    17,
      18,    19,    20,    21,    22,    23,    24,    25,    26,    27,
      28,    29,    30,    31,    32,    33,    34,    35,    36,    37,
      38,    -1,    40,    41,    42,    43,    44,    45,    -1,    -1,
      -1,    -1,    -1,    -1,    52,    -1,    54,    55,    -1,    -1,
      -1,    59,    60,    61,    62,    63,    64,    65,    66,    67,
      68,    69,    70,    71,    72,    73,    74,    -1,    76,    77,
      78,    79,    80,    -1,    -1,    83,    84,    85,    86,    87,
      88,    89,    90,    -1,    -1,    -1,    94,    -1,    -1,    -1,
      98,    99,    -1,    -1,    -1,    -1,   104,    -1,   106,     4,
       5,     6,     7,     8,    -1,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    -1,    40,    41,    42,    43,    44,
      45,    -1,    -1,    -1,    -1,    -1,    -1,    52,    -1,    54,
      55,    -1,    -1,    -1,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    74,
      -1,    76,    77,    78,    79,    80,    -1,    -1,    83,    84,
      85,    86,    87,    88,    89,    90,    -1,    -1,    -1,    94,
      -1,    -1,    -1,    98,    99,    -1,    -1,    -1,    -1,   104,
      -1,   106,     4,     5,     6,     7,     8,    -1,    10,    11,
      12,    13,    14,    15,    16,    17,    18,    19,    20,    21,
      22,    23,    24,    25,    26,    27,    28,    29,    30,    31,
      32,    33,    34,    35,    36,    37,    38,    -1,    40,    41,
      42,    43,    44,    45,    -1,    -1,    -1,    -1,    -1,    -1,
      52,    -1,    54,    55,    -1,    -1,    -1,    59,    60,    61,
      62,    63,    64,    65,    66,    67,    68,    69,    70,    71,
      72,    73,    74,    -1,    76,    77,    78,    79,    80,    -1,
      -1,    83,    84,    85,    86,    87,    88,    89,    90,    -1,
      -1,    -1,    94,    -1,    -1,    -1,    98,    99,    -1,    -1,
      -1,    -1,   104,    -1,   106,     4,     5,     6,     7,     8,
      -1,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      19,    20,    21,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    31,    32,    33,    34,    35,    36,    37,    38,
      -1,    40,    41,    42,    43,    44,    45,    -1,    -1,    -1,
      -1,    -1,    -1,    52,    -1,    54,    55,    -1,    -1,    -1,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    74,    -1,    76,    77,    78,
      79,    80,    -1,    -1,    83,    84,    85,    86,    87,    88,
      89,    90,    -1,    -1,    -1,    94,    -1,    -1,    -1,    98,
      99,    -1,    -1,    -1,    -1,   104,    -1,   106,     4,     5,
       6,     7,     8,    -1,    10,    11,    12,    13,    14,    15,
      16,    17,    18,    19,    20,    21,    22,    23,    24,    25,
      26,    27,    28,    29,    30,    31,    32,    33,    34,    35,
      36,    37,    38,    -1,    40,    41,    42,    43,    44,    45,
      -1,    -1,    -1,    -1,    -1,    -1,    52,    -1,    54,    55,
      -1,    -1,    -1,    59,    60,    61,    62,    63,    64,    65,
      66,    67,    68,    69,    70,    71,    72,    73,    74,    -1,
      76,    77,    78,    79,    80,    -1,    -1,    83,    84,    85,
      86,    87,    88,    89,    90,    -1,    -1,    -1,    94,    -1,
      -1,    -1,    98,    99,    -1,    -1,    -1,    -1,   104,    -1,
     106,     4,     5,     6,     7,     8,    -1,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    19,    20,    21,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    31,    32,
      33,    34,    35,    36,    37,    38,    -1,    40,    41,    42,
      43,    44,    45,    -1,    -1,    -1,    -1,    -1,    -1,    52,
      -1,    54,    55,    -1,    -1,    -1,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    74,    -1,    76,    77,    78,    79,    80,    -1,    -1,
      83,    84,    85,    86,    87,    88,    89,    90,    -1,    -1,
      -1,    94,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     103,   104,    -1,   106,     4,     5,     6,     7,     8,    -1,
      10,    11,    12,    13,    14,    15,    16,    17,    18,    19,
      20,    21,    22,    23,    24,    25,    26,    27,    28,    29,
      30,    31,    32,    33,    34,    35,    36,    37,    38,    -1,
      40,    41,    42,    43,    44,    45,    -1,    -1,    -1,    -1,
      -1,    -1,    52,    -1,    54,    55,    -1,    -1,    -1,    59,
      60,    61,    62,    63,    64,    65,    66,    67,    68,    69,
      70,    71,    72,    73,    74,    -1,    76,    77,    78,    79,
      80,    -1,    -1,    83,    84,    85,    86,    87,    88,    89,
      90,    -1,    -1,    -1,    94,    -1,    -1,     1,    -1,    -1,
      -1,    -1,     6,    -1,   104,    -1,   106,    11,    12,    13,
      14,    15,    16,    17,    18,    -1,    20,    21,    22,    23,
      24,    25,    26,    27,    -1,    29,    30,    31,    32,    33,
      34,    35,    36,    -1,    38,    39,    40,    41,    -1,    43,
      44,    45,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      54,    55,    -1,    -1,    -1,    59,    60,    61,    62,    63,
      64,    65,    66,    67,    68,    69,    70,    71,    72,    73,
      74,    -1,    76,    77,    78,    79,    80,    -1,    -1,    83,
      84,    85,    86,    87,    88,    -1,    -1,    91,    -1,    -1,
      94,    -1,    -1,    -1,    -1,     6,    -1,    -1,   102,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    -1,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      31,    32,    33,    34,    35,    36,    -1,    38,    39,    40,
      41,    42,    43,    44,    45,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    54,    55,    -1,    -1,    -1,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
      71,    72,    73,    74,    -1,    76,    77,    78,    79,    80,
      -1,    -1,    83,    84,    85,    86,    87,    88,    89,    -1,
      91,    -1,    -1,    94,    -1,    -1,    -1,     6,    -1,    -1,
      -1,   102,    11,    12,    13,    14,    15,    16,    17,    18,
      -1,    20,    21,    22,    23,    24,    25,    26,    27,    -1,
      29,    30,    31,    32,    33,    34,    35,    36,    -1,    38,
      39,    40,    41,    -1,    43,    44,    45,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    54,    55,    -1,    -1,    -1,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,    71,    72,    73,    74,    -1,    76,    77,    78,
      79,    80,    -1,    -1,    83,    84,    85,    86,    87,    88,
      46,    47,    91,    49,    -1,    94,    -1,    53,    -1,     6,
      56,    57,    58,   102,    11,    12,    13,    14,    15,    16,
      17,    18,    -1,    20,    21,    22,    23,    24,    25,    26,
      27,    -1,    29,    30,    31,    32,    33,    34,    35,    36,
      -1,    38,    39,    40,    41,    -1,    43,    44,    45,    95,
      96,    97,    98,    99,   100,   101,    -1,    54,    55,    -1,
      -1,    -1,    59,    60,    61,    62,    63,    64,    65,    66,
      67,    68,    69,    70,    71,    72,    73,    74,    -1,    76,
      77,    78,    79,    80,    -1,    -1,    83,    84,    85,    86,
      87,    88,    -1,    -1,    91,    -1,    -1,    94,    -1,    -1,
      -1,     6,    -1,    -1,    -1,   102,    11,    12,    13,    14,
      15,    16,    17,    18,    -1,    20,    21,    22,    23,    24,
      25,    26,    27,    -1,    29,    30,    31,    32,    33,    34,
      35,    36,    -1,    38,    39,    40,    41,    -1,    43,    44,
      45,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    54,
      55,    -1,    -1,    -1,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    74,
      -1,    76,    77,    78,    79,    80,    -1,    -1,    83,    84,
      85,    86,    87,    88,    -1,    -1,    91,    -1,    -1,    94,
      -1,    -1,    -1,     6,    -1,    -1,    -1,   102,    11,    12,
      13,    14,    15,    16,    17,    18,    -1,    20,    21,    22,
      23,    24,    25,    26,    27,    -1,    29,    30,    31,    32,
      33,    34,    35,    36,    -1,    38,    39,    40,    41,    -1,
      43,    44,    45,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    54,    55,    -1,    -1,    -1,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,    71,    72,
      73,    74,    -1,    76,    77,    78,    79,    80,    -1,    -1,
      83,    84,    85,    86,    87,    88,    -1,    -1,    -1,    -1,
      -1,    94,    -1,    -1,    -1,    -1,     6,    -1,    -1,   102,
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
      90,     6,    -1,    -1,    94,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    -1,    40,    41,    42,    43,    44,
      45,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    54,
      55,    -1,    -1,    -1,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    74,
      -1,    76,    77,    78,    79,    80,    -1,    -1,    83,    84,
      85,    86,    87,    88,    89,    90,     6,    -1,    -1,    94,
      -1,    11,    12,    13,    14,    15,    16,    17,    18,    -1,
      20,    21,    22,    23,    24,    -1,    26,    27,    -1,    29,
      30,    31,    32,    33,    34,    35,    36,    -1,    38,    -1,
      40,    41,    -1,    43,    44,    45,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    54,    55,    -1,    -1,    -1,    59,
      60,    61,    62,    63,    64,    65,    66,    67,    68,    69,
      70,    71,    72,    73,    74,    -1,    76,    77,    78,    79,
      80,    32,    -1,    83,    84,    85,    86,    38,    88,    -1,
      -1,    -1,    -1,    -1,    94,    46,    47,    48,    49,    50,
      51,    32,    53,    -1,    -1,    56,    57,    58,    -1,    -1,
      -1,    -1,    -1,    -1,    32,    46,    47,    48,    49,    50,
      51,    -1,    53,    -1,    -1,    56,    57,    58,    46,    47,
      48,    49,    50,    51,    -1,    53,    -1,    32,    56,    57,
      58,    -1,    -1,    -1,    95,    96,    97,    98,    99,   100,
     101,    46,    47,    48,    49,    50,    51,    -1,    53,    -1,
      -1,    56,    57,    58,    95,    96,    97,    98,    99,   100,
     101,    32,    -1,    -1,    -1,    -1,    -1,    95,    96,    97,
      98,    99,   100,   101,    -1,    46,    47,    -1,    49,    50,
      51,    -1,    53,    -1,    -1,    56,    57,    58,    37,    -1,
      95,    96,    97,    98,    99,   100,   101,    46,    47,    48,
      49,    50,    51,    -1,    53,    -1,    -1,    56,    57,    58,
      46,    47,    48,    49,    50,    51,    -1,    53,    -1,    -1,
      56,    57,    58,    -1,    95,    96,    97,    98,    99,   100,
     101,    46,    47,    48,    49,    50,    51,    -1,    53,    -1,
      -1,    56,    57,    58,    -1,    -1,    95,    96,    97,    98,
      99,   100,   101,    -1,    -1,    -1,    -1,    -1,    -1,    95,
      96,    97,    98,    99,   100,   101,    -1,   103,    -1,   105,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      95,    96,    97,    98,    99,   100,   101,    -1,   103,    -1,
     105,    46,    47,    48,    49,    50,    51,    -1,    53,    -1,
      -1,    56,    57,    58,    46,    47,    48,    49,    50,    51,
      -1,    53,    -1,    -1,    56,    57,    58,    46,    47,    48,
      49,    50,    51,    -1,    53,    -1,    -1,    56,    57,    58,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      95,    96,    97,    98,    99,   100,   101,    -1,   103,    -1,
     105,    -1,    -1,    95,    96,    97,    98,    99,   100,   101,
      -1,   103,    -1,   105,    -1,    -1,    95,    96,    97,    98,
      99,   100,   101,    -1,   103,    -1,   105,    46,    47,    48,
      49,    50,    51,    -1,    53,    -1,    -1,    56,    57,    58,
      46,    47,    48,    49,    50,    51,    -1,    53,    -1,    -1,
      56,    57,    58,    46,    47,    48,    49,    50,    51,    -1,
      53,    -1,    -1,    56,    57,    58,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    95,    96,    97,    98,
      99,   100,   101,    -1,   103,    -1,   105,    -1,    -1,    95,
      96,    97,    98,    99,   100,   101,    -1,   103,    -1,   105,
      -1,    -1,    95,    96,    97,    98,    99,   100,   101,    -1,
     103,    -1,   105,    46,    47,    48,    49,    50,    51,    -1,
      53,    -1,    -1,    56,    57,    58,    46,    47,    48,    49,
      50,    51,    -1,    53,    -1,    -1,    56,    57,    58,    46,
      47,    48,    49,    50,    51,    -1,    53,    -1,    -1,    56,
      57,    58,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    95,    96,    97,    98,    99,   100,   101,    -1,
     103,    -1,   105,    -1,    -1,    95,    96,    97,    98,    99,
     100,   101,    -1,    -1,    -1,   105,    -1,    -1,    95,    96,
      97,    98,    99,   100,   101,    -1,    -1,    -1,   105,    46,
      47,    48,    49,    50,    51,    -1,    53,    -1,    -1,    56,
      57,    58,    46,    47,    48,    49,    50,    51,    -1,    53,
      -1,    -1,    56,    57,    58,    46,    47,    48,    49,    50,
      51,    -1,    53,    -1,    -1,    56,    57,    58,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    95,    96,
      97,    98,    99,   100,   101,    -1,    -1,    -1,   105,    -1,
      -1,    95,    96,    97,    98,    99,   100,   101,    -1,    -1,
      -1,   105,    -1,    -1,    95,    96,    97,    98,    99,   100,
     101,    -1,    -1,    -1,   105,    46,    47,    48,    49,    50,
      51,    -1,    53,    -1,    -1,    56,    57,    58,    46,    47,
      48,    49,    50,    51,    -1,    53,    -1,    -1,    56,    57,
      58,    46,    47,    48,    49,    50,    51,    -1,    53,    -1,
      -1,    56,    57,    58,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    95,    96,    97,    98,    99,   100,
     101,    -1,    -1,    -1,   105,    -1,    -1,    95,    96,    97,
      98,    99,   100,   101,    -1,    -1,    -1,   105,    -1,    -1,
      95,    96,    97,    98,    99,   100,   101,    -1,   103,    46,
      47,    48,    49,    50,    51,    -1,    53,    -1,    -1,    56,
      57,    58,    46,    47,    48,    49,    50,    51,    -1,    53,
      -1,    -1,    56,    57,    58,    46,    47,    48,    49,    50,
      51,    -1,    53,    -1,    -1,    56,    57,    58,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    95,    96,
      97,    98,    99,   100,   101,    -1,   103,    -1,    -1,    -1,
      -1,    95,    96,    97,    98,    99,   100,   101,   102,    -1,
      -1,    -1,    -1,    -1,    95,    96,    97,    98,    99,   100,
     101,   102,    46,    47,    48,    49,    50,    51,    -1,    53,
      -1,    -1,    56,    57,    58,    -1,    -1,    -1,    -1,    46,
      47,    48,    49,    50,    51,    -1,    53,    -1,    -1,    56,
      57,    58,    -1,    46,    47,    48,    49,    50,    51,    -1,
      53,    85,    86,    56,    57,    58,    -1,    -1,    -1,    -1,
      -1,    95,    96,    97,    98,    99,   100,   101,    85,    86,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    95,    96,
      97,    98,    99,   100,   101,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    95,    96,    97,    98,    99,   100,   101,    46,
      47,    48,    49,    50,    51,    -1,    53,    -1,    -1,    56,
      57,    58,    46,    47,    -1,    49,    50,    51,    -1,    53,
      -1,    -1,    56,    57,    58,    46,    47,    48,    49,    -1,
      -1,    -1,    53,    -1,    -1,    56,    57,    58,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    95,    96,
      97,    98,    99,   100,   101,    -1,    -1,    -1,    -1,    -1,
      -1,    95,    96,    97,    98,    99,   100,   101,    -1,    -1,
      -1,    -1,    -1,    -1,    95,    96,    97,    98,    99,   100,
     101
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
      84,    85,    86,    87,    88,    89,    91,    94,   102,   110,
     111,   112,   113,   114,   119,   121,   125,   126,   127,   128,
     133,   135,   136,   137,   139,   140,   141,   152,   166,    10,
      17,    19,    20,    22,    23,    24,    25,    28,    29,    31,
      34,    35,    36,    37,    42,    43,    44,    45,    79,    87,
      88,    89,    90,    94,   120,   121,   122,    11,    12,    15,
      16,    59,    61,    63,    65,    79,   156,     1,    35,   102,
     122,   123,   124,     4,     5,     7,     8,    11,    12,    13,
      14,    15,    16,    21,    30,    52,    59,    61,    63,    65,
      79,    84,    98,    99,   104,   106,   122,   129,   130,   132,
     148,   149,   150,   151,   153,   156,   158,   160,   163,   164,
     168,   171,   172,   173,   176,   177,   156,   104,   173,   122,
       1,   102,   173,    35,   129,   173,    40,    41,    12,    13,
      14,    15,    16,    84,   122,   149,   150,   151,   153,   155,
     166,   102,   122,   129,   173,   129,   132,   123,   122,   173,
     123,   122,   102,   127,     0,   112,    48,   104,   129,   173,
       9,    48,   102,   103,    84,   104,   159,   172,   159,   172,
     159,   172,   159,   173,   173,   173,   173,    73,     1,   102,
     102,     1,   102,     1,   102,   103,   104,   104,   159,   104,
     159,   104,   104,   173,   173,   172,    67,    68,    69,    70,
      71,    73,    78,   122,   104,   172,   173,   172,   172,   105,
     153,   173,     4,     5,     7,     8,   108,   122,   169,   170,
     173,   178,   179,   104,     1,   102,   103,   131,   148,   174,
     176,     1,   102,     9,    32,    46,    47,    48,    49,    50,
      51,    53,    56,    57,    58,    95,    96,    97,    98,    99,
     100,   101,   103,   131,   174,     1,   102,   173,    37,   123,
     102,     1,   102,     1,   102,     1,   102,    27,    54,    55,
     122,   173,   104,   104,   104,   104,   104,   104,   104,     9,
      38,    48,   134,     1,   102,     1,   102,    40,     1,   102,
       1,   102,     1,   102,    32,     1,    38,   102,     1,   102,
     123,   173,   105,   173,     1,   102,    48,   102,   104,   173,
     122,   172,   105,   173,    32,    32,    32,    38,    32,    38,
      32,    38,    32,    38,    59,    61,    63,    65,   157,   102,
     102,   102,   122,   173,   173,   173,   173,   173,    32,   174,
      72,    80,    72,    80,    72,    80,    72,    80,    72,    80,
      32,    32,   173,    85,    86,   174,   103,   105,   108,   108,
     108,   108,   107,   108,   103,   107,   107,   103,   105,   153,
     179,   102,   173,    46,    47,    48,    49,    50,    51,    53,
      56,    57,    58,    95,    96,    97,    98,    99,   100,   101,
     102,   104,    30,   173,   173,   173,   173,   173,   173,   173,
     173,   173,   173,   173,   173,   173,   173,   173,   173,   173,
     173,   102,     1,   102,   125,     1,   102,   102,   102,   102,
      12,    15,    16,    79,   122,   153,   154,   156,   154,   154,
      26,    48,     1,   102,   173,   173,   173,   173,   173,   173,
     173,   102,    10,    90,   102,   115,   116,   117,   118,   102,
     173,   102,   102,   102,    74,    76,    83,    84,   167,   172,
     102,   127,   102,   125,   142,   143,   144,   102,     1,   102,
       1,   102,   103,   105,   102,   173,   105,   179,     1,   102,
     103,    16,    16,   172,   173,   172,   173,   172,   173,   172,
     173,    26,    32,   165,   105,   105,   105,   103,   105,   105,
      30,    60,    62,    64,    66,    74,    75,    76,    77,    81,
      82,    83,    84,   161,   162,   172,   161,   105,   172,   172,
     103,   131,   105,   179,   173,   173,   173,   173,   173,   170,
     173,   173,   174,   103,   131,   173,   173,   173,   173,   173,
     173,   173,   173,   173,   173,   173,   173,   173,   173,   173,
     173,   173,   105,   179,   173,   102,   102,   126,   145,   146,
     147,    19,   102,   142,     1,   102,     1,   102,     1,   102,
     173,   173,   102,   142,   105,   105,   105,   103,   105,   105,
     105,     1,   102,   116,   120,   122,   118,   102,   172,   175,
     176,   175,   175,   172,   175,   142,    93,   144,   102,   142,
     102,   179,   102,   102,   131,   102,   105,   179,   172,   172,
      32,    32,    32,    32,   172,   179,   173,   165,   165,   165,
     165,   172,   172,   165,   172,   172,   179,   105,   131,   103,
     131,   105,   131,   145,    19,    91,   138,   147,   102,   125,
     142,   102,   102,   102,     1,   102,    18,    38,   142,    92,
     179,   102,   102,   123,    46,    47,    49,    50,    51,    53,
      56,    57,    58,    95,    96,    97,    98,    99,   100,   101,
      32,    93,   102,   142,    10,   131,   105,   131,   172,   172,
     172,   172,   131,   172,   172,   172,   172,    32,    74,   162,
     131,   105,   179,   105,   105,   138,   102,   125,   102,   145,
     102,   142,    38,   173,    92,   102,   131,     1,   102,   175,
     175,   175,   175,   175,   175,   175,   175,   175,   175,   175,
     175,   175,   175,   175,   175,    74,   102,    10,   120,   105,
     102,   105,   105,    74,   105,   131,   145,   138,   142,    92,
     173,     1,   102,   102,   105,   102,   142,   175,   120,   102,
     172,   105,   138,    92,   102,     1,   102,   102,   142,   142,
     102,   102,   102,   142,   142,    92,   142,    92,    92,   102,
      92,   102,   102,   102
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_uint8 yyr1[] =
{
       0,   109,   110,   111,   111,   112,   112,   112,   112,   112,
     112,   113,   113,   114,   114,   115,   115,   116,   116,   117,
     117,   118,   118,   118,   119,   119,   119,   119,   120,   120,
     120,   121,   121,   121,   121,   121,   121,   121,   121,   121,
     121,   121,   121,   121,   121,   121,   121,   121,   121,   121,
     121,   121,   121,   121,   121,   121,   121,   121,   121,   121,
     121,   121,   121,   121,   121,   121,   121,   121,   121,   121,
     121,   121,   121,   121,   121,   121,   121,   121,   121,   121,
     122,   122,   122,   122,   122,   122,   122,   122,   122,   122,
     122,   122,   122,   122,   122,   122,   122,   122,   122,   122,
     123,   123,   123,   124,   124,   125,   125,   126,   126,   126,
     126,   126,   126,   127,   127,   127,   128,   128,   128,   128,
     128,   128,   128,   128,   128,   128,   128,   128,   128,   128,
     128,   128,   128,   128,   128,   128,   128,   128,   128,   128,
     128,   128,   128,   128,   128,   128,   128,   128,   128,   129,
     129,   129,   129,   129,   129,   129,   129,   130,   130,   130,
     130,   131,   131,   132,   132,   132,   132,   132,   133,   133,
     133,   133,   133,   133,   133,   133,   133,   133,   133,   133,
     133,   134,   134,   135,   135,   135,   135,   135,   135,   136,
     136,   136,   137,   137,   137,   137,   138,   138,   139,   139,
     139,   139,   139,   139,   139,   139,   140,   140,   140,   141,
     142,   142,   143,   143,   144,   144,   145,   145,   146,   146,
     147,   147,   148,   148,   148,   148,   148,   148,   148,   148,
     148,   148,   148,   148,   148,   148,   148,   149,   149,   150,
     150,   150,   151,   151,   151,   151,   151,   151,   151,   151,
     151,   152,   152,   152,   152,   152,   153,   154,   154,   155,
     155,   155,   156,   156,   156,   156,   156,   156,   156,   156,
     156,   156,   156,   156,   156,   156,   156,   157,   157,   157,
     157,   158,   158,   158,   159,   159,   159,   159,   160,   160,
     160,   160,   160,   161,   161,   161,   161,   161,   162,   163,
     163,   163,   163,   163,   163,   163,   163,   163,   163,   164,
     164,   164,   164,   164,   164,   164,   164,   165,   165,   166,
     166,   167,   167,   167,   167,   167,   168,   168,   168,   169,
     169,   169,   170,   170,   170,   170,   170,   171,   171,   172,
     172,   173,   173,   173,   173,   173,   173,   173,   173,   173,
     173,   173,   173,   173,   173,   173,   173,   173,   173,   173,
     174,   174,   174,   174,   174,   174,   174,   174,   174,   174,
     174,   174,   174,   174,   174,   174,   174,   174,   174,   175,
     175,   175,   175,   175,   175,   175,   175,   175,   175,   175,
     175,   175,   175,   175,   175,   175,   175,   176,   176,   177,
     178,   178,   179,   179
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
       4,     3,     4,     3,     4,     3,     5,     7,     2,     0,
       2,     2,     2,     4,     6,     5,     7,     3,     2,     3,
       2,     0,     1,     2,     2,     5,     4,     3,     5,     6,
       5,     6,     5,     6,     5,     6,     4,     5,     5,     4,
       5,     1,     1,     3,     4,     3,     4,     3,     4,     4,
       6,     7,     6,     8,     7,     9,     0,     2,     7,     8,
      11,    12,    12,    13,     9,    10,     4,     6,     7,     2,
       0,     1,     1,     2,     1,     1,     0,     1,     1,     2,
       1,     1,     1,     1,     1,     1,     2,     1,     1,     6,
       8,     3,     1,     1,     1,     1,     1,     3,     5,     2,
       4,     6,     1,     1,     4,     4,     7,     4,     4,     4,
       4,     3,     4,     7,     4,     6,     1,     1,     1,     1,
       1,     2,     2,     5,     2,     5,     2,     2,     4,     6,
       4,     6,     4,     6,     4,     6,     5,     1,     1,     1,
       1,     2,     2,     1,     1,     2,     4,     6,     2,     4,
       4,     1,     1,     1,     1,     5,     2,     2,     2,     3,
       3,     3,     3,     3,     3,     3,     3,     3,     3,     6,
       6,     6,     6,     6,     4,     4,     4,     1,     1,     2,
       4,     1,     2,     5,     2,     2,     3,     3,     3,     1,
       3,     3,     3,     3,     3,     3,     3,     2,     2,     1,
       1,     1,     1,     3,     3,     3,     3,     3,     3,     3,
       3,     3,     3,     3,     3,     3,     3,     3,     3,     3,
       1,     1,     3,     3,     3,     3,     3,     3,     3,     3,
       3,     3,     3,     3,     3,     3,     3,     3,     3,     1,
       1,     3,     3,     3,     3,     3,     3,     3,     3,     3,
       3,     3,     3,     3,     3,     3,     3,     4,     4,     2,
       0,     1,     1,     3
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
#line 233 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 2865 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_tSTRING: /* tSTRING  */
#line 233 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 2871 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_tSYMBOL: /* tSYMBOL  */
#line 233 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 2877 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_tDOTID: /* tDOTID  */
#line 233 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 2883 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_tENDCLAUSE: /* tENDCLAUSE  */
#line 233 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 2889 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_script: /* script  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2895 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_scriptpart: /* scriptpart  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2901 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_macro: /* macro  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2907 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_factory: /* factory  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2913 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_method: /* method  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2919 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_methodlistline: /* methodlistline  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2925 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_handler: /* handler  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2931 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_CMDID: /* CMDID  */
#line 233 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 2937 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_ID: /* ID  */
#line 233 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).s); }
#line 2943 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_stmt: /* stmt  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2949 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_stmt_insideif: /* stmt_insideif  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2955 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_stmtoneliner: /* stmtoneliner  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2961 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_proc: /* proc  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2967 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_asgn: /* asgn  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2973 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_definevars: /* definevars  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2979 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_ifstmt: /* ifstmt  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2985 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_ifelsestmt: /* ifelsestmt  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2991 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_loop: /* loop  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 2997 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_tell: /* tell  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3003 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_when: /* when  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3009 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_stmtlistline: /* stmtlistline  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3015 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_stmtlistline_insideif: /* stmtlistline_insideif  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3021 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_simpleexpr_nounarymath: /* simpleexpr_nounarymath  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3027 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_call: /* call  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3033 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_dotted: /* dotted  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3039 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_dotobj: /* dotobj  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3045 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_stmtdotobj: /* stmtdotobj  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3051 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_var: /* var  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3057 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_varorchunk: /* varorchunk  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3063 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_varorthe: /* varorthe  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3069 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_chunk: /* chunk  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3075 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_object: /* object  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3081 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_the: /* the  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3087 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_theobj: /* theobj  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3093 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_menu: /* menu  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3099 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_thedatetime: /* thedatetime  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3105 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_thenumberof: /* thenumberof  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3111 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_writablethe: /* writablethe  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3117 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_writabletheobj: /* writabletheobj  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3123 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_list: /* list  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3129 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_proppair: /* proppair  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3135 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_unarymath: /* unarymath  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3141 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_simpleexpr: /* simpleexpr  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3147 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_expr: /* expr  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3153 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_expr_nounarymath: /* expr_nounarymath  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3159 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_expr_noeq: /* expr_noeq  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3165 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_sprite: /* sprite  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3171 "engines/director/lingo/lingo-gr.cpp"
        break;

    case YYSYMBOL_spriteref: /* spriteref  */
#line 234 "engines/director/lingo/lingo-gr.y"
            { delete ((*yyvaluep).node); }
#line 3177 "engines/director/lingo/lingo-gr.cpp"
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
#line 240 "engines/director/lingo/lingo-gr.y"
                                                        { g_lingo->_compiler->_assemblyAST = Common::SharedPtr<Node>(new ScriptNode((yyvsp[0].nodelist))); (yyval.node) = nullptr; }
#line 3447 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 3: /* scriptpartlist: scriptpart  */
#line 242 "engines/director/lingo/lingo-gr.y"
                                                                {
		NodeList *list = new NodeList;
		if ((yyvsp[0].node)) {
			list->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = list; }
#line 3458 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 4: /* scriptpartlist: scriptpartlist scriptpart  */
#line 248 "engines/director/lingo/lingo-gr.y"
                                                        {
		if ((yyvsp[0].node)) {
			(yyvsp[-1].nodelist)->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = (yyvsp[-1].nodelist); }
#line 3468 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 5: /* scriptpart: '\n'  */
#line 255 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = nullptr; }
#line 3474 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 10: /* scriptpart: tENDCLAUSE endargdef '\n'  */
#line 260 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = nullptr; delete (yyvsp[-2].s); }
#line 3480 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 11: /* macro: tMACRO ID idlist '\n' stmtlist  */
#line 289 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new HandlerNode((yyvsp[-3].s), (yyvsp[-2].idlist), (yyvsp[0].nodelist)); }
#line 3486 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 12: /* macro: tMACRO ID idlist error '\n' stmtlist  */
#line 290 "engines/director/lingo/lingo-gr.y"
                                                { TRIM_GARBAGE((yyval.node), new HandlerNode((yyvsp[-4].s), (yyvsp[-3].idlist), (yyvsp[0].nodelist))); }
#line 3492 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 13: /* factory: tFACTORY ID '\n' methodlist  */
#line 295 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new FactoryNode((yyvsp[-2].s), (yyvsp[0].nodelist)); }
#line 3498 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 14: /* factory: tFACTORY ID error '\n' methodlist  */
#line 296 "engines/director/lingo/lingo-gr.y"
                                                { TRIM_GARBAGE((yyval.node), new FactoryNode((yyvsp[-3].s), (yyvsp[0].nodelist))); }
#line 3504 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 15: /* method: tMETHOD ID idlist '\n' stmtlist  */
#line 299 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new HandlerNode((yyvsp[-3].s), (yyvsp[-2].idlist), (yyvsp[0].nodelist)); }
#line 3510 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 16: /* method: tMETHOD ID idlist error '\n' stmtlist  */
#line 300 "engines/director/lingo/lingo-gr.y"
                                                        { TRIM_GARBAGE((yyval.node), new HandlerNode((yyvsp[-4].s), (yyvsp[-3].idlist), (yyvsp[0].nodelist))); }
#line 3516 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 17: /* methodlist: %empty  */
#line 303 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.nodelist) = new NodeList; }
#line 3522 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 19: /* nonemptymethodlist: methodlistline  */
#line 307 "engines/director/lingo/lingo-gr.y"
                                                                {
		NodeList *list = new NodeList;
		if ((yyvsp[0].node)) {
			list->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = list; }
#line 3533 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 20: /* nonemptymethodlist: nonemptymethodlist methodlistline  */
#line 313 "engines/director/lingo/lingo-gr.y"
                                                        {
		if ((yyvsp[0].node)) {
			(yyvsp[-1].nodelist)->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = (yyvsp[-1].nodelist); }
#line 3543 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 21: /* methodlistline: '\n'  */
#line 320 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = nullptr; }
#line 3549 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 23: /* methodlistline: tENDCLAUSE endargdef '\n'  */
#line 322 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = nullptr; delete (yyvsp[-2].s); }
#line 3555 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 24: /* handler: tON ID idlist '\n' stmtlist tENDCLAUSE endargdef '\n'  */
#line 327 "engines/director/lingo/lingo-gr.y"
                                                               {	// D3
		(yyval.node) = new HandlerNode((yyvsp[-6].s), (yyvsp[-5].idlist), (yyvsp[-3].nodelist));
		checkEnd((yyvsp[-2].s), (yyvsp[-6].s), false);
		delete (yyvsp[-2].s); }
#line 3564 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 25: /* handler: tON ID idlist error '\n' stmtlist tENDCLAUSE endargdef '\n'  */
#line 331 "engines/director/lingo/lingo-gr.y"
                                                                      {	// D3
		TRIM_GARBAGE((yyval.node), new HandlerNode((yyvsp[-7].s), (yyvsp[-6].idlist), (yyvsp[-3].nodelist)));
		checkEnd((yyvsp[-2].s), (yyvsp[-7].s), false);
		delete (yyvsp[-2].s); }
#line 3573 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 26: /* handler: tON ID idlist '\n' stmtlist  */
#line 335 "engines/director/lingo/lingo-gr.y"
                                      {	// D4. No 'end' clause
		(yyval.node) = new HandlerNode((yyvsp[-3].s), (yyvsp[-2].idlist), (yyvsp[0].nodelist)); }
#line 3580 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 27: /* handler: tON ID idlist error '\n' stmtlist  */
#line 337 "engines/director/lingo/lingo-gr.y"
                                            {	// D4. No 'end' clause
		TRIM_GARBAGE((yyval.node), new HandlerNode((yyvsp[-4].s), (yyvsp[-3].idlist), (yyvsp[0].nodelist))); }
#line 3587 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 29: /* endargdef: ID  */
#line 342 "engines/director/lingo/lingo-gr.y"
                                                        { delete (yyvsp[0].s); }
#line 3593 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 30: /* endargdef: endargdef ',' ID  */
#line 343 "engines/director/lingo/lingo-gr.y"
                                                { delete (yyvsp[0].s); }
#line 3599 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 32: /* CMDID: tABBREVIATED  */
#line 351 "engines/director/lingo/lingo-gr.y"
                        { (yyval.s) = new Common::String("abbreviated"); }
#line 3605 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 33: /* CMDID: tABBREV  */
#line 352 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("abbrev"); }
#line 3611 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 34: /* CMDID: tABBR  */
#line 353 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("abbr"); }
#line 3617 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 35: /* CMDID: tAFTER  */
#line 354 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("after"); }
#line 3623 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 36: /* CMDID: tBEFORE  */
#line 355 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("before"); }
#line 3629 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 37: /* CMDID: tCAST  */
#line 356 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("cast"); }
#line 3635 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 38: /* CMDID: tCASTLIB  */
#line 357 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("castLib"); }
#line 3641 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 39: /* CMDID: tCHAR  */
#line 358 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("char"); }
#line 3647 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 40: /* CMDID: tCHARS  */
#line 359 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("chars"); }
#line 3653 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 41: /* CMDID: tDATE  */
#line 360 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("date"); }
#line 3659 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 42: /* CMDID: tDELETE  */
#line 361 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("delete"); }
#line 3665 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 43: /* CMDID: tDOWN  */
#line 362 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("down"); }
#line 3671 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 44: /* CMDID: tFIELD  */
#line 363 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("field"); }
#line 3677 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 45: /* CMDID: tFRAME  */
#line 364 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("frame"); }
#line 3683 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 46: /* CMDID: tHILITE  */
#line 365 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("hilite"); }
#line 3689 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 47: /* CMDID: tIN  */
#line 366 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("in"); }
#line 3695 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 48: /* CMDID: tINTERSECTS  */
#line 367 "engines/director/lingo/lingo-gr.y"
                        { (yyval.s) = new Common::String("intersects"); }
#line 3701 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 49: /* CMDID: tINTO  */
#line 368 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("into"); }
#line 3707 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 50: /* CMDID: tITEM  */
#line 369 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("item"); }
#line 3713 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 51: /* CMDID: tITEMS  */
#line 370 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("items"); }
#line 3719 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 52: /* CMDID: tLAST  */
#line 371 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("last"); }
#line 3725 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 53: /* CMDID: tLINE  */
#line 372 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("line"); }
#line 3731 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 54: /* CMDID: tLINES  */
#line 373 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("lines"); }
#line 3737 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 55: /* CMDID: tLONG  */
#line 374 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("long"); }
#line 3743 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 56: /* CMDID: tMEMBER  */
#line 375 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("member"); }
#line 3749 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 57: /* CMDID: tMENU  */
#line 376 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("menu"); }
#line 3755 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 58: /* CMDID: tMENUITEM  */
#line 377 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("menuItem"); }
#line 3761 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 59: /* CMDID: tMENUITEMS  */
#line 378 "engines/director/lingo/lingo-gr.y"
                        { (yyval.s) = new Common::String("menuItems"); }
#line 3767 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 60: /* CMDID: tMOVIE  */
#line 379 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("movie"); }
#line 3773 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 61: /* CMDID: tNEXT  */
#line 380 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("next"); }
#line 3779 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 62: /* CMDID: tNUMBER  */
#line 381 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("number"); }
#line 3785 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 63: /* CMDID: tOF  */
#line 382 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("of"); }
#line 3791 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 64: /* CMDID: tPREVIOUS  */
#line 383 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("previous"); }
#line 3797 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 65: /* CMDID: tREPEAT  */
#line 384 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("repeat"); }
#line 3803 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 66: /* CMDID: tSCRIPT  */
#line 385 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("script"); }
#line 3809 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 67: /* CMDID: tASSERTERROR  */
#line 386 "engines/director/lingo/lingo-gr.y"
                        { (yyval.s) = new Common::String("scummvmAssertError"); }
#line 3815 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 68: /* CMDID: tSHORT  */
#line 387 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("short"); }
#line 3821 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 69: /* CMDID: tSOUND  */
#line 388 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("sound"); }
#line 3827 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 70: /* CMDID: tSPRITE  */
#line 389 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("sprite"); }
#line 3833 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 71: /* CMDID: tTHE  */
#line 390 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("the"); }
#line 3839 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 72: /* CMDID: tTIME  */
#line 391 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("time"); }
#line 3845 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 73: /* CMDID: tTO  */
#line 392 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("to"); }
#line 3851 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 74: /* CMDID: tWHILE  */
#line 393 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("while"); }
#line 3857 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 75: /* CMDID: tWINDOW  */
#line 394 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("window"); }
#line 3863 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 76: /* CMDID: tWITH  */
#line 395 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("with"); }
#line 3869 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 77: /* CMDID: tWITHIN  */
#line 396 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("within"); }
#line 3875 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 78: /* CMDID: tWORD  */
#line 397 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("word"); }
#line 3881 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 79: /* CMDID: tWORDS  */
#line 398 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("words"); }
#line 3887 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 81: /* ID: tELSE  */
#line 402 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("else"); }
#line 3893 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 82: /* ID: tENDCLAUSE  */
#line 403 "engines/director/lingo/lingo-gr.y"
                        { (yyval.s) = new Common::String("end"); delete (yyvsp[0].s); }
#line 3899 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 83: /* ID: tEXIT  */
#line 404 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("exit"); }
#line 3905 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 84: /* ID: tFACTORY  */
#line 405 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("factory"); }
#line 3911 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 85: /* ID: tGLOBAL  */
#line 406 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("global"); }
#line 3917 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 86: /* ID: tGO  */
#line 407 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("go"); }
#line 3923 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 87: /* ID: tIF  */
#line 408 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("if"); }
#line 3929 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 88: /* ID: tINSTANCE  */
#line 409 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("instance"); }
#line 3935 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 89: /* ID: tMACRO  */
#line 410 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("macro"); }
#line 3941 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 90: /* ID: tMETHOD  */
#line 411 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("method"); }
#line 3947 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 91: /* ID: tON  */
#line 412 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("on"); }
#line 3953 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 92: /* ID: tOPEN  */
#line 413 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("open"); }
#line 3959 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 93: /* ID: tPLAY  */
#line 414 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("play"); }
#line 3965 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 94: /* ID: tPROPERTY  */
#line 415 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("property"); }
#line 3971 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 95: /* ID: tPUT  */
#line 416 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("put"); }
#line 3977 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 96: /* ID: tRETURN  */
#line 417 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("return"); }
#line 3983 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 97: /* ID: tSET  */
#line 418 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("set"); }
#line 3989 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 98: /* ID: tTELL  */
#line 419 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("tell"); }
#line 3995 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 99: /* ID: tTHEN  */
#line 420 "engines/director/lingo/lingo-gr.y"
                                { (yyval.s) = new Common::String("then"); }
#line 4001 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 100: /* idlist: %empty  */
#line 423 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.idlist) = new IDList; }
#line 4007 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 103: /* nonemptyidlist: ID  */
#line 428 "engines/director/lingo/lingo-gr.y"
                                                                {
		Common::Array<Common::String *> *list = new IDList;
		list->push_back((yyvsp[0].s));
		(yyval.idlist) = list; }
#line 4016 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 104: /* nonemptyidlist: nonemptyidlist ',' ID  */
#line 432 "engines/director/lingo/lingo-gr.y"
                                                        {
		(yyvsp[-2].idlist)->push_back((yyvsp[0].s));
		(yyval.idlist) = (yyvsp[-2].idlist); }
#line 4024 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 106: /* stmt: tENDIF '\n'  */
#line 443 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = nullptr; }
#line 4030 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 116: /* proc: CMDID cmdargs '\n'  */
#line 459 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new CmdNode((yyvsp[-2].s), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 4036 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 117: /* proc: CMDID cmdargs error '\n'  */
#line 460 "engines/director/lingo/lingo-gr.y"
                                                        { TRIM_GARBAGE((yyval.node), new CmdNode((yyvsp[-3].s), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 4042 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 118: /* proc: tPUT cmdargs '\n'  */
#line 461 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new CmdNode(new Common::String("put"), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 4048 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 119: /* proc: tPUT cmdargs error '\n'  */
#line 462 "engines/director/lingo/lingo-gr.y"
                                                                        { TRIM_GARBAGE((yyval.node), new CmdNode(new Common::String("put"), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 4054 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 120: /* proc: tGO cmdargs '\n'  */
#line 463 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new CmdNode(new Common::String("go"), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 4060 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 121: /* proc: tGO cmdargs error '\n'  */
#line 464 "engines/director/lingo/lingo-gr.y"
                                                                        { TRIM_GARBAGE((yyval.node), new CmdNode(new Common::String("go"), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 4066 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 122: /* proc: tGO frameargs '\n'  */
#line 465 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new CmdNode(new Common::String("go"), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 4072 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 123: /* proc: tGO frameargs error '\n'  */
#line 466 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new CmdNode(new Common::String("go"), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 4078 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 124: /* proc: tPLAY cmdargs '\n'  */
#line 467 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new CmdNode(new Common::String("play"), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 4084 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 125: /* proc: tPLAY cmdargs error '\n'  */
#line 468 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new CmdNode(new Common::String("play"), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 4090 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 126: /* proc: tPLAY frameargs '\n'  */
#line 469 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new CmdNode(new Common::String("play"), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 4096 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 127: /* proc: tPLAY frameargs error '\n'  */
#line 470 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new CmdNode(new Common::String("play"), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 4102 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 128: /* proc: tOPEN cmdargs '\n'  */
#line 471 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new CmdNode(new Common::String("open"), (yyvsp[-1].nodelist), g_lingo->_compiler->_linenumber - 1); }
#line 4108 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 129: /* proc: tOPEN cmdargs error '\n'  */
#line 472 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new CmdNode(new Common::String("open"), (yyvsp[-2].nodelist), g_lingo->_compiler->_linenumber - 1)); }
#line 4114 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 130: /* proc: tOPEN expr tWITH expr '\n'  */
#line 473 "engines/director/lingo/lingo-gr.y"
                                                 {
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back((yyvsp[-1].node));
		(yyval.node) = new CmdNode(new Common::String("open"), args, g_lingo->_compiler->_linenumber - 1); }
#line 4124 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 131: /* proc: tNEXT tREPEAT '\n'  */
#line 478 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new NextRepeatNode(); }
#line 4130 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 132: /* proc: tNEXT tREPEAT error '\n'  */
#line 479 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new NextRepeatNode()); }
#line 4136 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 133: /* proc: tEXIT tREPEAT '\n'  */
#line 480 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new ExitRepeatNode(); }
#line 4142 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 134: /* proc: tEXIT tREPEAT error '\n'  */
#line 481 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new ExitRepeatNode()); }
#line 4148 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 135: /* proc: tEXIT '\n'  */
#line 482 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new ExitNode(); }
#line 4154 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 136: /* proc: tEXIT error '\n'  */
#line 483 "engines/director/lingo/lingo-gr.y"
                                                                        { TRIM_GARBAGE((yyval.node), new ExitNode()); }
#line 4160 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 137: /* proc: tRETURN '\n'  */
#line 484 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new ReturnNode(nullptr); }
#line 4166 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 138: /* proc: tRETURN error '\n'  */
#line 485 "engines/director/lingo/lingo-gr.y"
                                                                        { TRIM_GARBAGE((yyval.node), new ReturnNode(nullptr)); }
#line 4172 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 139: /* proc: tRETURN expr '\n'  */
#line 486 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new ReturnNode((yyvsp[-1].node)); }
#line 4178 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 140: /* proc: tRETURN expr error '\n'  */
#line 487 "engines/director/lingo/lingo-gr.y"
                                                                        { TRIM_GARBAGE((yyval.node), new ReturnNode((yyvsp[-2].node))); }
#line 4184 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 141: /* proc: tDELETE chunk '\n'  */
#line 488 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new DeleteNode((yyvsp[-1].node)); }
#line 4190 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 142: /* proc: tDELETE chunk error '\n'  */
#line 489 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new DeleteNode((yyvsp[-2].node))); }
#line 4196 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 143: /* proc: tHILITE chunk '\n'  */
#line 490 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new HiliteNode((yyvsp[-1].node)); }
#line 4202 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 144: /* proc: tHILITE chunk error '\n'  */
#line 491 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new HiliteNode((yyvsp[-2].node))); }
#line 4208 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 145: /* proc: stmtdotobj tDOTID '\n'  */
#line 492 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new DotNode((yyvsp[-2].node), (yyvsp[-1].s), new NodeList, true); }
#line 4214 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 146: /* proc: stmtdotobj tDOTID '(' ')' '\n'  */
#line 493 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new DotNode((yyvsp[-4].node), (yyvsp[-3].s), new NodeList, true); }
#line 4220 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 147: /* proc: stmtdotobj tDOTID '(' nonemptyexprlist trailingcomma ')' '\n'  */
#line 494 "engines/director/lingo/lingo-gr.y"
                                                                                { (yyval.node) = new DotNode((yyvsp[-6].node), (yyvsp[-5].s), (yyvsp[-3].nodelist), true); }
#line 4226 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 148: /* proc: tASSERTERROR stmtoneliner  */
#line 495 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new AssertErrorNode((yyvsp[0].node)); }
#line 4232 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 149: /* cmdargs: %empty  */
#line 498 "engines/director/lingo/lingo-gr.y"
                                                                                        {
		// This matches `cmd`
		(yyval.nodelist) = new NodeList; }
#line 4240 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 150: /* cmdargs: expr trailingcomma  */
#line 501 "engines/director/lingo/lingo-gr.y"
                                                                                        {
		// This matches `cmd arg` and `cmd(arg)`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-1].node));
		(yyval.nodelist) = args; }
#line 4250 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 152: /* cmdargs: '(' ')'  */
#line 508 "engines/director/lingo/lingo-gr.y"
                                                                        {
		// This matches `cmd()`
		(yyval.nodelist) = new NodeList; }
#line 4258 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 153: /* cmdargs: '(' expr ',' ')'  */
#line 511 "engines/director/lingo/lingo-gr.y"
                           {
		// This matches `cmd(arg,)`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-2].node));
		(yyval.nodelist) = args; }
#line 4268 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 154: /* cmdargs: '(' expr ',' nonemptyexprlist trailingcomma ')'  */
#line 516 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `cmd(arg, ...)`
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-4].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 4277 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 155: /* cmdargs: '(' var expr_nounarymath trailingcomma ')'  */
#line 520 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `obj(method arg)`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back((yyvsp[-2].node));
		(yyval.nodelist) = args; }
#line 4288 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 156: /* cmdargs: '(' var expr_nounarymath ',' nonemptyexprlist trailingcomma ')'  */
#line 526 "engines/director/lingo/lingo-gr.y"
                                                                                        {
		// This matches `obj(method arg, ...)`
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-4].node));
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-5].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 4298 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 157: /* cmdarglist: expr ',' expr  */
#line 536 "engines/director/lingo/lingo-gr.y"
                                                {
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-2].node));
		args->push_back((yyvsp[0].node));
		(yyval.nodelist) = args; }
#line 4308 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 158: /* cmdarglist: expr expr_nounarymath  */
#line 541 "engines/director/lingo/lingo-gr.y"
                                                        {
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-1].node));
		args->push_back((yyvsp[0].node));
		(yyval.nodelist) = args; }
#line 4318 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 159: /* cmdarglist: cmdarglist ',' expr  */
#line 546 "engines/director/lingo/lingo-gr.y"
                                                        {
		(yyvsp[-2].nodelist)->push_back((yyvsp[0].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 4326 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 160: /* cmdarglist: cmdarglist expr_nounarymath  */
#line 549 "engines/director/lingo/lingo-gr.y"
                                                        {
		(yyvsp[-1].nodelist)->push_back((yyvsp[0].node));
		(yyval.nodelist) = (yyvsp[-1].nodelist); }
#line 4334 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 163: /* frameargs: tFRAME expr  */
#line 560 "engines/director/lingo/lingo-gr.y"
                                                                        {
		// This matches `play frame arg`
		NodeList *args = new NodeList;
		args->push_back(new FrameNode((yyvsp[0].node)));
		(yyval.nodelist) = args; }
#line 4344 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 164: /* frameargs: tMOVIE expr  */
#line 565 "engines/director/lingo/lingo-gr.y"
                                                                                {
		// This matches `play movie arg`
		NodeList *args = new NodeList;
		args->push_back(new IntNode(1));
		args->push_back(new MovieNode((yyvsp[0].node)));
		(yyval.nodelist) = args; }
#line 4355 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 165: /* frameargs: tFRAME expr tOF tMOVIE expr  */
#line 571 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `play frame arg of movie arg`
		NodeList *args = new NodeList;
		args->push_back(new FrameNode((yyvsp[-3].node)));
		args->push_back(new MovieNode((yyvsp[0].node)));
		(yyval.nodelist) = args; }
#line 4366 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 166: /* frameargs: expr tOF tMOVIE expr  */
#line 577 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `play arg of movie arg` (weird but valid)
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back(new MovieNode((yyvsp[0].node)));
		(yyval.nodelist) = args; }
#line 4377 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 167: /* frameargs: tFRAME expr expr_nounarymath  */
#line 583 "engines/director/lingo/lingo-gr.y"
                                                        {
		// This matches `play frame arg arg` (also weird but valid)
		NodeList *args = new NodeList;
		args->push_back(new FrameNode((yyvsp[-1].node)));
		args->push_back((yyvsp[0].node));
		(yyval.nodelist) = args; }
#line 4388 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 168: /* asgn: tPUT expr tINTO varorchunk '\n'  */
#line 591 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new PutIntoNode((yyvsp[-3].node), (yyvsp[-1].node)); }
#line 4394 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 169: /* asgn: tPUT expr tINTO varorchunk error '\n'  */
#line 592 "engines/director/lingo/lingo-gr.y"
                                                { TRIM_GARBAGE((yyval.node), new PutIntoNode((yyvsp[-4].node), (yyvsp[-2].node))); }
#line 4400 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 170: /* asgn: tPUT expr tAFTER varorchunk '\n'  */
#line 593 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PutAfterNode((yyvsp[-3].node), (yyvsp[-1].node)); }
#line 4406 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 171: /* asgn: tPUT expr tAFTER varorchunk error '\n'  */
#line 594 "engines/director/lingo/lingo-gr.y"
                                                        { TRIM_GARBAGE((yyval.node), new PutAfterNode((yyvsp[-4].node), (yyvsp[-2].node))); }
#line 4412 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 172: /* asgn: tPUT expr tBEFORE varorchunk '\n'  */
#line 595 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PutBeforeNode((yyvsp[-3].node), (yyvsp[-1].node)); }
#line 4418 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 173: /* asgn: tPUT expr tBEFORE varorchunk error '\n'  */
#line 596 "engines/director/lingo/lingo-gr.y"
                                                        { TRIM_GARBAGE((yyval.node), new PutBeforeNode((yyvsp[-4].node), (yyvsp[-2].node))); }
#line 4424 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 174: /* asgn: tSET varorthe to expr '\n'  */
#line 597 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new SetNode((yyvsp[-3].node), (yyvsp[-1].node)); }
#line 4430 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 175: /* asgn: tSET varorthe to expr error '\n'  */
#line 598 "engines/director/lingo/lingo-gr.y"
                                                { TRIM_GARBAGE((yyval.node), new SetNode((yyvsp[-4].node), (yyvsp[-2].node))); }
#line 4436 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 176: /* asgn: CMDID tEQ expr '\n'  */
#line 601 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SetNode(new VarNode((yyvsp[-3].s)), (yyvsp[-1].node)); }
#line 4442 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 177: /* asgn: CMDID tEQ expr error '\n'  */
#line 602 "engines/director/lingo/lingo-gr.y"
                                                        { TRIM_GARBAGE((yyval.node), new SetNode(new VarNode((yyvsp[-4].s)), (yyvsp[-2].node))); }
#line 4448 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 178: /* asgn: stmtdotobj tDOTID tEQ expr '\n'  */
#line 603 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new SetNode(new DotNode((yyvsp[-4].node), (yyvsp[-3].s), nullptr), (yyvsp[-1].node)); }
#line 4454 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 179: /* asgn: writablethe tEQ expr '\n'  */
#line 604 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SetNode((yyvsp[-3].node), (yyvsp[-1].node)); }
#line 4460 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 180: /* asgn: writablethe tEQ expr error '\n'  */
#line 605 "engines/director/lingo/lingo-gr.y"
                                                { TRIM_GARBAGE((yyval.node), new SetNode((yyvsp[-4].node), (yyvsp[-2].node))); }
#line 4466 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 183: /* definevars: tGLOBAL idlist '\n'  */
#line 610 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new GlobalNode((yyvsp[-1].idlist)); }
#line 4472 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 184: /* definevars: tGLOBAL idlist error '\n'  */
#line 611 "engines/director/lingo/lingo-gr.y"
                                                        { TRIM_GARBAGE((yyval.node), new GlobalNode((yyvsp[-2].idlist))); }
#line 4478 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 185: /* definevars: tPROPERTY idlist '\n'  */
#line 612 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new PropertyNode((yyvsp[-1].idlist)); }
#line 4484 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 186: /* definevars: tPROPERTY idlist error '\n'  */
#line 613 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new PropertyNode((yyvsp[-2].idlist))); }
#line 4490 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 187: /* definevars: tINSTANCE idlist '\n'  */
#line 614 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new InstanceNode((yyvsp[-1].idlist)); }
#line 4496 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 188: /* definevars: tINSTANCE idlist error '\n'  */
#line 615 "engines/director/lingo/lingo-gr.y"
                                                                { TRIM_GARBAGE((yyval.node), new InstanceNode((yyvsp[-2].idlist))); }
#line 4502 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 189: /* ifstmt: tIF expr tTHEN stmt  */
#line 618 "engines/director/lingo/lingo-gr.y"
                            {
		NodeList *stmtlist = new NodeList;
		stmtlist->push_back((yyvsp[0].node));
		(yyval.node) = new IfStmtNode((yyvsp[-2].node), stmtlist); }
#line 4511 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 190: /* ifstmt: tIF expr tTHEN '\n' stmtlist_insideif endif  */
#line 622 "engines/director/lingo/lingo-gr.y"
                                                      {
		(yyval.node) = new IfStmtNode((yyvsp[-4].node), (yyvsp[-1].nodelist)); }
#line 4518 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 191: /* ifstmt: tIF expr tTHEN error '\n' stmtlist_insideif endif  */
#line 624 "engines/director/lingo/lingo-gr.y"
                                                            {
		TRIM_GARBAGE((yyval.node), new IfStmtNode((yyvsp[-5].node), (yyvsp[-1].nodelist))); }
#line 4525 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 192: /* ifelsestmt: tIF expr tTHEN stmt tELSE stmt  */
#line 628 "engines/director/lingo/lingo-gr.y"
                                                         {
		NodeList *stmtlist1 = new NodeList;
		stmtlist1->push_back((yyvsp[-2].node));
		NodeList *stmtlist2 = new NodeList;
		stmtlist2->push_back((yyvsp[0].node));
		(yyval.node) = new IfElseStmtNode((yyvsp[-4].node), stmtlist1, stmtlist2); }
#line 4536 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 193: /* ifelsestmt: tIF expr tTHEN stmt tELSE '\n' stmtlist_insideif endif  */
#line 634 "engines/director/lingo/lingo-gr.y"
                                                                                   {
		NodeList *stmtlist1 = new NodeList;
		stmtlist1->push_back((yyvsp[-4].node));
		(yyval.node) = new IfElseStmtNode((yyvsp[-6].node), stmtlist1, (yyvsp[-1].nodelist)); }
#line 4545 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 194: /* ifelsestmt: tIF expr tTHEN '\n' stmtlist_insideif tELSE stmt  */
#line 638 "engines/director/lingo/lingo-gr.y"
                                                                             {
		NodeList *stmtlist2 = new NodeList;
		stmtlist2->push_back((yyvsp[0].node));
		(yyval.node) = new IfElseStmtNode((yyvsp[-5].node), (yyvsp[-2].nodelist), stmtlist2); }
#line 4554 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 195: /* ifelsestmt: tIF expr tTHEN '\n' stmtlist_insideif tELSE '\n' stmtlist_insideif endif  */
#line 642 "engines/director/lingo/lingo-gr.y"
                                                                                                         {
		(yyval.node) = new IfElseStmtNode((yyvsp[-7].node), (yyvsp[-4].nodelist), (yyvsp[-1].nodelist)); }
#line 4561 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 196: /* endif: %empty  */
#line 646 "engines/director/lingo/lingo-gr.y"
                        {
		LingoCompiler *compiler = g_lingo->_compiler;
		warning("LingoCompiler::parse: no end if at line %d col %d in %s id: %d",
			compiler->_linenumber, compiler->_colnumber, scriptType2str(compiler->_assemblyContext->_scriptType),
			compiler->_assemblyContext->_id);

		}
#line 4573 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 198: /* loop: tREPEAT tWHILE expr '\n' stmtlist tENDREPEAT '\n'  */
#line 655 "engines/director/lingo/lingo-gr.y"
                                                        {
		(yyval.node) = new RepeatWhileNode((yyvsp[-4].node), (yyvsp[-2].nodelist)); }
#line 4580 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 199: /* loop: tREPEAT tWHILE expr error '\n' stmtlist tENDREPEAT '\n'  */
#line 657 "engines/director/lingo/lingo-gr.y"
                                                                  {
		TRIM_GARBAGE((yyval.node), new RepeatWhileNode((yyvsp[-5].node), (yyvsp[-2].nodelist))); }
#line 4587 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 200: /* loop: tREPEAT tWITH ID tEQ expr tTO expr '\n' stmtlist tENDREPEAT '\n'  */
#line 659 "engines/director/lingo/lingo-gr.y"
                                                                                       {
		(yyval.node) = new RepeatWithToNode((yyvsp[-8].s), (yyvsp[-6].node), false, (yyvsp[-4].node), (yyvsp[-2].nodelist)); }
#line 4594 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 201: /* loop: tREPEAT tWITH ID tEQ expr tTO expr error '\n' stmtlist tENDREPEAT '\n'  */
#line 661 "engines/director/lingo/lingo-gr.y"
                                                                                             {
		TRIM_GARBAGE((yyval.node), new RepeatWithToNode((yyvsp[-9].s), (yyvsp[-7].node), false, (yyvsp[-5].node), (yyvsp[-2].nodelist))); }
#line 4601 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 202: /* loop: tREPEAT tWITH ID tEQ expr tDOWN tTO expr '\n' stmtlist tENDREPEAT '\n'  */
#line 663 "engines/director/lingo/lingo-gr.y"
                                                                                             {
		(yyval.node) = new RepeatWithToNode((yyvsp[-9].s), (yyvsp[-7].node), true, (yyvsp[-4].node), (yyvsp[-2].nodelist)); }
#line 4608 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 203: /* loop: tREPEAT tWITH ID tEQ expr tDOWN tTO expr error '\n' stmtlist tENDREPEAT '\n'  */
#line 665 "engines/director/lingo/lingo-gr.y"
                                                                                                   {
		TRIM_GARBAGE((yyval.node), new RepeatWithToNode((yyvsp[-10].s), (yyvsp[-8].node), true, (yyvsp[-5].node), (yyvsp[-2].nodelist))); }
#line 4615 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 204: /* loop: tREPEAT tWITH ID tIN expr '\n' stmtlist tENDREPEAT '\n'  */
#line 667 "engines/director/lingo/lingo-gr.y"
                                                                  {
		(yyval.node) = new RepeatWithInNode((yyvsp[-6].s), (yyvsp[-4].node), (yyvsp[-2].nodelist)); }
#line 4622 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 205: /* loop: tREPEAT tWITH ID tIN expr error '\n' stmtlist tENDREPEAT '\n'  */
#line 669 "engines/director/lingo/lingo-gr.y"
                                                                        {
		TRIM_GARBAGE((yyval.node), new RepeatWithInNode((yyvsp[-7].s), (yyvsp[-5].node), (yyvsp[-2].nodelist))); }
#line 4629 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 206: /* tell: tTELL expr tTO stmtoneliner  */
#line 673 "engines/director/lingo/lingo-gr.y"
                                                                {
		NodeList *stmtlist = new NodeList;
		stmtlist->push_back((yyvsp[0].node));
		(yyval.node) = new TellNode((yyvsp[-2].node), stmtlist); }
#line 4638 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 207: /* tell: tTELL expr '\n' stmtlist tENDTELL '\n'  */
#line 677 "engines/director/lingo/lingo-gr.y"
                                                        {
		(yyval.node) = new TellNode((yyvsp[-4].node), (yyvsp[-2].nodelist)); }
#line 4645 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 208: /* tell: tTELL expr error '\n' stmtlist tENDTELL '\n'  */
#line 679 "engines/director/lingo/lingo-gr.y"
                                                        {
		TRIM_GARBAGE((yyval.node), new TellNode((yyvsp[-5].node), (yyvsp[-2].nodelist))); }
#line 4652 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 209: /* when: tWHEN '\n'  */
#line 683 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new WhenNode((yyvsp[-1].w).eventName, (yyvsp[-1].w).stmt); }
#line 4658 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 210: /* stmtlist: %empty  */
#line 685 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.nodelist) = new NodeList; }
#line 4664 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 212: /* nonemptystmtlist: stmtlistline  */
#line 690 "engines/director/lingo/lingo-gr.y"
                                                                {
		NodeList *list = new NodeList;
		if ((yyvsp[0].node)) {
			list->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = list; }
#line 4675 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 213: /* nonemptystmtlist: nonemptystmtlist stmtlistline  */
#line 696 "engines/director/lingo/lingo-gr.y"
                                                        {
		if ((yyvsp[0].node)) {
			(yyvsp[-1].nodelist)->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = (yyvsp[-1].nodelist); }
#line 4685 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 214: /* stmtlistline: '\n'  */
#line 703 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = nullptr; }
#line 4691 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 216: /* stmtlist_insideif: %empty  */
#line 707 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.nodelist) = new NodeList; }
#line 4697 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 218: /* nonemptystmtlist_insideif: stmtlistline_insideif  */
#line 712 "engines/director/lingo/lingo-gr.y"
                                                {
		NodeList *list = new NodeList;
		if ((yyvsp[0].node)) {
			list->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = list; }
#line 4708 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 219: /* nonemptystmtlist_insideif: nonemptystmtlist_insideif stmtlistline_insideif  */
#line 718 "engines/director/lingo/lingo-gr.y"
                                                                        {
		if ((yyvsp[0].node)) {
			(yyvsp[-1].nodelist)->push_back((yyvsp[0].node));
		}
		(yyval.nodelist) = (yyvsp[-1].nodelist); }
#line 4718 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 220: /* stmtlistline_insideif: '\n'  */
#line 725 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = nullptr; }
#line 4724 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 222: /* simpleexpr_nounarymath: tINT  */
#line 732 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new IntNode((yyvsp[0].i)); }
#line 4730 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 223: /* simpleexpr_nounarymath: tFLOAT  */
#line 733 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new FloatNode((yyvsp[0].f)); }
#line 4736 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 224: /* simpleexpr_nounarymath: tSYMBOL  */
#line 734 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new SymbolNode((yyvsp[0].s)); }
#line 4742 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 225: /* simpleexpr_nounarymath: tSTRING  */
#line 735 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new StringNode((yyvsp[0].s)); }
#line 4748 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 226: /* simpleexpr_nounarymath: tNOT simpleexpr  */
#line 736 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new UnaryOpNode(LC::c_not, (yyvsp[0].node)); }
#line 4754 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 229: /* simpleexpr_nounarymath: ID '(' var expr_nounarymath trailingcomma ')'  */
#line 739 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `obj(method arg)`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back((yyvsp[-2].node));
		(yyval.node) = new FuncNode((yyvsp[-5].s), args); }
#line 4765 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 230: /* simpleexpr_nounarymath: ID '(' var expr_nounarymath ',' nonemptyexprlist trailingcomma ')'  */
#line 745 "engines/director/lingo/lingo-gr.y"
                                                                                                {
		// This matches `obj(method arg, ...)`
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-4].node));
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-5].node));
		(yyval.node) = new FuncNode((yyvsp[-7].s), (yyvsp[-2].nodelist)); }
#line 4775 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 231: /* simpleexpr_nounarymath: '(' expr ')'  */
#line 750 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = (yyvsp[-1].node); }
#line 4781 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 237: /* call: ID '(' ')'  */
#line 758 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new FuncNode((yyvsp[-2].s), new NodeList); }
#line 4787 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 238: /* call: ID '(' nonemptyexprlist trailingcomma ')'  */
#line 759 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new FuncNode((yyvsp[-4].s), (yyvsp[-2].nodelist)); }
#line 4793 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 239: /* dotted: dotobj tDOTID  */
#line 763 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new DotNode((yyvsp[-1].node), (yyvsp[0].s), nullptr); }
#line 4799 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 240: /* dotted: dotobj tDOTID '(' ')'  */
#line 764 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new DotNode((yyvsp[-3].node), (yyvsp[-2].s), new NodeList); }
#line 4805 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 241: /* dotted: dotobj tDOTID '(' nonemptyexprlist trailingcomma ')'  */
#line 765 "engines/director/lingo/lingo-gr.y"
                                                                        { (yyval.node) = new DotNode((yyvsp[-5].node), (yyvsp[-4].s), (yyvsp[-2].nodelist)); }
#line 4811 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 244: /* dotobj: tSPRITE '(' expr ')'  */
#line 770 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new FuncNode(new Common::String("sprite"), singleArg((yyvsp[-1].node))); }
#line 4817 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 245: /* dotobj: tMEMBER '(' expr ')'  */
#line 771 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new FuncNode(new Common::String("member"), singleArg((yyvsp[-1].node))); }
#line 4823 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 246: /* dotobj: tMEMBER '(' expr ',' nonemptyexprlist trailingcomma ')'  */
#line 772 "engines/director/lingo/lingo-gr.y"
                                                                        {
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-4].node));
		(yyval.node) = new FuncNode(new Common::String("member"), (yyvsp[-2].nodelist)); }
#line 4831 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 247: /* dotobj: tCASTLIB '(' expr ')'  */
#line 775 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new FuncNode(new Common::String("castLib"), singleArg((yyvsp[-1].node))); }
#line 4837 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 248: /* dotobj: tSCRIPT '(' expr ')'  */
#line 776 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new FuncNode(new Common::String("script"), singleArg((yyvsp[-1].node))); }
#line 4843 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 249: /* dotobj: tWINDOW '(' expr ')'  */
#line 777 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new FuncNode(new Common::String("window"), singleArg((yyvsp[-1].node))); }
#line 4849 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 250: /* dotobj: tFIELD '(' expr ')'  */
#line 778 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new FuncNode(new Common::String("field"), singleArg((yyvsp[-1].node))); }
#line 4855 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 251: /* stmtdotobj: CMDID '(' ')'  */
#line 782 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new FuncNode((yyvsp[-2].s), new NodeList); }
#line 4861 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 252: /* stmtdotobj: CMDID '(' expr ')'  */
#line 783 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new FuncNode((yyvsp[-3].s), singleArg((yyvsp[-1].node))); }
#line 4867 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 253: /* stmtdotobj: CMDID '(' expr ',' nonemptyexprlist trailingcomma ')'  */
#line 784 "engines/director/lingo/lingo-gr.y"
                                                                        {
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-4].node));
		(yyval.node) = new FuncNode((yyvsp[-6].s), (yyvsp[-2].nodelist)); }
#line 4875 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 254: /* stmtdotobj: stmtdotobj tDOTID '(' ')'  */
#line 787 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new DotNode((yyvsp[-3].node), (yyvsp[-2].s), new NodeList); }
#line 4881 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 255: /* stmtdotobj: stmtdotobj tDOTID '(' nonemptyexprlist trailingcomma ')'  */
#line 788 "engines/director/lingo/lingo-gr.y"
                                                                                { (yyval.node) = new DotNode((yyvsp[-5].node), (yyvsp[-4].s), (yyvsp[-2].nodelist)); }
#line 4887 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 256: /* var: ID  */
#line 791 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new VarNode((yyvsp[0].s)); }
#line 4893 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 261: /* varorthe: dotobj tDOTID  */
#line 799 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new DotNode((yyvsp[-1].node), (yyvsp[0].s), nullptr); }
#line 4899 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 262: /* chunk: tFIELD refargs  */
#line 802 "engines/director/lingo/lingo-gr.y"
                                { (yyval.node) = new FuncNode(new Common::String("field"), (yyvsp[0].nodelist)); }
#line 4905 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 263: /* chunk: tCAST simpleexpr tOF tCASTLIB simpleexpr  */
#line 803 "engines/director/lingo/lingo-gr.y"
                                                         {
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back((yyvsp[0].node));
		(yyval.node) = new FuncNode(new Common::String("cast"), args);	}
#line 4915 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 264: /* chunk: tCAST refargs  */
#line 808 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new FuncNode(new Common::String("cast"), (yyvsp[0].nodelist)); }
#line 4921 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 265: /* chunk: tMEMBER simpleexpr tOF tCASTLIB simpleexpr  */
#line 809 "engines/director/lingo/lingo-gr.y"
                                                           {
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-3].node));
		args->push_back((yyvsp[0].node));
		(yyval.node) = new FuncNode(new Common::String("member"), args);	}
#line 4931 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 266: /* chunk: tMEMBER refargs  */
#line 814 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new FuncNode(new Common::String("member"), (yyvsp[0].nodelist)); }
#line 4937 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 267: /* chunk: tCASTLIB refargs  */
#line 815 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new FuncNode(new Common::String("castLib"), (yyvsp[0].nodelist)); }
#line 4943 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 268: /* chunk: tCHAR expr tOF simpleexpr  */
#line 816 "engines/director/lingo/lingo-gr.y"
                                                {
		(yyval.node) = new ChunkExprNode(kChunkChar, (yyvsp[-2].node), nullptr, (yyvsp[0].node)); }
#line 4950 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 269: /* chunk: tCHAR expr tTO expr tOF simpleexpr  */
#line 818 "engines/director/lingo/lingo-gr.y"
                                                                {
		(yyval.node) = new ChunkExprNode(kChunkChar, (yyvsp[-4].node), (yyvsp[-2].node), (yyvsp[0].node)); }
#line 4957 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 270: /* chunk: tWORD expr tOF simpleexpr  */
#line 820 "engines/director/lingo/lingo-gr.y"
                                                {
		(yyval.node) = new ChunkExprNode(kChunkWord, (yyvsp[-2].node), nullptr, (yyvsp[0].node)); }
#line 4964 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 271: /* chunk: tWORD expr tTO expr tOF simpleexpr  */
#line 822 "engines/director/lingo/lingo-gr.y"
                                                                {
		(yyval.node) = new ChunkExprNode(kChunkWord, (yyvsp[-4].node), (yyvsp[-2].node), (yyvsp[0].node)); }
#line 4971 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 272: /* chunk: tITEM expr tOF simpleexpr  */
#line 824 "engines/director/lingo/lingo-gr.y"
                                                {
		(yyval.node) = new ChunkExprNode(kChunkItem, (yyvsp[-2].node), nullptr, (yyvsp[0].node)); }
#line 4978 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 273: /* chunk: tITEM expr tTO expr tOF simpleexpr  */
#line 826 "engines/director/lingo/lingo-gr.y"
                                                                {
		(yyval.node) = new ChunkExprNode(kChunkItem, (yyvsp[-4].node), (yyvsp[-2].node), (yyvsp[0].node)); }
#line 4985 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 274: /* chunk: tLINE expr tOF simpleexpr  */
#line 828 "engines/director/lingo/lingo-gr.y"
                                                {
		(yyval.node) = new ChunkExprNode(kChunkLine, (yyvsp[-2].node), nullptr, (yyvsp[0].node)); }
#line 4992 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 275: /* chunk: tLINE expr tTO expr tOF simpleexpr  */
#line 830 "engines/director/lingo/lingo-gr.y"
                                                                {
		(yyval.node) = new ChunkExprNode(kChunkLine, (yyvsp[-4].node), (yyvsp[-2].node), (yyvsp[0].node)); }
#line 4999 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 276: /* chunk: tTHE tLAST chunktype inof simpleexpr  */
#line 832 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new TheLastNode((yyvsp[-2].chunktype), (yyvsp[0].node)); }
#line 5005 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 277: /* chunktype: tCHAR  */
#line 835 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.chunktype) = kChunkChar; }
#line 5011 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 278: /* chunktype: tWORD  */
#line 836 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.chunktype) = kChunkWord; }
#line 5017 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 279: /* chunktype: tITEM  */
#line 837 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.chunktype) = kChunkItem; }
#line 5023 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 280: /* chunktype: tLINE  */
#line 838 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.chunktype) = kChunkLine; }
#line 5029 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 281: /* object: tSCRIPT refargs  */
#line 841 "engines/director/lingo/lingo-gr.y"
                                { (yyval.node) = new FuncNode(new Common::String("script"), (yyvsp[0].nodelist)); }
#line 5035 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 282: /* object: tWINDOW refargs  */
#line 842 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new FuncNode(new Common::String("window"), (yyvsp[0].nodelist)); }
#line 5041 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 284: /* refargs: simpleexpr  */
#line 846 "engines/director/lingo/lingo-gr.y"
                                                                                {
		// This matches `ref arg` and `ref(arg)`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[0].node));
		(yyval.nodelist) = args; }
#line 5051 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 285: /* refargs: '(' ')'  */
#line 851 "engines/director/lingo/lingo-gr.y"
                                                                                        {
		// This matches `ref()`
		(yyval.nodelist) = new NodeList; }
#line 5059 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 286: /* refargs: '(' expr ',' ')'  */
#line 854 "engines/director/lingo/lingo-gr.y"
                           {
		// This matches `ref(arg,)`
		NodeList *args = new NodeList;
		args->push_back((yyvsp[-2].node));
		(yyval.nodelist) = args; }
#line 5069 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 287: /* refargs: '(' expr ',' nonemptyexprlist trailingcomma ')'  */
#line 859 "engines/director/lingo/lingo-gr.y"
                                                                {
		// This matches `ref(arg, ...)`
		(yyvsp[-2].nodelist)->insert_at(0, (yyvsp[-4].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 5078 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 288: /* the: tTHE ID  */
#line 865 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheNode((yyvsp[0].s)); }
#line 5084 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 289: /* the: tTHE ID tOF theobj  */
#line 866 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheOfNode((yyvsp[-2].s), (yyvsp[0].node)); }
#line 5090 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 290: /* the: tTHE tNUMBER tOF theobj  */
#line 867 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheOfNode(new Common::String("number"), (yyvsp[0].node)); }
#line 5096 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 295: /* theobj: tMENUITEM simpleexpr tOF tMENU simpleexpr  */
#line 874 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new MenuItemNode((yyvsp[-3].node), (yyvsp[0].node)); }
#line 5102 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 296: /* theobj: tSOUND simpleexpr  */
#line 875 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SoundNode((yyvsp[0].node)); }
#line 5108 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 297: /* theobj: tSPRITE simpleexpr  */
#line 876 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SpriteNode((yyvsp[0].node)); }
#line 5114 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 298: /* menu: tMENU simpleexpr  */
#line 879 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new MenuNode((yyvsp[0].node)); }
#line 5120 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 299: /* thedatetime: tTHE tABBREVIATED tDATE  */
#line 881 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new TheDateTimeNode(kTheAbbr, kTheDate); }
#line 5126 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 300: /* thedatetime: tTHE tABBREVIATED tTIME  */
#line 882 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheDateTimeNode(kTheAbbr, kTheTime); }
#line 5132 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 301: /* thedatetime: tTHE tABBREV tDATE  */
#line 883 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheDateTimeNode(kTheAbbr, kTheDate); }
#line 5138 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 302: /* thedatetime: tTHE tABBREV tTIME  */
#line 884 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheDateTimeNode(kTheAbbr, kTheTime); }
#line 5144 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 303: /* thedatetime: tTHE tABBR tDATE  */
#line 885 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheDateTimeNode(kTheAbbr, kTheDate); }
#line 5150 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 304: /* thedatetime: tTHE tABBR tTIME  */
#line 886 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheDateTimeNode(kTheAbbr, kTheTime); }
#line 5156 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 305: /* thedatetime: tTHE tLONG tDATE  */
#line 887 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheDateTimeNode(kTheLong, kTheDate); }
#line 5162 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 306: /* thedatetime: tTHE tLONG tTIME  */
#line 888 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheDateTimeNode(kTheLong, kTheTime); }
#line 5168 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 307: /* thedatetime: tTHE tSHORT tDATE  */
#line 889 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheDateTimeNode(kTheShort, kTheDate); }
#line 5174 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 308: /* thedatetime: tTHE tSHORT tTIME  */
#line 890 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheDateTimeNode(kTheShort, kTheTime); }
#line 5180 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 309: /* thenumberof: tTHE tNUMBER tOF tCHARS inof simpleexpr  */
#line 894 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfChars, (yyvsp[0].node)); }
#line 5186 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 310: /* thenumberof: tTHE tNUMBER tOF tWORDS inof simpleexpr  */
#line 895 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfWords, (yyvsp[0].node)); }
#line 5192 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 311: /* thenumberof: tTHE tNUMBER tOF tITEMS inof simpleexpr  */
#line 896 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfItems, (yyvsp[0].node)); }
#line 5198 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 312: /* thenumberof: tTHE tNUMBER tOF tLINES inof simpleexpr  */
#line 897 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfLines, (yyvsp[0].node)); }
#line 5204 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 313: /* thenumberof: tTHE tNUMBER tOF tMENUITEMS inof menu  */
#line 898 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfMenuItems, (yyvsp[0].node)); }
#line 5210 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 314: /* thenumberof: tTHE tNUMBER tOF tMENUS  */
#line 899 "engines/director/lingo/lingo-gr.y"
                                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfMenus, nullptr); }
#line 5216 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 315: /* thenumberof: tTHE tNUMBER tOF tXTRAS  */
#line 900 "engines/director/lingo/lingo-gr.y"
                                                                        { (yyval.node) = new TheNumberOfNode(kNumberOfXtras, nullptr); }
#line 5222 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 316: /* thenumberof: tTHE tNUMBER tOF tCASTLIBS  */
#line 901 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new TheNumberOfNode(kNumberOfCastlibs, nullptr); }
#line 5228 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 319: /* writablethe: tTHE ID  */
#line 906 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new TheNode((yyvsp[0].s)); }
#line 5234 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 320: /* writablethe: tTHE ID tOF writabletheobj  */
#line 907 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new TheOfNode((yyvsp[-2].s), (yyvsp[0].node)); }
#line 5240 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 322: /* writabletheobj: tMENU expr_noeq  */
#line 911 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new MenuNode((yyvsp[0].node)); }
#line 5246 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 323: /* writabletheobj: tMENUITEM expr_noeq tOF tMENU expr_noeq  */
#line 912 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new MenuItemNode((yyvsp[-3].node), (yyvsp[0].node)); }
#line 5252 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 324: /* writabletheobj: tSOUND expr_noeq  */
#line 913 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SoundNode((yyvsp[0].node)); }
#line 5258 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 325: /* writabletheobj: tSPRITE expr_noeq  */
#line 914 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new SpriteNode((yyvsp[0].node)); }
#line 5264 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 326: /* list: '[' exprlist ']'  */
#line 917 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new ListNode((yyvsp[-1].nodelist)); }
#line 5270 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 327: /* list: '[' ':' ']'  */
#line 918 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PropListNode(new NodeList); }
#line 5276 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 328: /* list: '[' proplist ']'  */
#line 919 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PropListNode((yyvsp[-1].nodelist)); }
#line 5282 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 329: /* proplist: proppair  */
#line 925 "engines/director/lingo/lingo-gr.y"
                                                        {
		NodeList *list = new NodeList;
		list->push_back((yyvsp[0].node));
		(yyval.nodelist) = list; }
#line 5291 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 330: /* proplist: proplist ',' proppair  */
#line 929 "engines/director/lingo/lingo-gr.y"
                                                {
		(yyvsp[-2].nodelist)->push_back((yyvsp[0].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 5299 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 331: /* proplist: proplist ',' expr  */
#line 932 "engines/director/lingo/lingo-gr.y"
                                        {
		(yyvsp[-2].nodelist)->push_back((yyvsp[0].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 5307 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 332: /* proppair: tSYMBOL ':' expr  */
#line 937 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new PropPairNode(new SymbolNode((yyvsp[-2].s)), (yyvsp[0].node)); }
#line 5313 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 333: /* proppair: ID ':' expr  */
#line 938 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PropPairNode(new SymbolNode((yyvsp[-2].s)), (yyvsp[0].node)); }
#line 5319 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 334: /* proppair: tSTRING ':' expr  */
#line 939 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new PropPairNode(new StringNode((yyvsp[-2].s)), (yyvsp[0].node)); }
#line 5325 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 335: /* proppair: tINT ':' expr  */
#line 940 "engines/director/lingo/lingo-gr.y"
                                    { (yyval.node) = new PropPairNode(new IntNode((yyvsp[-2].i)), (yyvsp[0].node)); }
#line 5331 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 336: /* proppair: tFLOAT ':' expr  */
#line 941 "engines/director/lingo/lingo-gr.y"
                                    { (yyval.node) = new PropPairNode(new FloatNode((yyvsp[-2].f)), (yyvsp[0].node)); }
#line 5337 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 337: /* unarymath: '+' simpleexpr  */
#line 944 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = (yyvsp[0].node); }
#line 5343 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 338: /* unarymath: '-' simpleexpr  */
#line 945 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.node) = new UnaryOpNode(LC::c_negate, (yyvsp[0].node)); }
#line 5349 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 343: /* expr: expr '+' expr  */
#line 955 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_add, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5355 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 344: /* expr: expr '-' expr  */
#line 956 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_sub, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5361 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 345: /* expr: expr '*' expr  */
#line 957 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_mul, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5367 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 346: /* expr: expr '/' expr  */
#line 958 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_div, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5373 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 347: /* expr: expr tMOD expr  */
#line 959 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_mod, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5379 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 348: /* expr: expr '>' expr  */
#line 960 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_gt, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5385 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 349: /* expr: expr '<' expr  */
#line 961 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_lt, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5391 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 350: /* expr: expr tEQ expr  */
#line 962 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_eq, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5397 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 351: /* expr: expr tNEQ expr  */
#line 963 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_neq, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5403 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 352: /* expr: expr tGE expr  */
#line 964 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_ge, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5409 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 353: /* expr: expr tLE expr  */
#line 965 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_le, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5415 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 354: /* expr: expr tAND expr  */
#line 966 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_and, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5421 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 355: /* expr: expr tOR expr  */
#line 967 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_or, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5427 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 356: /* expr: expr '&' expr  */
#line 968 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_ampersand, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5433 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 357: /* expr: expr tCONCAT expr  */
#line 969 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_concat, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5439 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 358: /* expr: expr tCONTAINS expr  */
#line 970 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_contains, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5445 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 359: /* expr: expr tSTARTS expr  */
#line 971 "engines/director/lingo/lingo-gr.y"
                                        { (yyval.node) = new BinaryOpNode(LC::c_starts, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5451 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 362: /* expr_nounarymath: expr_nounarymath '+' expr  */
#line 980 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_add, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5457 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 363: /* expr_nounarymath: expr_nounarymath '-' expr  */
#line 981 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_sub, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5463 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 364: /* expr_nounarymath: expr_nounarymath '*' expr  */
#line 982 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_mul, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5469 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 365: /* expr_nounarymath: expr_nounarymath '/' expr  */
#line 983 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_div, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5475 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 366: /* expr_nounarymath: expr_nounarymath tMOD expr  */
#line 984 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_mod, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5481 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 367: /* expr_nounarymath: expr_nounarymath '>' expr  */
#line 985 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_gt, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5487 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 368: /* expr_nounarymath: expr_nounarymath '<' expr  */
#line 986 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_lt, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5493 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 369: /* expr_nounarymath: expr_nounarymath tEQ expr  */
#line 987 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_eq, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5499 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 370: /* expr_nounarymath: expr_nounarymath tNEQ expr  */
#line 988 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_neq, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5505 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 371: /* expr_nounarymath: expr_nounarymath tGE expr  */
#line 989 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_ge, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5511 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 372: /* expr_nounarymath: expr_nounarymath tLE expr  */
#line 990 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_le, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5517 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 373: /* expr_nounarymath: expr_nounarymath tAND expr  */
#line 991 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_and, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5523 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 374: /* expr_nounarymath: expr_nounarymath tOR expr  */
#line 992 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_or, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5529 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 375: /* expr_nounarymath: expr_nounarymath '&' expr  */
#line 993 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_ampersand, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5535 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 376: /* expr_nounarymath: expr_nounarymath tCONCAT expr  */
#line 994 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new BinaryOpNode(LC::c_concat, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5541 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 377: /* expr_nounarymath: expr_nounarymath tCONTAINS expr  */
#line 995 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new BinaryOpNode(LC::c_contains, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5547 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 378: /* expr_nounarymath: expr_nounarymath tSTARTS expr  */
#line 996 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new BinaryOpNode(LC::c_starts, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5553 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 381: /* expr_noeq: expr_noeq '+' expr_noeq  */
#line 1001 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_add, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5559 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 382: /* expr_noeq: expr_noeq '-' expr_noeq  */
#line 1002 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_sub, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5565 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 383: /* expr_noeq: expr_noeq '*' expr_noeq  */
#line 1003 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_mul, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5571 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 384: /* expr_noeq: expr_noeq '/' expr_noeq  */
#line 1004 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_div, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5577 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 385: /* expr_noeq: expr_noeq tMOD expr_noeq  */
#line 1005 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_mod, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5583 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 386: /* expr_noeq: expr_noeq '>' expr_noeq  */
#line 1006 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_gt, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5589 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 387: /* expr_noeq: expr_noeq '<' expr_noeq  */
#line 1007 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_lt, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5595 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 388: /* expr_noeq: expr_noeq tNEQ expr_noeq  */
#line 1008 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_neq, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5601 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 389: /* expr_noeq: expr_noeq tGE expr_noeq  */
#line 1009 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_ge, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5607 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 390: /* expr_noeq: expr_noeq tLE expr_noeq  */
#line 1010 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_le, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5613 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 391: /* expr_noeq: expr_noeq tAND expr_noeq  */
#line 1011 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_and, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5619 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 392: /* expr_noeq: expr_noeq tOR expr_noeq  */
#line 1012 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_or, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5625 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 393: /* expr_noeq: expr_noeq '&' expr_noeq  */
#line 1013 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_ampersand, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5631 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 394: /* expr_noeq: expr_noeq tCONCAT expr_noeq  */
#line 1014 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_concat, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5637 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 395: /* expr_noeq: expr_noeq tCONTAINS expr_noeq  */
#line 1015 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new BinaryOpNode(LC::c_contains, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5643 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 396: /* expr_noeq: expr_noeq tSTARTS expr_noeq  */
#line 1016 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new BinaryOpNode(LC::c_starts, (yyvsp[-2].node), (yyvsp[0].node)); }
#line 5649 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 397: /* sprite: tSPRITE expr tINTERSECTS simpleexpr  */
#line 1019 "engines/director/lingo/lingo-gr.y"
                                                { (yyval.node) = new IntersectsNode((yyvsp[-2].node), (yyvsp[0].node)); }
#line 5655 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 398: /* sprite: tSPRITE expr tWITHIN simpleexpr  */
#line 1020 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new WithinNode((yyvsp[-2].node), (yyvsp[0].node)); }
#line 5661 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 399: /* spriteref: tSPRITE simpleexpr  */
#line 1025 "engines/director/lingo/lingo-gr.y"
                                                        { (yyval.node) = new FuncNode(new Common::String("sprite"), singleArg((yyvsp[0].node))); }
#line 5667 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 400: /* exprlist: %empty  */
#line 1028 "engines/director/lingo/lingo-gr.y"
                                                                { (yyval.nodelist) = new NodeList; }
#line 5673 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 402: /* nonemptyexprlist: expr  */
#line 1032 "engines/director/lingo/lingo-gr.y"
                                                        {
		NodeList *list = new NodeList;
		list->push_back((yyvsp[0].node));
		(yyval.nodelist) = list; }
#line 5682 "engines/director/lingo/lingo-gr.cpp"
    break;

  case 403: /* nonemptyexprlist: nonemptyexprlist ',' expr  */
#line 1036 "engines/director/lingo/lingo-gr.y"
                                                {
		(yyvsp[-2].nodelist)->push_back((yyvsp[0].node));
		(yyval.nodelist) = (yyvsp[-2].nodelist); }
#line 5690 "engines/director/lingo/lingo-gr.cpp"
    break;


#line 5694 "engines/director/lingo/lingo-gr.cpp"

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

#line 1041 "engines/director/lingo/lingo-gr.y"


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
