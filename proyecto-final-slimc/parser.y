%{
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
%}

%locations
%define parse.error custom /* Formato personalizado para errores sintácticos */

/* Tipos de atributos semanticos asociados a tokens y no terminales */
%union {
    char nombre[64];
    char lista[64];
    int tipo;
}

/* Declaracion de tokens lexicos de lexer.l */
%token INCLUDE DEFINE CONST INT DOUBLE RETURN MAIN PRINTF TEXTO ENTERO DECIMAL T_ERROR_LEX
%token <nombre> LIBRERIA
%token IF ELSE WHILE FOR EQ NE LE GE AND OR NOT
%token <nombre> ID

/* Tipos de los no terminales y precedencia/asociatividad de operadores */
%type <tipo> tipo literal expresion condicion_if condicion_while condicion_for
%type <lista> argumentos argumentos_opt parametros parametros_opt

%left OR
%left AND
%left EQ NE '<' '>' LE GE
%left '+' '-'
%left '*' '/' '%'
%right NOT UMINUS
%nonassoc LOWER_THAN_ELSE
%nonassoc ELSE

%%

/* Estructura general del programa */
programa:
      encabezados definiciones_funciones definicion_main {}
    ;

/* Directivas, macros y constantes globales */
encabezados:
      /* vacio */
    | encabezados encabezado
    ;

encabezado:
      INCLUDE LIBRERIA
    | DEFINE ID literal { insertar_simbolo_tabla($2, $3, 0, 1, 1, @2.first_line); }
    | CONST tipo ID '=' literal ';' { insertar_simbolo_tabla($3, $2, 0, 1, 0, @3.first_line); }
    | error ';' { yyerrok; }
    ;

/* Definicion de funciones auxiliares y firma de parametros */
definiciones_funciones:
      /* vacio */
    | definiciones_funciones funcion
    ;

funcion:
      tipo ID '(' {
          ambito_actual = 0;
          funcion_actual = insertar_simbolo_tabla($2, $1, 1, 0, 0, @2.first_line);
          ambito_actual = ++contador_ambitos;
      } parametros_opt ')' {
          if (funcion_actual >= 0) {
              strcpy(tabla[funcion_actual].firma, $5);
          }
      } bloque {
          ambito_actual = 0;
          funcion_actual = -1;
      }
    ;

parametros_opt:
      /* vacio */ { $$[0] = 0; }
    | parametros { strcpy($$, $1); }
    ;

parametros:
      tipo ID {
          $$[0] = ($1 == 1 ? 'i' : 'd');
          $$[1] = 0;
          insertar_simbolo_tabla($2, $1, 0, 0, 0, @2.first_line);
      }
    | parametros ',' tipo ID {
          strcpy($$, $1);
          size_t len = strlen($$);
          $$[len] = ($3 == 1 ? 'i' : 'd');
          $$[len + 1] = 0;
          insertar_simbolo_tabla($4, $3, 0, 0, 0, @4.first_line);
      }
    ;

/* Funcion principal main y bloques de sentencias */
definicion_main:
      INT MAIN '(' ')' {
          ambito_actual = 0;
          funcion_actual = insertar_simbolo_tabla("main", 1, 1, 0, 0, @2.first_line);
          ambito_actual = ++contador_ambitos;
      } bloque {
          ambito_actual = 0;
          funcion_actual = -1;
      }
    ;

bloque:
      '{' sentencias RETURN expresion ';' '}' { validar_tipo_retorno($4, @4.first_line); }
    | '{' sentencias RETURN expresion error '}' {
          validar_tipo_retorno($4, @4.first_line);
          yyerrok;
      }
    | '{' sentencias '}'
    ;

sentencias:
      /* vacio */
    | sentencias sentencia
    | sentencias error sentencia {
          estructura_condicion_actual = NULL;
          yyerrok;
      }
    ;

/* Reglas auxiliares para marcar el inicio de cada condicion */
inicio_cond_if:
      /* vacio */ { estructura_condicion_actual = "if"; }
    ;

inicio_cond_while:
      /* vacio */ { estructura_condicion_actual = "while"; }
    ;

inicio_cond_for:
      /* vacio */ { estructura_condicion_actual = "for"; }
    ;

/* Condiciones para if, while y for */
condicion_if:
      '(' inicio_cond_if expresion ')' {
          validar_condicion_control($3, @1.first_line, "if");
          estructura_condicion_actual = NULL;
          $$ = $3;
      }
    ;

condicion_while:
      '(' inicio_cond_while expresion ')' {
          validar_condicion_control($3, @1.first_line, "while");
          estructura_condicion_actual = NULL;
          $$ = $3;
      }
    ;

condicion_for:
      ';' inicio_cond_for expresion ';' asignacion ')' {
          validar_condicion_control($3, @1.first_line, "for");
          estructura_condicion_actual = NULL;
          $$ = $3;
      }
    ;

sentencia:
      declaracion ';'
    | asignacion ';'
    | PRINTF '(' TEXTO argumentos_printf ')' ';'
    | IF condicion_if bloque %prec LOWER_THAN_ELSE
    | IF condicion_if bloque ELSE bloque
    | WHILE condicion_while bloque
    | FOR '(' inicio_for condicion_for bloque
    | error ';' { estructura_condicion_actual = NULL; yyerrok; }
    ;

declaracion:
      tipo ID { insertar_simbolo_tabla($2, $1, 0, 0, 0, @2.first_line); }
    | tipo ID '=' expresion {
          int idx = insertar_simbolo_tabla($2, $1, 0, 0, 0, @2.first_line);
          if (idx >= 0 && $1 == 1 && $4 == 2) {
              registrar_error_semantico(@2.first_line, "inicialización incompatible: double hacia int.");
          }
      }
    ;

asignacion:
      ID '=' expresion { validar_asignacion_variable($1, $3, @1.first_line); }
    ;

inicio_for:
      /* vacio */
    | declaracion
    | asignacion
    ;

/* Argumentos para printf y llamadas a funcion */
argumentos_printf:
      /* vacio */
    | ',' argumentos
    ;

argumentos_opt:
      /* vacio */ { $$[0] = 0; }
    | argumentos { strcpy($$, $1); }
    ;

argumentos:
      expresion {
          $$[0] = ($1 == 1 ? 'i' : $1 == 2 ? 'd' : '?');
          $$[1] = 0;
      }
    | argumentos ',' expresion {
          strcpy($$, $1);
          size_t len = strlen($$);
          $$[len] = ($3 == 1 ? 'i' : $3 == 2 ? 'd' : '?');
          $$[len + 1] = 0;
      }
    ;

/* Tipos basicos, literales y evaluacion de tipos en expresiones */
tipo:
      INT { $$ = 1; }
    | DOUBLE { $$ = 2; }
    ;

literal:
      ENTERO { $$ = 1; }
    | DECIMAL { $$ = 2; }
    ;

expresion:
      literal { $$ = $1; }
    | ID { $$ = obtener_tipo_identificador($1, @1.first_line); }
    | ID '(' argumentos_opt ')' { $$ = validar_llamada_funcion($1, $3, @1.first_line); }
    | '(' expresion ')' { $$ = $2; }
    | expresion '+' expresion { $$ = (!$1 || !$3) ? 0 : ($1 == 2 || $3 == 2 ? 2 : 1); }
    | expresion '-' expresion { $$ = (!$1 || !$3) ? 0 : ($1 == 2 || $3 == 2 ? 2 : 1); }
    | expresion '*' expresion { $$ = (!$1 || !$3) ? 0 : ($1 == 2 || $3 == 2 ? 2 : 1); }
    | expresion '/' expresion { $$ = (!$1 || !$3) ? 0 : 2; }
    | expresion '%' expresion { $$ = (!$1 || !$3) ? 0 : ($1 == 1 && $3 == 1 ? 1 : 0); }
    | expresion EQ expresion { $$ = (!$1 || !$3) ? 0 : 1; }
    | expresion NE expresion { $$ = (!$1 || !$3) ? 0 : 1; }
    | expresion '<' expresion { $$ = (!$1 || !$3) ? 0 : 1; }
    | expresion '>' expresion { $$ = (!$1 || !$3) ? 0 : 1; }
    | expresion LE expresion { $$ = (!$1 || !$3) ? 0 : 1; }
    | expresion GE expresion { $$ = (!$1 || !$3) ? 0 : 1; }
    | expresion AND expresion { $$ = (!$1 || !$3) ? 0 : 1; }
    | expresion OR expresion { $$ = (!$1 || !$3) ? 0 : 1; }
    | NOT expresion { $$ = $2 ? 1 : 0; }
    | '-' expresion %prec UMINUS { $$ = $2; }
    ;

%%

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
