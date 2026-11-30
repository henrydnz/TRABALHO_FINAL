%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "compiler.h"

#define YYERROR_VERBOSE 1

/* retorna linha e coluna */
#define POS(l) ( (Pos) { (l).first_line, (l).first_column } )

extern int yylex();
extern int yylineno;
extern int coluna_token;
extern FILE* yyin;
extern char* yytext;

void yyerror(const char *s);

TabelaHash* tabela_reservadas;
ASTNode* raiz_programa = NULL;
%}

%locations

%union {
    char* str;
    struct ASTNode* ast;
    int inteiro;
}

%token <str> T_IDENTIFIER T_TYPE
%token <str> T_VAL_INT T_VAL_FLOAT T_VAL_CHAR T_VAL_STRING T_VAL_BOOL
%token <str> T_OP_ATTRIBUTION T_OP_LOGIC T_OP_ADD T_OP_MUL T_OP_POW
%token <str> T_OP_RELATIONAL T_OP_BITWISE T_OP_POINTER

%token T_FUNC T_IF T_ELIF T_ELSE T_WHILE T_FOR T_RETURN T_POINTER
%token T_PRINT T_READ T_INCLUDE
%token T_OPEN_BRACKETS T_CLOSE_BRACKETS T_OPEN_PAREN T_CLOSE_PAREN T_SEMICOLON T_COMMA

%type <ast> programa declaracao_global funcao cabecalho_funcao corpo_funcao parametros_opcionais
%type <ast> lista_parametros parametro bloco_codigo lista_comandos comando
%type <ast> declaracao_variavel atribuicao estrutura_if lista_elif bloco_elif
%type <ast> estrutura_while estrutura_for comando_return chamada_funcao
%type <ast> lista_argumentos expressao valor_literal comando_io comando_include
%type <inteiro> abre_escopo

%nonassoc T_IF_WITHOUT_ELSE
%nonassoc T_ELIF
%nonassoc T_ELSE

/* precedencia (da menor para a maior) */
%right T_OP_ATTRIBUTION
%left T_OP_LOGIC
%left T_OP_BITWISE
%left T_OP_RELATIONAL
%left T_OP_ADD
%left T_OP_MUL
%right T_OP_POW
%right UNARY
%right T_OP_POINTER

%expect 1

%%

programa:
    declaracao_global { $$ = $1; raiz_programa = $$; }
    | programa declaracao_global { $$ = criarNo("Programa", 2, $1, $2); raiz_programa = $$; }
    ;

declaracao_global:
    funcao { $$ = $1; }
    | declaracao_variavel { $$ = $1; }
    | comando_include { $$ = $1; }
    /* recuperacao de erro: descarta ate o proximo ';' e volta ao escopo global */
    | error T_SEMICOLON { yyerrok; sem_voltar_global(); $$ = criarNoFolha("Erro_Sintatico"); }
    ;

comando_include:
    T_INCLUDE T_VAL_STRING T_SEMICOLON { $$ = criarNo("Include", 1, criarNoFolha($2)); free($2); }
    ;

/* ---------------------------------------------------------------
 * FUNCAO
 *  acao intermediaria (apos '('): declara a funcao no escopo global e
 *  ABRE o escopo da funcao -> os parametros e o corpo sao declarados
 *  nele (atributo herdado "escopo").
 * --------------------------------------------------------------- */
cabecalho_funcao:
    T_FUNC T_TYPE T_IDENTIFIER T_OPEN_PAREN { sem_inicio_funcao($2, $3, POS(@3)); }
    parametros_opcionais T_CLOSE_PAREN {
        $$ = criarNo("Cabecalho_Funcao", 2, criarNoFolha($3), $6);
        free($2); free($3);
    }
    ;

funcao:
    cabecalho_funcao corpo_funcao { sem_fim_funcao(); $$ = criarNo("Declaracao_Funcao", 2, $1, $2); }
    ;

parametros_opcionais:
    /* vazio */ { $$ = criarNoFolha("Vazio"); }
    | lista_parametros { $$ = $1; }
    ;

lista_parametros:
    parametro { $$ = $1; }
    | lista_parametros T_COMMA parametro { $$ = criarNo("Lista_Params", 2, $1, $3); }
    ;

parametro:
    T_TYPE T_IDENTIFIER {
        sem_param($1, 0, $2, POS(@2));
        $$ = criarNo("Parametro", 1, criarNoFolha($2));
        free($1); free($2);
    }
    | T_POINTER T_TYPE T_IDENTIFIER {
        sem_param($2, 1, $3, POS(@3));
        $$ = criarNo("Param_Ponteiro", 1, criarNoFolha($3));
        free($2); free($3);
    }
    ;

/* corpo da funcao: NAO abre escopo proprio (compartilha o dos parametros) */
corpo_funcao:
    T_OPEN_BRACKETS lista_comandos T_CLOSE_BRACKETS { $$ = criarNo("Bloco_Comandos", 1, $2); }
    | comando { $$ = criarNo("Bloco_Comandos", 1, $1); }
    ;

/* bloco de if/elif/else/while/for: abre um escopo novo */
bloco_codigo:
    abre_escopo T_OPEN_BRACKETS lista_comandos T_CLOSE_BRACKETS { sem_fechar_bloco($1); $$ = criarNo("Bloco_Comandos", 1, $3); }
    | abre_escopo comando { sem_fechar_bloco($1); $$ = criarNo("Bloco_Comandos", 1, $2); }
    ;

abre_escopo:
    /* vazio */ { $$ = sem_abrir_bloco(); }
    ;

lista_comandos:
    /* vazio */ { $$ = criarNoFolha("Fim_Lista"); }
    | lista_comandos comando { $$ = criarNo("Lista_Comandos", 2, $1, $2); }
    ;

comando:
    declaracao_variavel { $$ = $1; }
    | atribuicao T_SEMICOLON { $$ = $1; }
    | estrutura_if { $$ = $1; }
    | estrutura_while { $$ = $1; }
    | estrutura_for { $$ = $1; }
    | comando_io { $$ = $1; }
    | comando_return { $$ = $1; }
    | expressao T_SEMICOLON { $$ = $1; }
    /* recuperacao de erro: descarta ate o proximo ';' e continua no mesmo bloco */
    | error T_SEMICOLON { yyerrok; $$ = criarNoFolha("Erro_Sintatico"); }
    ;

/* ---------------------------------------------------------------
 * DECLARACOES E ATRIBUICOES
 * --------------------------------------------------------------- */
declaracao_variavel:
    T_TYPE T_IDENTIFIER T_OP_ATTRIBUTION expressao T_SEMICOLON {
        sem_declaracao($1, 0, $2, $3, $4, POS(@2));
        $$ = criarNo("Declaracao", 2, criarNoFolha($2), $4);
        free($1); free($2); free($3);
    }
    | T_POINTER T_TYPE T_IDENTIFIER T_OP_ATTRIBUTION expressao T_SEMICOLON {
        sem_declaracao($2, 1, $3, $4, $5, POS(@3));
        $$ = criarNo("Declaracao_Ptr", 2, criarNoFolha($3), $5);
        free($2); free($3); free($4);
    }
    | T_TYPE T_IDENTIFIER T_SEMICOLON {
        sem_declaracao($1, 0, $2, NULL, NULL, POS(@2));
        $$ = criarNo("Declaracao", 1, criarNoFolha($2));
        free($1); free($2);
    }
    | T_POINTER T_TYPE T_IDENTIFIER T_SEMICOLON {
        sem_declaracao($2, 1, $3, NULL, NULL, POS(@3));
        $$ = criarNo("Declaracao_Ptr", 1, criarNoFolha($3));
        free($2); free($3);
    }
    ;

atribuicao:
    T_IDENTIFIER T_OP_ATTRIBUTION expressao {
        sem_atribuicao($1, $2, $3, POS(@1));
        $$ = criarNo("Atribuicao", 2, criarNoFolha($1), $3); free($1); free($2);
    }
    | T_OP_POINTER T_IDENTIFIER T_OP_ATTRIBUTION expressao {
        sem_atribuicao_ptr($1, $2, $3, $4, POS(@1));
        $$ = criarNo("Atribuicao_Ptr", 2, criarNoFolha($2), $4); free($1); free($2); free($3);
    }
    ;

/* ---------------------------------------------------------------
 * COMANDOS DE CONTROLE - a condicao deve ser bool
 * --------------------------------------------------------------- */
estrutura_if:
    T_IF T_OPEN_PAREN expressao T_CLOSE_PAREN bloco_codigo %prec T_IF_WITHOUT_ELSE {
        sem_condicao($3, "if", POS(@1)); $$ = criarNo("IF", 2, $3, $5); }
    | T_IF T_OPEN_PAREN expressao T_CLOSE_PAREN bloco_codigo T_ELSE bloco_codigo {
        sem_condicao($3, "if", POS(@1)); $$ = criarNo("IF_ELSE", 3, $3, $5, $7); }
    | T_IF T_OPEN_PAREN expressao T_CLOSE_PAREN bloco_codigo lista_elif %prec T_IF_WITHOUT_ELSE {
        sem_condicao($3, "if", POS(@1)); $$ = criarNo("IF_ELIFS", 3, $3, $5, $6); }
    | T_IF T_OPEN_PAREN expressao T_CLOSE_PAREN bloco_codigo lista_elif T_ELSE bloco_codigo {
        sem_condicao($3, "if", POS(@1)); $$ = criarNo("IF_ELIFS_ELSE", 4, $3, $5, $6, $8); }
    ;

lista_elif:
    bloco_elif { $$ = $1; }
    | lista_elif bloco_elif { $$ = criarNo("Lista_Elif", 2, $1, $2); }
    ;

bloco_elif:
    T_ELIF T_OPEN_PAREN expressao T_CLOSE_PAREN bloco_codigo {
        sem_condicao($3, "elif", POS(@1)); $$ = criarNo("ELIF", 2, $3, $5); }
    ;

estrutura_while:
    T_WHILE T_OPEN_PAREN expressao T_CLOSE_PAREN bloco_codigo {
        sem_condicao($3, "while", POS(@1)); $$ = criarNo("WHILE", 2, $3, $5); }
    ;

estrutura_for:
    T_FOR T_OPEN_PAREN atribuicao T_SEMICOLON expressao T_SEMICOLON atribuicao T_CLOSE_PAREN bloco_codigo {
        sem_condicao($5, "for", POS(@1)); $$ = criarNo("FOR", 4, $3, $5, $7, $9);
    }
    ;

comando_io:
    T_PRINT T_OPEN_PAREN T_VAL_STRING T_COMMA lista_argumentos T_CLOSE_PAREN T_SEMICOLON {
        sem_io(0, $3, $5, POS(@1)); $$ = criarNo("PRINT", 2, criarNoFolha($3), $5); free($3); }
    | T_PRINT T_OPEN_PAREN T_VAL_STRING T_CLOSE_PAREN T_SEMICOLON {
        sem_io(0, $3, NULL, POS(@1)); $$ = criarNo("PRINT", 1, criarNoFolha($3)); free($3); }
    | T_READ T_OPEN_PAREN T_VAL_STRING T_COMMA lista_argumentos T_CLOSE_PAREN T_SEMICOLON {
        sem_io(1, $3, $5, POS(@1)); $$ = criarNo("READ", 2, criarNoFolha($3), $5); free($3); }
    ;

/* ---------------------------------------------------------------
 * RETURN - confere com o tipo de retorno da funcao (atributo herdado)
 * --------------------------------------------------------------- */
comando_return:
    T_RETURN expressao T_SEMICOLON { sem_return($2, POS(@1)); $$ = criarNo("RETURN", 1, $2); }
    | T_RETURN T_OPEN_PAREN expressao T_CLOSE_PAREN T_SEMICOLON { sem_return($3, POS(@1)); $$ = criarNo("RETURN", 1, $3); }
    | T_RETURN T_SEMICOLON { sem_return(NULL, POS(@1)); $$ = criarNoFolha("RETURN_VOID"); }
    ;

chamada_funcao:
    T_IDENTIFIER T_OPEN_PAREN lista_argumentos T_CLOSE_PAREN {
        $$ = criarNo("Call_Funcao", 2, criarNoFolha($1), $3);
        sem_chamada($$, $1, $3, POS(@1));
        free($1);
    }
    ;

/* lista de argumentos: no "Args" com um filho por argumento (lista plana) */
lista_argumentos:
    /* vazio */ { $$ = criarNo("Args", 0); }
    | expressao { $$ = criarNo("Args", 1, $1); }
    | lista_argumentos T_COMMA expressao { ast_adicionar_filho($1, $3); $$ = $1; }
    ;

/* ---------------------------------------------------------------
 * EXPRESSOES - cada regra sintetiza tipo / eh_lvalue / valor
 * --------------------------------------------------------------- */
expressao:
    valor_literal { $$ = $1; }
    | T_IDENTIFIER { $$ = criarNoFolha($1); sem_identificador($$, $1, POS(@1)); free($1); }
    | T_OP_POINTER expressao %prec UNARY { $$ = criarNo("OP_Ponteiro", 1, $2); sem_unario($$, OPC_PTR, $1, $2, POS(@1)); free($1); }
    | T_OP_LOGIC expressao %prec UNARY   { $$ = criarNo("OP_Nao", 1, $2);      sem_unario($$, OPC_LOG, $1, $2, POS(@1)); free($1); }
    | T_OP_BITWISE expressao %prec UNARY { $$ = criarNo("OP_Bitwise_Un", 1, $2); sem_unario($$, OPC_BIT, $1, $2, POS(@1)); free($1); }
    | T_OP_ADD expressao %prec UNARY     { $$ = criarNo("OP_Sinal", 1, $2);    sem_unario($$, OPC_ARIT, $1, $2, POS(@1)); free($1); }
    | expressao T_OP_ADD expressao      { $$ = criarNo("Operacao", 2, $1, $3);   sem_binario($$, OPC_ARIT, $2, $1, $3, POS(@2)); free($2); }
    | expressao T_OP_MUL expressao      { $$ = criarNo("Operacao", 2, $1, $3);   sem_binario($$, OPC_ARIT, $2, $1, $3, POS(@2)); free($2); }
    | expressao T_OP_POW expressao      { $$ = criarNo("Operacao", 2, $1, $3);   sem_binario($$, OPC_ARIT, $2, $1, $3, POS(@2)); free($2); }
    | expressao T_OP_RELATIONAL expressao { $$ = criarNo("Condicao", 2, $1, $3);   sem_binario($$, OPC_REL, $2, $1, $3, POS(@2)); free($2); }
    | expressao T_OP_LOGIC expressao    { $$ = criarNo("Comparacao", 2, $1, $3); sem_binario($$, OPC_LOG, $2, $1, $3, POS(@2)); free($2); }
    | expressao T_OP_BITWISE expressao  { $$ = criarNo("Bitwise", 2, $1, $3);    sem_binario($$, OPC_BIT, $2, $1, $3, POS(@2)); free($2); }
    | T_OPEN_PAREN expressao T_CLOSE_PAREN { $$ = $2; }
    | chamada_funcao { $$ = $1; }
    ;

valor_literal:
    T_VAL_INT    { $$ = criarNoFolha($1); sem_literal($$, TB_INT,    $1, POS(@1)); free($1); }
    | T_VAL_FLOAT  { $$ = criarNoFolha($1); sem_literal($$, TB_FLOAT,  $1, POS(@1)); free($1); }
    | T_VAL_CHAR   { $$ = criarNoFolha($1); sem_literal($$, TB_CHAR,   $1, POS(@1)); free($1); }
    | T_VAL_STRING { $$ = criarNoFolha($1); sem_literal($$, TB_STRING, $1, POS(@1)); free($1); }
    | T_VAL_BOOL   { $$ = criarNoFolha($1); sem_literal($$, TB_BOOL,   $1, POS(@1)); free($1); }
    ;

%%

void yyerror(const char *s) {
    erros_encontrados++;
    registrarErro("Sintatico", s, yylineno, coluna_token, yytext);
}
