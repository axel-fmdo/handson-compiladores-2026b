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
#line 1 "parser.y"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int yylex(void);
void yyerror(const char *mensaje);

extern FILE *yyin;
extern int yylineno;
int errores_lexicos = 0;

#define MAX_SIMBOLOS 256

/* Tipos semanticos: 0 = invalido, 1 = int, 2 = double.
   ambito: 0 = global, >= 1 = identificador unico de ambito local por funcion.
   firma: secuencia de tipos de parametros, por ejemplo "id" -> (int, double). */
typedef struct {
    char nombre[64];
    char firma[64];
    int tipo;
    int ambito;
    int es_funcion;
    int es_constante;
    int es_macro;
    int linea;
} Simbolo;

/* Estado global de la tabla de simbolos, contexto de condicion y contadores de errores */
static Simbolo tabla[MAX_SIMBOLOS];
static int total_simbolos = 0, ambito_actual = 0, contador_ambitos = 0, funcion_actual = -1;
static int errores_sintacticos = 0, errores_semanticos = 0;
static const char *estructura_condicion_actual = NULL;

/* Reporta un error semantico y acumula el contador */
static void registrar_error_semantico(int linea, const char *mensaje) {
    fprintf(stderr, "Error semántico en línea %d: %s\n", linea, mensaje);
    errores_semanticos++;
}

/* Busca un simbolo de atras hacia adelante; si 'solo_visible' es verdadero,
   respeta la visibilidad entre ambito global (0) y ambito local actual */
static int buscar_simbolo_tabla(const char *nombre, int solo_visible) {
    for (int i = total_simbolos - 1; i >= 0; i--) {
        if (!strcmp(tabla[i].nombre, nombre) &&
            (!solo_visible || tabla[i].ambito == 0 || tabla[i].ambito == ambito_actual)) {
            return i;
        }
    }
    return -1;
}

/* Inserta un nuevo simbolo (variable, constante, macro o funcion) en la tabla */
static int insertar_simbolo_tabla(const char *nombre, int tipo, int es_funcion, int es_constante, int es_macro, int linea) {
    int anterior = buscar_simbolo_tabla(nombre, 0);
    if (anterior >= 0 && tabla[anterior].ambito == ambito_actual) {
        char buffer[256];
        if (es_macro) {
            snprintf(buffer, sizeof buffer, "macro '%s' ya definida.", nombre);
        } else {
            snprintf(buffer, sizeof buffer, "símbolo '%s' redeclarado en el mismo ámbito.", nombre);
        }
        registrar_error_semantico(linea, buffer);
        return anterior;
    }

    if (total_simbolos >= MAX_SIMBOLOS) {
        registrar_error_semantico(linea, "tabla de símbolos llena.");
        return -1;
    }

    Simbolo *s = &tabla[total_simbolos];
    memset(s, 0, sizeof *s);
    strncpy(s->nombre, nombre, sizeof s->nombre - 1);
    s->tipo = tipo;
    s->ambito = ambito_actual;
    s->es_funcion = es_funcion;
    s->es_constante = es_constante;
    s->es_macro = es_macro;
    s->linea = linea;
    return total_simbolos++;
}

/* Resuelve un identificador en expresiones y devuelve su tipo semantico */
static int obtener_tipo_identificador(const char *nombre, int linea) {
    int idx = buscar_simbolo_tabla(nombre, 1);
    if (idx < 0) {
        char buffer[256];
        if (estructura_condicion_actual != NULL) {
            snprintf(buffer, sizeof buffer,
                     "variable '%s' no declarada en condición '%s'.",
                     nombre, estructura_condicion_actual);
        } else {
            snprintf(buffer, sizeof buffer,
                     "identificador '%s' no declarado en ámbito visible.",
                     nombre);
        }
        registrar_error_semantico(linea, buffer);
        return 0;
    }
    return tabla[idx].tipo;
}

/* Valida la asignacion a una variable (rechaza constantes/macros y double -> int) */
static int validar_asignacion_variable(const char *nombre, int tipo_der, int linea) {
    int idx = buscar_simbolo_tabla(nombre, 1);
    if (idx < 0) {
        char buffer[256];
        snprintf(buffer, sizeof buffer, "variable '%s' no declarada.", nombre);
        registrar_error_semantico(linea, buffer);
        return 0;
    }
    if (tabla[idx].es_constante || tabla[idx].es_macro) {
        char buffer[256];
        snprintf(buffer, sizeof buffer, "no se puede asignar un valor a la constante '%s'.", nombre);
        registrar_error_semantico(linea, buffer);
        return 0;
    }
    if (tabla[idx].tipo == 1 && tipo_der == 2) {
        char buffer[256];
        snprintf(buffer, sizeof buffer, "asignación incompatible a '%s': double hacia int.", nombre);
        registrar_error_semantico(linea, buffer);
        return 0;
    }
    return tabla[idx].tipo;
}

/* Verifica existencia, numero de argumentos y compatibilidad de tipos al llamar una funcion */
static int validar_llamada_funcion(const char *nombre, const char *args, int linea) {
    int idx = buscar_simbolo_tabla(nombre, 1);
    if (idx < 0 || !tabla[idx].es_funcion) {
        char buffer[256];
        snprintf(buffer, sizeof buffer, "función '%s' no declarada.", nombre);
        registrar_error_semantico(linea, buffer);
        return 0;
    }

    size_t esperados = strlen(tabla[idx].firma);
    size_t recibidos = strlen(args);
    if (esperados != recibidos) {
        char buffer[256];
        snprintf(buffer, sizeof buffer,
                 "la función '%s' espera %zu argumento(s), pero recibió %zu.",
                 nombre, esperados, recibidos);
        registrar_error_semantico(linea, buffer);
        return 0;
    }

    for (size_t k = 0; k < recibidos; k++) {
        if (args[k] == 'd' && tabla[idx].firma[k] == 'i') {
            char buffer[256];
            snprintf(buffer, sizeof buffer,
                     "tipo incompatible en argumento %zu de '%s' (se esperaba 'int', se recibió 'double').",
                     k + 1, nombre);
            registrar_error_semantico(linea, buffer);
            return 0;
        }
    }
    return tabla[idx].tipo;
}

/* Comprueba que una funcion int no devuelva un valor double */
static void validar_tipo_retorno(int tipo_expr, int linea) {
    if (funcion_actual >= 0 && tabla[funcion_actual].tipo == 1 && tipo_expr == 2) {
        registrar_error_semantico(linea, "tipo incompatible: return double en función int.");
    }
}

/* Valida el tipo de la expresion condicional en estructuras de control */
static void validar_condicion_control(int tipo_cond, int linea, const char *estructura) {
    if (tipo_cond == 0) {
        /* Si el tipo es invalido (0), el error de identificador o expresion ya fue reportado */
        return;
    }
    if (tipo_cond != 1 && tipo_cond != 2) {
        char buffer[128];
        snprintf(buffer, sizeof buffer,
                 "la condición de '%s' debe ser de tipo numérico.",
                 estructura);
        registrar_error_semantico(linea, buffer);
    }
}

/* Imprime el contenido final de la tabla de simbolos */
static void imprimir_tabla_simbolos(void) {
    printf("\n--- Tabla de símbolos ---\n");
    printf("%-15s | %-12s | %-8s | %-10s | %-16s\n",
           "Nombre", "Clase", "Tipo", "Ambito", "Aridad/Constante");
    printf("----------------+--------------+----------+------------+------------------\n");

    for (int i = 0; i < total_simbolos; i++) {
        const char *clase = tabla[i].es_funcion ? "funcion" :
                            tabla[i].es_macro    ? "macro" :
                            tabla[i].es_constante ? "constante" : "variable";
        const char *tipo = tabla[i].tipo == 1 ? "int" :
                           tabla[i].tipo == 2 ? "double" : "-";
        const char *ambito = tabla[i].ambito == 0 ? "global" : "local";

        char extra[32];
        if (tabla[i].es_funcion) {
            snprintf(extra, sizeof extra, "%zu", strlen(tabla[i].firma));
        } else if (tabla[i].es_constante || tabla[i].es_macro) {
            snprintf(extra, sizeof extra, "constante");
        } else {
            snprintf(extra, sizeof extra, "-");
        }

        printf("%-15s | %-12s | %-8s | %-10s | %-16s\n",
               tabla[i].nombre, clase, tipo, ambito, extra);
    }
}

#line 284 "parser.tab.c"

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

#include "parser.tab.h"
/* Symbol kind.  */
enum yysymbol_kind_t
{
  YYSYMBOL_YYEMPTY = -2,
  YYSYMBOL_YYEOF = 0,                      /* "end of file"  */
  YYSYMBOL_YYerror = 1,                    /* error  */
  YYSYMBOL_YYUNDEF = 2,                    /* "invalid token"  */
  YYSYMBOL_INCLUDE = 3,                    /* INCLUDE  */
  YYSYMBOL_DEFINE = 4,                     /* DEFINE  */
  YYSYMBOL_CONST = 5,                      /* CONST  */
  YYSYMBOL_INT = 6,                        /* INT  */
  YYSYMBOL_DOUBLE = 7,                     /* DOUBLE  */
  YYSYMBOL_RETURN = 8,                     /* RETURN  */
  YYSYMBOL_MAIN = 9,                       /* MAIN  */
  YYSYMBOL_PRINTF = 10,                    /* PRINTF  */
  YYSYMBOL_TEXTO = 11,                     /* TEXTO  */
  YYSYMBOL_ENTERO = 12,                    /* ENTERO  */
  YYSYMBOL_DECIMAL = 13,                   /* DECIMAL  */
  YYSYMBOL_T_ERROR_LEX = 14,               /* T_ERROR_LEX  */
  YYSYMBOL_LIBRERIA = 15,                  /* LIBRERIA  */
  YYSYMBOL_IF = 16,                        /* IF  */
  YYSYMBOL_ELSE = 17,                      /* ELSE  */
  YYSYMBOL_WHILE = 18,                     /* WHILE  */
  YYSYMBOL_FOR = 19,                       /* FOR  */
  YYSYMBOL_EQ = 20,                        /* EQ  */
  YYSYMBOL_NE = 21,                        /* NE  */
  YYSYMBOL_LE = 22,                        /* LE  */
  YYSYMBOL_GE = 23,                        /* GE  */
  YYSYMBOL_AND = 24,                       /* AND  */
  YYSYMBOL_OR = 25,                        /* OR  */
  YYSYMBOL_NOT = 26,                       /* NOT  */
  YYSYMBOL_ID = 27,                        /* ID  */
  YYSYMBOL_28_ = 28,                       /* '<'  */
  YYSYMBOL_29_ = 29,                       /* '>'  */
  YYSYMBOL_30_ = 30,                       /* '+'  */
  YYSYMBOL_31_ = 31,                       /* '-'  */
  YYSYMBOL_32_ = 32,                       /* '*'  */
  YYSYMBOL_33_ = 33,                       /* '/'  */
  YYSYMBOL_34_ = 34,                       /* '%'  */
  YYSYMBOL_UMINUS = 35,                    /* UMINUS  */
  YYSYMBOL_LOWER_THAN_ELSE = 36,           /* LOWER_THAN_ELSE  */
  YYSYMBOL_37_ = 37,                       /* '='  */
  YYSYMBOL_38_ = 38,                       /* ';'  */
  YYSYMBOL_39_ = 39,                       /* '('  */
  YYSYMBOL_40_ = 40,                       /* ')'  */
  YYSYMBOL_41_ = 41,                       /* ','  */
  YYSYMBOL_42_ = 42,                       /* '{'  */
  YYSYMBOL_43_ = 43,                       /* '}'  */
  YYSYMBOL_YYACCEPT = 44,                  /* $accept  */
  YYSYMBOL_programa = 45,                  /* programa  */
  YYSYMBOL_encabezados = 46,               /* encabezados  */
  YYSYMBOL_encabezado = 47,                /* encabezado  */
  YYSYMBOL_definiciones_funciones = 48,    /* definiciones_funciones  */
  YYSYMBOL_funcion = 49,                   /* funcion  */
  YYSYMBOL_50_1 = 50,                      /* $@1  */
  YYSYMBOL_51_2 = 51,                      /* $@2  */
  YYSYMBOL_parametros_opt = 52,            /* parametros_opt  */
  YYSYMBOL_parametros = 53,                /* parametros  */
  YYSYMBOL_definicion_main = 54,           /* definicion_main  */
  YYSYMBOL_55_3 = 55,                      /* $@3  */
  YYSYMBOL_bloque = 56,                    /* bloque  */
  YYSYMBOL_sentencias = 57,                /* sentencias  */
  YYSYMBOL_inicio_cond_if = 58,            /* inicio_cond_if  */
  YYSYMBOL_inicio_cond_while = 59,         /* inicio_cond_while  */
  YYSYMBOL_inicio_cond_for = 60,           /* inicio_cond_for  */
  YYSYMBOL_condicion_if = 61,              /* condicion_if  */
  YYSYMBOL_condicion_while = 62,           /* condicion_while  */
  YYSYMBOL_condicion_for = 63,             /* condicion_for  */
  YYSYMBOL_sentencia = 64,                 /* sentencia  */
  YYSYMBOL_declaracion = 65,               /* declaracion  */
  YYSYMBOL_asignacion = 66,                /* asignacion  */
  YYSYMBOL_inicio_for = 67,                /* inicio_for  */
  YYSYMBOL_argumentos_printf = 68,         /* argumentos_printf  */
  YYSYMBOL_argumentos_opt = 69,            /* argumentos_opt  */
  YYSYMBOL_argumentos = 70,                /* argumentos  */
  YYSYMBOL_tipo = 71,                      /* tipo  */
  YYSYMBOL_literal = 72,                   /* literal  */
  YYSYMBOL_expresion = 73                  /* expresion  */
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
typedef yytype_uint8 yy_state_t;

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
         || (defined YYLTYPE_IS_TRIVIAL && YYLTYPE_IS_TRIVIAL \
             && defined YYSTYPE_IS_TRIVIAL && YYSTYPE_IS_TRIVIAL)))

/* A type that is properly aligned for any stack member.  */
union yyalloc
{
  yy_state_t yyss_alloc;
  YYSTYPE yyvs_alloc;
  YYLTYPE yyls_alloc;
};

/* The size of the maximum gap between one aligned stack and the next.  */
# define YYSTACK_GAP_MAXIMUM (YYSIZEOF (union yyalloc) - 1)

/* The size of an array large to enough to hold all stacks, each with
   N elements.  */
# define YYSTACK_BYTES(N) \
     ((N) * (YYSIZEOF (yy_state_t) + YYSIZEOF (YYSTYPE) \
             + YYSIZEOF (YYLTYPE)) \
      + 2 * YYSTACK_GAP_MAXIMUM)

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
#define YYFINAL  3
/* YYLAST -- Last index in YYTABLE.  */
#define YYLAST   248

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  44
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  30
/* YYNRULES -- Number of rules.  */
#define YYNRULES  74
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  149

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   284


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
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,    34,     2,     2,
      39,    40,    32,    30,    41,    31,     2,    33,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,    38,
      28,    37,    29,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,    42,     2,    43,     2,     2,     2,     2,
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
      25,    26,    27,    35,    36
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,   247,   247,   251,   253,   257,   258,   259,   260,   264,
     266,   270,   274,   270,   285,   286,   290,   295,   306,   306,
     317,   318,   322,   325,   327,   328,   336,   340,   344,   349,
     357,   365,   373,   374,   375,   376,   377,   378,   379,   380,
     384,   385,   394,   397,   399,   400,   404,   406,   410,   411,
     415,   419,   429,   430,   434,   435,   439,   440,   441,   442,
     443,   444,   445,   446,   447,   448,   449,   450,   451,   452,
     453,   454,   455,   456,   457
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
  "end of file", "error", "invalid token", "INCLUDE", "DEFINE", "CONST",
  "INT", "DOUBLE", "RETURN", "MAIN", "PRINTF", "TEXTO", "ENTERO",
  "DECIMAL", "T_ERROR_LEX", "LIBRERIA", "IF", "ELSE", "WHILE", "FOR", "EQ",
  "NE", "LE", "GE", "AND", "OR", "NOT", "ID", "'<'", "'>'", "'+'", "'-'",
  "'*'", "'/'", "'%'", "UMINUS", "LOWER_THAN_ELSE", "'='", "';'", "'('",
  "')'", "','", "'{'", "'}'", "$accept", "programa", "encabezados",
  "encabezado", "definiciones_funciones", "funcion", "$@1", "$@2",
  "parametros_opt", "parametros", "definicion_main", "$@3", "bloque",
  "sentencias", "inicio_cond_if", "inicio_cond_while", "inicio_cond_for",
  "condicion_if", "condicion_while", "condicion_for", "sentencia",
  "declaracion", "asignacion", "inicio_for", "argumentos_printf",
  "argumentos_opt", "argumentos", "tipo", "literal", "expresion", YY_NULLPTR
  };
  return yy_sname[yysymbol];
}
#endif

#define YYPACT_NINF (-73)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-10)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
     -73,     4,   241,   -73,   -31,     9,     8,     5,   -73,    15,
     -73,   -73,    20,   -73,   -73,    24,    55,   -73,   -73,    34,
     -73,   -73,   -73,    26,    30,    33,    20,    25,   -73,    35,
     -73,     5,   -73,    36,    42,    43,    48,   -73,   -73,   -73,
       5,   -73,     7,    36,    49,    52,    54,    44,    47,    53,
      63,    50,   -73,   -73,    56,    65,    84,   -73,   -73,    74,
     -73,   -73,    54,    82,    54,    54,   -73,    76,   102,   -73,
      36,   -73,    36,     3,    54,   -73,   -73,    85,   -73,    54,
     -73,    95,    99,    54,    54,    54,    54,    54,    54,    54,
      54,    54,    54,    54,    54,    54,   108,   111,    54,   126,
      54,   -73,   -73,   -73,   115,   177,    54,   114,   122,   177,
     -73,   -73,   100,   100,   100,   100,   207,   192,   100,   100,
      23,    23,   -73,   -73,   -73,   -73,    54,   124,   116,    36,
     137,   -73,    36,   177,   -73,    54,   122,   117,   -73,   -73,
     -73,    54,   -73,   177,   -73,   158,   145,   133,   -73
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int8 yydefact[] =
{
       3,     0,     0,     1,     0,     0,     0,     0,     4,     0,
       8,     5,     0,    52,    53,     0,    52,    10,     2,     0,
      54,    55,     6,     0,     0,     0,     0,     0,    11,     0,
      18,    14,     7,     0,     0,    15,     0,    23,    19,    12,
       0,    16,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,    22,    24,     0,     0,     0,    13,    17,     0,
      39,    25,     0,    57,     0,     0,    56,     0,     0,    26,
       0,    27,     0,    43,     0,    32,    33,    40,    73,    48,
      74,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,    46,     0,    35,
       0,    37,    44,    45,     0,    42,     0,     0,    49,    50,
      59,    21,    65,    66,    69,    70,    71,    72,    67,    68,
      60,    61,    62,    63,    64,    20,     0,     0,     0,     0,
       0,    28,     0,    41,    58,     0,    47,     0,    29,    36,
      30,     0,    38,    51,    34,     0,     0,     0,    31
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
     -73,   -73,   -73,   -73,   -73,   -73,   -73,   -73,   -73,   -73,
     -73,   -73,   -41,   -73,   -73,   -73,   -73,   -73,   -73,   -73,
     129,   103,   -72,   -73,   -73,   -73,    58,    -4,    -6,   -46
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_uint8 yydefgoto[] =
{
       0,     1,     2,     8,     9,    17,    31,    43,    34,    35,
      18,    33,    38,    42,    98,   100,   141,    70,    72,   132,
      53,    54,    55,   104,   127,   107,   108,    56,    66,   109
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
      67,   103,    57,    15,     3,    19,    22,    10,    45,    13,
      14,    13,    14,    13,    14,    46,    78,    47,    80,    81,
      29,    16,    14,    48,    11,    49,    50,    36,   105,    99,
      51,   101,    20,    21,    51,    12,    44,   112,   113,   114,
     115,   116,   117,   118,   119,   120,   121,   122,   123,   124,
      52,    23,   128,    59,   130,    93,    94,    95,    13,    14,
     133,    25,    47,    26,    24,    30,    20,    21,    48,    27,
      49,    50,    28,    32,   147,    41,    58,    82,    37,    51,
      62,    63,    39,    68,    40,    64,    69,    74,   139,   143,
      60,   142,    71,    65,    75,   145,    83,    84,    85,    86,
      87,    88,    73,    76,    89,    90,    91,    92,    93,    94,
      95,    77,    60,    97,    96,    83,    84,    85,    86,    87,
      88,    79,   106,    89,    90,    91,    92,    93,    94,    95,
      91,    92,    93,    94,    95,   110,    83,    84,    85,    86,
      87,    88,   111,   129,    89,    90,    91,    92,    93,    94,
      95,   125,   126,   131,   134,   144,   138,    83,    84,    85,
      86,    87,    88,   135,   137,    89,    90,    91,    92,    93,
      94,    95,    51,   148,    61,     0,   102,   140,    83,    84,
      85,    86,    87,    88,   136,     0,    89,    90,    91,    92,
      93,    94,    95,     0,     0,     0,   146,    83,    84,    85,
      86,    87,    88,     0,     0,    89,    90,    91,    92,    93,
      94,    95,    83,    84,    85,    86,    87,     0,     0,     0,
      89,    90,    91,    92,    93,    94,    95,    83,    84,    85,
      86,     0,     0,     0,     0,    89,    90,    91,    92,    93,
      94,    95,     4,     0,     5,     6,     7,    -9,    -9
};

static const yytype_int16 yycheck[] =
{
      46,    73,    43,     7,     0,     9,    12,    38,     1,     6,
       7,     6,     7,     6,     7,     8,    62,    10,    64,    65,
      26,     6,     7,    16,    15,    18,    19,    31,    74,    70,
      27,    72,    12,    13,    27,    27,    40,    83,    84,    85,
      86,    87,    88,    89,    90,    91,    92,    93,    94,    95,
      43,    27,    98,     1,   100,    32,    33,    34,     6,     7,
     106,    27,    10,    37,     9,    40,    12,    13,    16,    39,
      18,    19,    39,    38,   146,    27,    27,     1,    42,    27,
      26,    27,    40,    39,    41,    31,    39,    37,   129,   135,
      38,   132,    39,    39,    38,   141,    20,    21,    22,    23,
      24,    25,    39,    38,    28,    29,    30,    31,    32,    33,
      34,    27,    38,    11,    38,    20,    21,    22,    23,    24,
      25,    39,    37,    28,    29,    30,    31,    32,    33,    34,
      30,    31,    32,    33,    34,    40,    20,    21,    22,    23,
      24,    25,    43,    17,    28,    29,    30,    31,    32,    33,
      34,    43,    41,    38,    40,    38,    40,    20,    21,    22,
      23,    24,    25,    41,    40,    28,    29,    30,    31,    32,
      33,    34,    27,    40,    45,    -1,    73,    40,    20,    21,
      22,    23,    24,    25,   126,    -1,    28,    29,    30,    31,
      32,    33,    34,    -1,    -1,    -1,    38,    20,    21,    22,
      23,    24,    25,    -1,    -1,    28,    29,    30,    31,    32,
      33,    34,    20,    21,    22,    23,    24,    -1,    -1,    -1,
      28,    29,    30,    31,    32,    33,    34,    20,    21,    22,
      23,    -1,    -1,    -1,    -1,    28,    29,    30,    31,    32,
      33,    34,     1,    -1,     3,     4,     5,     6,     7
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_int8 yystos[] =
{
       0,    45,    46,     0,     1,     3,     4,     5,    47,    48,
      38,    15,    27,     6,     7,    71,     6,    49,    54,    71,
      12,    13,    72,    27,     9,    27,    37,    39,    39,    72,
      40,    50,    38,    55,    52,    53,    71,    42,    56,    40,
      41,    27,    57,    51,    71,     1,     8,    10,    16,    18,
      19,    27,    43,    64,    65,    66,    71,    56,    27,     1,
      38,    64,    26,    27,    31,    39,    72,    73,    39,    39,
      61,    39,    62,    39,    37,    38,    38,    27,    73,    39,
      73,    73,     1,    20,    21,    22,    23,    24,    25,    28,
      29,    30,    31,    32,    33,    34,    38,    11,    58,    56,
      59,    56,    65,    66,    67,    73,    37,    69,    70,    73,
      40,    43,    73,    73,    73,    73,    73,    73,    73,    73,
      73,    73,    73,    73,    73,    43,    41,    68,    73,    17,
      73,    38,    63,    73,    40,    41,    70,    40,    40,    56,
      40,    60,    56,    73,    38,    73,    38,    66,    40
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr1[] =
{
       0,    44,    45,    46,    46,    47,    47,    47,    47,    48,
      48,    50,    51,    49,    52,    52,    53,    53,    55,    54,
      56,    56,    56,    57,    57,    57,    58,    59,    60,    61,
      62,    63,    64,    64,    64,    64,    64,    64,    64,    64,
      65,    65,    66,    67,    67,    67,    68,    68,    69,    69,
      70,    70,    71,    71,    72,    72,    73,    73,    73,    73,
      73,    73,    73,    73,    73,    73,    73,    73,    73,    73,
      73,    73,    73,    73,    73
};

/* YYR2[RULE-NUM] -- Number of symbols on the right-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr2[] =
{
       0,     2,     3,     0,     2,     2,     3,     6,     2,     0,
       2,     0,     0,     8,     0,     1,     2,     4,     0,     6,
       6,     6,     3,     0,     2,     3,     0,     0,     0,     4,
       4,     6,     2,     2,     6,     3,     5,     3,     5,     2,
       2,     4,     3,     0,     1,     1,     0,     2,     0,     1,
       1,     3,     1,     1,     1,     1,     1,     1,     4,     3,
       3,     3,     3,     3,     3,     3,     3,     3,     3,     3,
       3,     3,     3,     2,     2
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

/* YYLLOC_DEFAULT -- Set CURRENT to span from RHS[1] to RHS[N].
   If N is 0, then set CURRENT to the empty location which ends
   the previous symbol: RHS[0] (always defined).  */

#ifndef YYLLOC_DEFAULT
# define YYLLOC_DEFAULT(Current, Rhs, N)                                \
    do                                                                  \
      if (N)                                                            \
        {                                                               \
          (Current).first_line   = YYRHSLOC (Rhs, 1).first_line;        \
          (Current).first_column = YYRHSLOC (Rhs, 1).first_column;      \
          (Current).last_line    = YYRHSLOC (Rhs, N).last_line;         \
          (Current).last_column  = YYRHSLOC (Rhs, N).last_column;       \
        }                                                               \
      else                                                              \
        {                                                               \
          (Current).first_line   = (Current).last_line   =              \
            YYRHSLOC (Rhs, 0).last_line;                                \
          (Current).first_column = (Current).last_column =              \
            YYRHSLOC (Rhs, 0).last_column;                              \
        }                                                               \
    while (0)
#endif

#define YYRHSLOC(Rhs, K) ((Rhs)[K])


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


/* YYLOCATION_PRINT -- Print the location on the stream.
   This macro was not mandated originally: define only if we know
   we won't break user code: when these are the locations we know.  */

# ifndef YYLOCATION_PRINT

#  if defined YY_LOCATION_PRINT

   /* Temporary convenience wrapper in case some people defined the
      undocumented and private YY_LOCATION_PRINT macros.  */
#   define YYLOCATION_PRINT(File, Loc)  YY_LOCATION_PRINT(File, *(Loc))

#  elif defined YYLTYPE_IS_TRIVIAL && YYLTYPE_IS_TRIVIAL

/* Print *YYLOCP on YYO.  Private, do not rely on its existence. */

YY_ATTRIBUTE_UNUSED
static int
yy_location_print_ (FILE *yyo, YYLTYPE const * const yylocp)
{
  int res = 0;
  int end_col = 0 != yylocp->last_column ? yylocp->last_column - 1 : 0;
  if (0 <= yylocp->first_line)
    {
      res += YYFPRINTF (yyo, "%d", yylocp->first_line);
      if (0 <= yylocp->first_column)
        res += YYFPRINTF (yyo, ".%d", yylocp->first_column);
    }
  if (0 <= yylocp->last_line)
    {
      if (yylocp->first_line < yylocp->last_line)
        {
          res += YYFPRINTF (yyo, "-%d", yylocp->last_line);
          if (0 <= end_col)
            res += YYFPRINTF (yyo, ".%d", end_col);
        }
      else if (0 <= end_col && yylocp->first_column < end_col)
        res += YYFPRINTF (yyo, "-%d", end_col);
    }
  return res;
}

#   define YYLOCATION_PRINT  yy_location_print_

    /* Temporary convenience wrapper in case some people defined the
       undocumented and private YY_LOCATION_PRINT macros.  */
#   define YY_LOCATION_PRINT(File, Loc)  YYLOCATION_PRINT(File, &(Loc))

#  else

#   define YYLOCATION_PRINT(File, Loc) ((void) 0)
    /* Temporary convenience wrapper in case some people defined the
       undocumented and private YY_LOCATION_PRINT macros.  */
#   define YY_LOCATION_PRINT  YYLOCATION_PRINT

#  endif
# endif /* !defined YYLOCATION_PRINT */


# define YY_SYMBOL_PRINT(Title, Kind, Value, Location)                    \
do {                                                                      \
  if (yydebug)                                                            \
    {                                                                     \
      YYFPRINTF (stderr, "%s ", Title);                                   \
      yy_symbol_print (stderr,                                            \
                  Kind, Value, Location); \
      YYFPRINTF (stderr, "\n");                                           \
    }                                                                     \
} while (0)


/*-----------------------------------.
| Print this symbol's value on YYO.  |
`-----------------------------------*/

static void
yy_symbol_value_print (FILE *yyo,
                       yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep, YYLTYPE const * const yylocationp)
{
  FILE *yyoutput = yyo;
  YY_USE (yyoutput);
  YY_USE (yylocationp);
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
                 yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep, YYLTYPE const * const yylocationp)
{
  YYFPRINTF (yyo, "%s %s (",
             yykind < YYNTOKENS ? "token" : "nterm", yysymbol_name (yykind));

  YYLOCATION_PRINT (yyo, yylocationp);
  YYFPRINTF (yyo, ": ");
  yy_symbol_value_print (yyo, yykind, yyvaluep, yylocationp);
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
yy_reduce_print (yy_state_t *yyssp, YYSTYPE *yyvsp, YYLTYPE *yylsp,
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
                       &yyvsp[(yyi + 1) - (yynrhs)],
                       &(yylsp[(yyi + 1) - (yynrhs)]));
      YYFPRINTF (stderr, "\n");
    }
}

# define YY_REDUCE_PRINT(Rule)          \
do {                                    \
  if (yydebug)                          \
    yy_reduce_print (yyssp, yyvsp, yylsp, Rule); \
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
  YYLTYPE *yylloc;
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

/* The location of the lookahead of this context.  */
static YYLTYPE *
yypcontext_location (const yypcontext_t *yyctx) YY_ATTRIBUTE_UNUSED;

static YYLTYPE *
yypcontext_location (const yypcontext_t *yyctx)
{
  return yyctx->yylloc;
}

/* User defined function to report a syntax error.  */
static int
yyreport_syntax_error (const yypcontext_t *yyctx);

/*-----------------------------------------------.
| Release the memory associated to this symbol.  |
`-----------------------------------------------*/

static void
yydestruct (const char *yymsg,
            yysymbol_kind_t yykind, YYSTYPE *yyvaluep, YYLTYPE *yylocationp)
{
  YY_USE (yyvaluep);
  YY_USE (yylocationp);
  if (!yymsg)
    yymsg = "Deleting";
  YY_SYMBOL_PRINT (yymsg, yykind, yyvaluep, yylocationp);

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  YY_USE (yykind);
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}


/* Lookahead token kind.  */
int yychar;

/* The semantic value of the lookahead symbol.  */
YYSTYPE yylval;
/* Location data for the lookahead symbol.  */
YYLTYPE yylloc
# if defined YYLTYPE_IS_TRIVIAL && YYLTYPE_IS_TRIVIAL
  = { 1, 1, 1, 1 }
# endif
;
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

    /* The location stack: array, bottom, top.  */
    YYLTYPE yylsa[YYINITDEPTH];
    YYLTYPE *yyls = yylsa;
    YYLTYPE *yylsp = yyls;

  int yyn;
  /* The return value of yyparse.  */
  int yyresult;
  /* Lookahead symbol kind.  */
  yysymbol_kind_t yytoken = YYSYMBOL_YYEMPTY;
  /* The variables used to return semantic value and location from the
     action routines.  */
  YYSTYPE yyval;
  YYLTYPE yyloc;

  /* The locations where the error started and ended.  */
  YYLTYPE yyerror_range[3];



#define YYPOPSTACK(N)   (yyvsp -= (N), yyssp -= (N), yylsp -= (N))

  /* The number of symbols on the RHS of the reduced rule.
     Keep to zero when no symbol should be popped.  */
  int yylen = 0;

  YYDPRINTF ((stderr, "Starting parse\n"));

  yychar = YYEMPTY; /* Cause a token to be read.  */

  yylsp[0] = yylloc;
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
        YYLTYPE *yyls1 = yyls;

        /* Each stack pointer address is followed by the size of the
           data in use in that stack, in bytes.  This used to be a
           conditional around just the two extra args, but that might
           be undefined if yyoverflow is a macro.  */
        yyoverflow (YY_("memory exhausted"),
                    &yyss1, yysize * YYSIZEOF (*yyssp),
                    &yyvs1, yysize * YYSIZEOF (*yyvsp),
                    &yyls1, yysize * YYSIZEOF (*yylsp),
                    &yystacksize);
        yyss = yyss1;
        yyvs = yyvs1;
        yyls = yyls1;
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
        YYSTACK_RELOCATE (yyls_alloc, yyls);
#  undef YYSTACK_RELOCATE
        if (yyss1 != yyssa)
          YYSTACK_FREE (yyss1);
      }
# endif

      yyssp = yyss + yysize - 1;
      yyvsp = yyvs + yysize - 1;
      yylsp = yyls + yysize - 1;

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
      yyerror_range[1] = yylloc;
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
  *++yylsp = yylloc;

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

  /* Default location. */
  YYLLOC_DEFAULT (yyloc, (yylsp - yylen), yylen);
  yyerror_range[1] = yyloc;
  YY_REDUCE_PRINT (yyn);
  switch (yyn)
    {
  case 2: /* programa: encabezados definiciones_funciones definicion_main  */
#line 247 "parser.y"
                                                         {}
#line 1642 "parser.tab.c"
    break;

  case 6: /* encabezado: DEFINE ID literal  */
#line 258 "parser.y"
                        { insertar_simbolo_tabla((yyvsp[-1].nombre), (yyvsp[0].tipo), 0, 1, 1, (yylsp[-1]).first_line); }
#line 1648 "parser.tab.c"
    break;

  case 7: /* encabezado: CONST tipo ID '=' literal ';'  */
#line 259 "parser.y"
                                    { insertar_simbolo_tabla((yyvsp[-3].nombre), (yyvsp[-4].tipo), 0, 1, 0, (yylsp[-3]).first_line); }
#line 1654 "parser.tab.c"
    break;

  case 8: /* encabezado: error ';'  */
#line 260 "parser.y"
                { yyerrok; }
#line 1660 "parser.tab.c"
    break;

  case 11: /* $@1: %empty  */
#line 270 "parser.y"
                  {
          ambito_actual = 0;
          funcion_actual = insertar_simbolo_tabla((yyvsp[-1].nombre), (yyvsp[-2].tipo), 1, 0, 0, (yylsp[-1]).first_line);
          ambito_actual = ++contador_ambitos;
      }
#line 1670 "parser.tab.c"
    break;

  case 12: /* $@2: %empty  */
#line 274 "parser.y"
                           {
          if (funcion_actual >= 0) {
              strcpy(tabla[funcion_actual].firma, (yyvsp[-1].lista));
          }
      }
#line 1680 "parser.tab.c"
    break;

  case 13: /* funcion: tipo ID '(' $@1 parametros_opt ')' $@2 bloque  */
#line 278 "parser.y"
               {
          ambito_actual = 0;
          funcion_actual = -1;
      }
#line 1689 "parser.tab.c"
    break;

  case 14: /* parametros_opt: %empty  */
#line 285 "parser.y"
                  { (yyval.lista)[0] = 0; }
#line 1695 "parser.tab.c"
    break;

  case 15: /* parametros_opt: parametros  */
#line 286 "parser.y"
                 { strcpy((yyval.lista), (yyvsp[0].lista)); }
#line 1701 "parser.tab.c"
    break;

  case 16: /* parametros: tipo ID  */
#line 290 "parser.y"
              {
          (yyval.lista)[0] = ((yyvsp[-1].tipo) == 1 ? 'i' : 'd');
          (yyval.lista)[1] = 0;
          insertar_simbolo_tabla((yyvsp[0].nombre), (yyvsp[-1].tipo), 0, 0, 0, (yylsp[0]).first_line);
      }
#line 1711 "parser.tab.c"
    break;

  case 17: /* parametros: parametros ',' tipo ID  */
#line 295 "parser.y"
                             {
          strcpy((yyval.lista), (yyvsp[-3].lista));
          size_t len = strlen((yyval.lista));
          (yyval.lista)[len] = ((yyvsp[-1].tipo) == 1 ? 'i' : 'd');
          (yyval.lista)[len + 1] = 0;
          insertar_simbolo_tabla((yyvsp[0].nombre), (yyvsp[-1].tipo), 0, 0, 0, (yylsp[0]).first_line);
      }
#line 1723 "parser.tab.c"
    break;

  case 18: /* $@3: %empty  */
#line 306 "parser.y"
                       {
          ambito_actual = 0;
          funcion_actual = insertar_simbolo_tabla("main", 1, 1, 0, 0, (yylsp[-2]).first_line);
          ambito_actual = ++contador_ambitos;
      }
#line 1733 "parser.tab.c"
    break;

  case 19: /* definicion_main: INT MAIN '(' ')' $@3 bloque  */
#line 310 "parser.y"
               {
          ambito_actual = 0;
          funcion_actual = -1;
      }
#line 1742 "parser.tab.c"
    break;

  case 20: /* bloque: '{' sentencias RETURN expresion ';' '}'  */
#line 317 "parser.y"
                                              { validar_tipo_retorno((yyvsp[-2].tipo), (yylsp[-2]).first_line); }
#line 1748 "parser.tab.c"
    break;

  case 21: /* bloque: '{' sentencias RETURN expresion error '}'  */
#line 318 "parser.y"
                                                {
          validar_tipo_retorno((yyvsp[-2].tipo), (yylsp[-2]).first_line);
          yyerrok;
      }
#line 1757 "parser.tab.c"
    break;

  case 25: /* sentencias: sentencias error sentencia  */
#line 328 "parser.y"
                                 {
          estructura_condicion_actual = NULL;
          yyerrok;
      }
#line 1766 "parser.tab.c"
    break;

  case 26: /* inicio_cond_if: %empty  */
#line 336 "parser.y"
                  { estructura_condicion_actual = "if"; }
#line 1772 "parser.tab.c"
    break;

  case 27: /* inicio_cond_while: %empty  */
#line 340 "parser.y"
                  { estructura_condicion_actual = "while"; }
#line 1778 "parser.tab.c"
    break;

  case 28: /* inicio_cond_for: %empty  */
#line 344 "parser.y"
                  { estructura_condicion_actual = "for"; }
#line 1784 "parser.tab.c"
    break;

  case 29: /* condicion_if: '(' inicio_cond_if expresion ')'  */
#line 349 "parser.y"
                                       {
          validar_condicion_control((yyvsp[-1].tipo), (yylsp[-3]).first_line, "if");
          estructura_condicion_actual = NULL;
          (yyval.tipo) = (yyvsp[-1].tipo);
      }
#line 1794 "parser.tab.c"
    break;

  case 30: /* condicion_while: '(' inicio_cond_while expresion ')'  */
#line 357 "parser.y"
                                          {
          validar_condicion_control((yyvsp[-1].tipo), (yylsp[-3]).first_line, "while");
          estructura_condicion_actual = NULL;
          (yyval.tipo) = (yyvsp[-1].tipo);
      }
#line 1804 "parser.tab.c"
    break;

  case 31: /* condicion_for: ';' inicio_cond_for expresion ';' asignacion ')'  */
#line 365 "parser.y"
                                                       {
          validar_condicion_control((yyvsp[-3].tipo), (yylsp[-5]).first_line, "for");
          estructura_condicion_actual = NULL;
          (yyval.tipo) = (yyvsp[-3].tipo);
      }
#line 1814 "parser.tab.c"
    break;

  case 39: /* sentencia: error ';'  */
#line 380 "parser.y"
                { estructura_condicion_actual = NULL; yyerrok; }
#line 1820 "parser.tab.c"
    break;

  case 40: /* declaracion: tipo ID  */
#line 384 "parser.y"
              { insertar_simbolo_tabla((yyvsp[0].nombre), (yyvsp[-1].tipo), 0, 0, 0, (yylsp[0]).first_line); }
#line 1826 "parser.tab.c"
    break;

  case 41: /* declaracion: tipo ID '=' expresion  */
#line 385 "parser.y"
                            {
          int idx = insertar_simbolo_tabla((yyvsp[-2].nombre), (yyvsp[-3].tipo), 0, 0, 0, (yylsp[-2]).first_line);
          if (idx >= 0 && (yyvsp[-3].tipo) == 1 && (yyvsp[0].tipo) == 2) {
              registrar_error_semantico((yylsp[-2]).first_line, "inicialización incompatible: double hacia int.");
          }
      }
#line 1837 "parser.tab.c"
    break;

  case 42: /* asignacion: ID '=' expresion  */
#line 394 "parser.y"
                       { validar_asignacion_variable((yyvsp[-2].nombre), (yyvsp[0].tipo), (yylsp[-2]).first_line); }
#line 1843 "parser.tab.c"
    break;

  case 48: /* argumentos_opt: %empty  */
#line 410 "parser.y"
                  { (yyval.lista)[0] = 0; }
#line 1849 "parser.tab.c"
    break;

  case 49: /* argumentos_opt: argumentos  */
#line 411 "parser.y"
                 { strcpy((yyval.lista), (yyvsp[0].lista)); }
#line 1855 "parser.tab.c"
    break;

  case 50: /* argumentos: expresion  */
#line 415 "parser.y"
                {
          (yyval.lista)[0] = ((yyvsp[0].tipo) == 1 ? 'i' : (yyvsp[0].tipo) == 2 ? 'd' : '?');
          (yyval.lista)[1] = 0;
      }
#line 1864 "parser.tab.c"
    break;

  case 51: /* argumentos: argumentos ',' expresion  */
#line 419 "parser.y"
                               {
          strcpy((yyval.lista), (yyvsp[-2].lista));
          size_t len = strlen((yyval.lista));
          (yyval.lista)[len] = ((yyvsp[0].tipo) == 1 ? 'i' : (yyvsp[0].tipo) == 2 ? 'd' : '?');
          (yyval.lista)[len + 1] = 0;
      }
#line 1875 "parser.tab.c"
    break;

  case 52: /* tipo: INT  */
#line 429 "parser.y"
          { (yyval.tipo) = 1; }
#line 1881 "parser.tab.c"
    break;

  case 53: /* tipo: DOUBLE  */
#line 430 "parser.y"
             { (yyval.tipo) = 2; }
#line 1887 "parser.tab.c"
    break;

  case 54: /* literal: ENTERO  */
#line 434 "parser.y"
             { (yyval.tipo) = 1; }
#line 1893 "parser.tab.c"
    break;

  case 55: /* literal: DECIMAL  */
#line 435 "parser.y"
              { (yyval.tipo) = 2; }
#line 1899 "parser.tab.c"
    break;

  case 56: /* expresion: literal  */
#line 439 "parser.y"
              { (yyval.tipo) = (yyvsp[0].tipo); }
#line 1905 "parser.tab.c"
    break;

  case 57: /* expresion: ID  */
#line 440 "parser.y"
         { (yyval.tipo) = obtener_tipo_identificador((yyvsp[0].nombre), (yylsp[0]).first_line); }
#line 1911 "parser.tab.c"
    break;

  case 58: /* expresion: ID '(' argumentos_opt ')'  */
#line 441 "parser.y"
                                { (yyval.tipo) = validar_llamada_funcion((yyvsp[-3].nombre), (yyvsp[-1].lista), (yylsp[-3]).first_line); }
#line 1917 "parser.tab.c"
    break;

  case 59: /* expresion: '(' expresion ')'  */
#line 442 "parser.y"
                        { (yyval.tipo) = (yyvsp[-1].tipo); }
#line 1923 "parser.tab.c"
    break;

  case 60: /* expresion: expresion '+' expresion  */
#line 443 "parser.y"
                              { (yyval.tipo) = (!(yyvsp[-2].tipo) || !(yyvsp[0].tipo)) ? 0 : ((yyvsp[-2].tipo) == 2 || (yyvsp[0].tipo) == 2 ? 2 : 1); }
#line 1929 "parser.tab.c"
    break;

  case 61: /* expresion: expresion '-' expresion  */
#line 444 "parser.y"
                              { (yyval.tipo) = (!(yyvsp[-2].tipo) || !(yyvsp[0].tipo)) ? 0 : ((yyvsp[-2].tipo) == 2 || (yyvsp[0].tipo) == 2 ? 2 : 1); }
#line 1935 "parser.tab.c"
    break;

  case 62: /* expresion: expresion '*' expresion  */
#line 445 "parser.y"
                              { (yyval.tipo) = (!(yyvsp[-2].tipo) || !(yyvsp[0].tipo)) ? 0 : ((yyvsp[-2].tipo) == 2 || (yyvsp[0].tipo) == 2 ? 2 : 1); }
#line 1941 "parser.tab.c"
    break;

  case 63: /* expresion: expresion '/' expresion  */
#line 446 "parser.y"
                              { (yyval.tipo) = (!(yyvsp[-2].tipo) || !(yyvsp[0].tipo)) ? 0 : 2; }
#line 1947 "parser.tab.c"
    break;

  case 64: /* expresion: expresion '%' expresion  */
#line 447 "parser.y"
                              { (yyval.tipo) = (!(yyvsp[-2].tipo) || !(yyvsp[0].tipo)) ? 0 : ((yyvsp[-2].tipo) == 1 && (yyvsp[0].tipo) == 1 ? 1 : 0); }
#line 1953 "parser.tab.c"
    break;

  case 65: /* expresion: expresion EQ expresion  */
#line 448 "parser.y"
                             { (yyval.tipo) = (!(yyvsp[-2].tipo) || !(yyvsp[0].tipo)) ? 0 : 1; }
#line 1959 "parser.tab.c"
    break;

  case 66: /* expresion: expresion NE expresion  */
#line 449 "parser.y"
                             { (yyval.tipo) = (!(yyvsp[-2].tipo) || !(yyvsp[0].tipo)) ? 0 : 1; }
#line 1965 "parser.tab.c"
    break;

  case 67: /* expresion: expresion '<' expresion  */
#line 450 "parser.y"
                              { (yyval.tipo) = (!(yyvsp[-2].tipo) || !(yyvsp[0].tipo)) ? 0 : 1; }
#line 1971 "parser.tab.c"
    break;

  case 68: /* expresion: expresion '>' expresion  */
#line 451 "parser.y"
                              { (yyval.tipo) = (!(yyvsp[-2].tipo) || !(yyvsp[0].tipo)) ? 0 : 1; }
#line 1977 "parser.tab.c"
    break;

  case 69: /* expresion: expresion LE expresion  */
#line 452 "parser.y"
                             { (yyval.tipo) = (!(yyvsp[-2].tipo) || !(yyvsp[0].tipo)) ? 0 : 1; }
#line 1983 "parser.tab.c"
    break;

  case 70: /* expresion: expresion GE expresion  */
#line 453 "parser.y"
                             { (yyval.tipo) = (!(yyvsp[-2].tipo) || !(yyvsp[0].tipo)) ? 0 : 1; }
#line 1989 "parser.tab.c"
    break;

  case 71: /* expresion: expresion AND expresion  */
#line 454 "parser.y"
                              { (yyval.tipo) = (!(yyvsp[-2].tipo) || !(yyvsp[0].tipo)) ? 0 : 1; }
#line 1995 "parser.tab.c"
    break;

  case 72: /* expresion: expresion OR expresion  */
#line 455 "parser.y"
                             { (yyval.tipo) = (!(yyvsp[-2].tipo) || !(yyvsp[0].tipo)) ? 0 : 1; }
#line 2001 "parser.tab.c"
    break;

  case 73: /* expresion: NOT expresion  */
#line 456 "parser.y"
                    { (yyval.tipo) = (yyvsp[0].tipo) ? 1 : 0; }
#line 2007 "parser.tab.c"
    break;

  case 74: /* expresion: '-' expresion  */
#line 457 "parser.y"
                                 { (yyval.tipo) = (yyvsp[0].tipo); }
#line 2013 "parser.tab.c"
    break;


#line 2017 "parser.tab.c"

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
  *++yylsp = yyloc;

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
          = {yyssp, yytoken, &yylloc};
        if (yyreport_syntax_error (&yyctx) == 2)
          YYNOMEM;
      }
    }

  yyerror_range[1] = yylloc;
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
                      yytoken, &yylval, &yylloc);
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

      yyerror_range[1] = *yylsp;
      yydestruct ("Error: popping",
                  YY_ACCESSING_SYMBOL (yystate), yyvsp, yylsp);
      YYPOPSTACK (1);
      yystate = *yyssp;
      YY_STACK_PRINT (yyss, yyssp);
    }

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END

  yyerror_range[2] = yylloc;
  ++yylsp;
  YYLLOC_DEFAULT (*yylsp, yyerror_range, 2);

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
                  yytoken, &yylval, &yylloc);
    }
  /* Do not reclaim the symbols of the rule whose action triggered
     this YYABORT or YYACCEPT.  */
  YYPOPSTACK (yylen);
  YY_STACK_PRINT (yyss, yyssp);
  while (yyssp != yyss)
    {
      yydestruct ("Cleanup: popping",
                  YY_ACCESSING_SYMBOL (+*yyssp), yyvsp, yylsp);
      YYPOPSTACK (1);
    }
#ifndef yyoverflow
  if (yyss != yyssa)
    YYSTACK_FREE (yyss);
#endif

  return yyresult;
}

#line 460 "parser.y"


/* Traductor de los símbolos internos de BISON en etiquetas en español */
static const char *nombre_token_sintactico(yysymbol_kind_t token) {
    switch (token) {
        case YYSYMBOL_YYEOF: return "fin de archivo";
        case YYSYMBOL_T_ERROR_LEX: return "símbolo no reconocido";
        case YYSYMBOL_INCLUDE: return "'#include'";
        case YYSYMBOL_DEFINE: return "'#define'";
        case YYSYMBOL_CONST: return "'const'";
        case YYSYMBOL_INT: return "'int'";
        case YYSYMBOL_DOUBLE: return "'double'";
        case YYSYMBOL_RETURN: return "'return'";
        case YYSYMBOL_MAIN: return "'main'";
        case YYSYMBOL_PRINTF: return "'printf'";
        case YYSYMBOL_TEXTO: return "literal de cadena";
        case YYSYMBOL_ENTERO: return "literal entero";
        case YYSYMBOL_DECIMAL: return "literal decimal";
        case YYSYMBOL_LIBRERIA: return "nombre de librería";
        case YYSYMBOL_ID: return "identificador";
        case YYSYMBOL_IF: return "'if'";
        case YYSYMBOL_ELSE: return "'else'";
        case YYSYMBOL_WHILE: return "'while'";
        case YYSYMBOL_FOR: return "'for'";
        case YYSYMBOL_EQ: return "'=='";
        case YYSYMBOL_NE: return "'!='";
        case YYSYMBOL_LE: return "'<='";
        case YYSYMBOL_GE: return "'>='";
        case YYSYMBOL_AND: return "'&&'";
        case YYSYMBOL_OR: return "'||'";
        case YYSYMBOL_NOT: return "'!'";
        default: return yysymbol_name(token);
    }
}

/* Construcción de mensajes de errores sintángicos detallados, alineados a como se reportan los léxicos y semánticos */
static int yyreport_syntax_error(const yypcontext_t *ctx) {
    yysymbol_kind_t encontrado = yypcontext_token(ctx);
    if (encontrado == YYSYMBOL_T_ERROR_LEX) {
        return 0;
    }

    yysymbol_kind_t esperados[YYNTOKENS];
    int cantidad_esperados = yypcontext_expected_tokens(ctx, esperados, YYNTOKENS);
    const YYLTYPE *ubicacion = yypcontext_location(ctx);

    fprintf(stderr, "Error sintáctico en línea %d: se encontró %s",
            ubicacion->first_line, nombre_token_sintactico(encontrado));
    if (cantidad_esperados > 0) {
        fputs("; se esperaba ", stderr);
        for (int i = 0; i < cantidad_esperados; i++) {
            if (i > 0) {
                fputs(", ", stderr);
            }
            fputs(nombre_token_sintactico(esperados[i]), stderr);
        }
    }
    fputs(".\n", stderr);
    errores_sintacticos++;
    return 0;
}

/* Manejador de errores no reportados por el callback personalizado anterior */
void yyerror(const char *mensaje) {
    fprintf(stderr, "Error sintáctico en línea %d: %s.\n", yylloc.first_line, mensaje);
    errores_sintacticos++;
}

/* Punto de entrada del analizador */
int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "Uso: %s archivo.c\n", argv[0]);
        return 1;
    }

    yyin = fopen(argv[1], "r");
    if (!yyin) {
        perror(argv[1]);
        return 1;
    }

    yyparse();
    fclose(yyin);

    int total_errores = errores_lexicos + errores_sintacticos + errores_semanticos;
    if (total_errores == 0) {
        printf("\nPrograma analizado correctamente sin errores.\n");
    } else {
        printf("\nPrograma analizado con errores detectados.\n");
    }

    imprimir_tabla_simbolos();

    printf(
        "\nConteo errores: léxicos=%d, sintácticos=%d, semánticos=%d\n",
        errores_lexicos,
        errores_sintacticos,
        errores_semanticos
    );
    return total_errores != 0;
}
