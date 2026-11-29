%option noyywrap nounput yylineno
%{
#include <stdio.h>
#include <string.h>
#include "parser.tab.h"

extern int errores_lexicos;
static int linea_comentario = 0;

#define YY_USER_ACTION yylloc.first_line = yylineno;
%}

%x COMENTARIO_MULTI

ID      [a-zA-Z_][a-zA-Z_0-9]*
D       [0-9]
EXP     [eE][+-]?{D}+
REAL    ({D}+"."{D}*|"."{D}+)({EXP})?|{D}+{EXP}
INTLIT  {D}+

%%
"#include"                    return INCLUDE;
"#define"                     return DEFINE;
"<"[a-zA-Z0-9_]+".h>"         {
                                  strncpy(yylval.nombre, yytext, sizeof yylval.nombre - 1);
                                  yylval.nombre[sizeof yylval.nombre - 1] = '\0';
                                  return LIBRERIA;
                              }
"int"                         return INT;
"double"                      return DOUBLE;
"const"                       return CONST;
"return"                      return RETURN;
"main"                        return MAIN;
"printf"                      return PRINTF;
"if"                          return IF;
"else"                        return ELSE;
"while"                       return WHILE;
"for"                         return FOR;
"=="                          return EQ;
"!="                          return NE;
"<="                          return LE;
">="                          return GE;
"&&"                          return AND;
"||"                          return OR;
"<"                           return '<';
">"                           return '>';
"!"                           return NOT;
{REAL}                        return DECIMAL;
{INTLIT}                      return ENTERO;
"="                           return '=';
"+"                           return '+';
"-"                           return '-';
"*"                           return '*';
"/"                           return '/';
"%"                           return '%';
"("                           return '(';
")"                           return ')';
"{"                           return '{';
"}"                           return '}';
";"                           return ';';
","                           return ',';
{ID}                          {
                                  if (yyleng >= (int)sizeof yylval.nombre) {
                                      fprintf(stderr, "Error léxico en línea %d: el identificador '%s' excede la longitud máxima permitida (%zu caracteres).\n", yylineno, yytext, sizeof yylval.nombre - 1);
                                      ++errores_lexicos;
                                  }
                                  strcpy(yylval.nombre, yytext);
                                  return ID;
                              }
\"([^\"\\\n]|\\.)*\"            return TEXTO;
[ \t\r\n]+                    ;
"//".*                        ;
"/*"                          {
                                  linea_comentario = yylineno;
                                  BEGIN(COMENTARIO_MULTI);
                              }
<COMENTARIO_MULTI>"*/"        {
                                  BEGIN(INITIAL);
                              }
<COMENTARIO_MULTI>\n          ; /* yylineno se incrementa automaticamente */
<COMENTARIO_MULTI>.           ; /* consumir el resto del comentario */
<COMENTARIO_MULTI><<EOF>>     {
                                  fprintf(stderr, "Error léxico línea %d: comentario multilinea '/*' sin cerrar.\n", linea_comentario);
                                  ++errores_lexicos;
                                  BEGIN(INITIAL);
                              }

.                             {
                                  fprintf(stderr, "Error léxico en línea %d: caracter o símbolo no reconocido '%s'\n", yylineno, yytext);
                                  ++errores_lexicos;
                                  return T_ERROR_LEX;
                              }
%%
