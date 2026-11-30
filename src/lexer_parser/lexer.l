%option yylineno
%option noyywrap

%{
#include <stdio.h>
#include <string.h>
#include "compiler.h"
#include "parser.tab.h"

extern int erros_encontrados; 
extern TabelaHash* tabela_reservadas;
int coluna_atual = 1;
int coluna_token = 1;

#define YY_USER_ACTION { \
    coluna_token = coluna_atual; \
    yylloc.first_line = yylineno; yylloc.first_column = coluna_token; \
    for(int i = 0; yytext[i] != '\0'; i++) { \
        if(yytext[i] == '\n') coluna_atual = 1; \
        else coluna_atual++; \
    } \
}

// macro registrar tokens
#define RET(tok, nome) { registrarTokenLido(nome, yytext, yylineno, coluna_token); return tok; }
#define RET_STR(tok, nome) { registrarTokenLido(nome, yytext, yylineno, coluna_token); yylval.str = strdup(yytext); return tok; }

// macro registrar palavras reservadas
#define RET_RES(tok, cls, nome) { \
    registrarTokenLido(nome, yytext, yylineno, coluna_token); \
    inserirToken(tabela_reservadas, cls, yytext, yylineno); \
    return tok; \
}
#define RET_RES_STR(tok, cls, nome) { \
    registrarTokenLido(nome, yytext, yylineno, coluna_token); \
    inserirToken(tabela_reservadas, cls, yytext, yylineno); \
    yylval.str = strdup(yytext); \
    return tok; \
}

#define REPORT_LEX_ERR(msg) { \
    erros_encontrados++; \
    registrarTokenLido("ERRO_LEXICO", yytext, yylineno, coluna_token); \
    registrarErro("Lexico", msg, yylineno, coluna_token, yytext); \
}
%}

NUMBER          [0-9]
LETTER          [a-zA-Z]
IDENTIFIER      {LETTER}({LETTER}|{NUMBER}|_)*

FUNC            "func"
IF              "if"
ELIF            "elif"
ELSE            "else"
WHILE           "while"
FOR             "for"
RETURN          "return"
POINTER         "pointer"
PRINT           "print"
READ            "read"
INCLUDE         "include"

OP_LOGIC        "OR"|"AND"|"NOT"|"XOR"|"and"|"or"|"not"|"xor"
OP_ATTRIBUTION  "+="|"-="|"*="|"/="|"="
OP_ADD          "+"|"-"
OP_MUL          "*"|"/"|"%"
OP_POW          "^"
OP_ARITHMETIC   {OP_ADD}|{OP_MUL}|{OP_POW}
OP_RELATIONAL   "<="|">="|">"|"<"|"=="|"!="
OP_BITWISE      "bor"|"band"|"bnot"|"bxor"|"bshiftr"|"bshiftl"
OP_POINTER      "@"|"$"
COMMENT         "//".*
WHITE           [ \t\n]+

TYPE            "int"|"float"|"char"|"string"|"double"|"bool"|"long"|"void"|"struct"

CHAR            \'([^\'\\\n]|\\.)\'
STRING          \"[^\"\n]*\"
INT             {NUMBER}+
FLOAT           {NUMBER}+\.{NUMBER}+
BOOL            "True"|"False"

WRONG_CHAR      \'[^\'\n]*$|\'[^\'\n]{2,}\'
WRONG_STR       \"[^\"\n]*
WRONG_OP        ([&\^@$:]"=")|({OP_ARITHMETIC}{OP_ARITHMETIC}+)
WRONG_ID        (({NUMBER}|_)+{IDENTIFIER})|({LETTER}+{NUMBER}+[^ \t\n\(\)\{\};,]+)
ERRONEOUS       .

%%

{COMMENT}       {}
{WHITE}         {}

{FUNC}          RET_RES(T_FUNC, KW_FUNC, "FUNC")
{IF}            RET_RES(T_IF, IF, "IF")
{ELIF}          RET_RES(T_ELIF, ELIF, "ELIF")
{ELSE}          RET_RES(T_ELSE, ELSE, "ELSE")
{WHILE}         RET_RES(T_WHILE, WHILE, "WHILE")
{FOR}           RET_RES(T_FOR, FOR, "FOR")
{RETURN}        RET_RES(T_RETURN, RETURN, "RETURN")
{POINTER}       RET_RES(T_POINTER, KW_POINTER, "POINTER")
{PRINT}         RET_RES(T_PRINT, PRINT, "PRINT")
{READ}          RET_RES(T_READ, READ, "READ")
{INCLUDE}       RET_RES(T_INCLUDE, INCLUDE, "INCLUDE")

{TYPE}          RET_RES_STR(T_TYPE, TYPE, "TYPE")

"{"             RET(T_OPEN_BRACKETS, "DELIMITER")
"}"             RET(T_CLOSE_BRACKETS, "DELIMITER")
"("             RET(T_OPEN_PAREN, "DELIMITER")
")"             RET(T_CLOSE_PAREN, "DELIMITER")
";"             RET(T_SEMICOLON, "SEPARATOR")
","             RET(T_COMMA, "SEPARATOR")

{OP_LOGIC}      RET_STR(T_OP_LOGIC, "OP_LOGIC")
{OP_ATTRIBUTION} RET_STR(T_OP_ATTRIBUTION, "OP_ATTRIBUTION")
{OP_ADD}        RET_STR(T_OP_ADD, "OP_ARITHMETIC")
{OP_MUL}        RET_STR(T_OP_MUL, "OP_ARITHMETIC")
{OP_POW}        RET_STR(T_OP_POW, "OP_ARITHMETIC")
{OP_RELATIONAL} RET_STR(T_OP_RELATIONAL, "OP_RELATIONAL")
{OP_BITWISE}    RET_STR(T_OP_BITWISE, "OP_BITWISE")
{OP_POINTER}    RET_STR(T_OP_POINTER, "OP_POINTER")

{CHAR}          RET_STR(T_VAL_CHAR, "CHAR")
{STRING}        RET_STR(T_VAL_STRING, "STRING")
{INT}           RET_STR(T_VAL_INT, "INT")
{FLOAT}         RET_STR(T_VAL_FLOAT, "FLOAT")
{BOOL}          RET_STR(T_VAL_BOOL, "BOOL")

{IDENTIFIER}    RET_STR(T_IDENTIFIER, "IDENTIFIER")

{WRONG_CHAR}    REPORT_LEX_ERR("Char invalido")
{WRONG_STR}     REPORT_LEX_ERR("String invalida")
{WRONG_OP}      REPORT_LEX_ERR("Operador invalido")
{WRONG_ID}      REPORT_LEX_ERR("Identificador invalido")
{ERRONEOUS}     REPORT_LEX_ERR("Caractere nao reconhecido")

%%