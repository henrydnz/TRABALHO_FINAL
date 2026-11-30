#ifndef TRABALHO_FINAL_COMPILER_H
#define TRABALHO_FINAL_COMPILER_H

#include <stdio.h>

/*
 * erros.c
 */

typedef struct { int linha; int coluna; } Pos;

typedef struct errorNode {
    char* tipo;
    char* mensagem;
    int linha;
    int coluna;
    char* token;
    struct errorNode *prox;
} ErrorNode;

extern int erros_encontrados;
extern int avisos_encontrados;

void registrarErro(const char* tipo, const char* mensagem, int linha, int coluna, const char* token);
void imprimirListaErros(FILE* f);

/*
 * tipos.c
 */

#define COMPAT_NAO    0
#define COMPAT_OK     1

typedef enum {
    TB_NENHUM = 0,  // nao eh expressao
    TB_ERRO,
    TB_VOID, TB_BOOL, TB_CHAR,
    TB_INT, TB_LONG, TB_FLOAT, TB_DOUBLE,
    TB_STRING, TB_STRUCT
} TipoBase;

typedef struct {
    TipoBase base;
    int ptr;        // 0 -> val; 1-> pointer;
} Tipo;

Tipo tipo_novo(TipoBase base, int ptr);
Tipo tipo_de_nome(const char* nome);
const char* tipo_str(Tipo t);

int  tipo_igual(Tipo a, Tipo b);
int  tipo_eh_erro(Tipo t);
int  tipo_eh_void(Tipo t);
int  tipo_eh_numerico(Tipo t);    // int, long, float, double (no ptr)
int  tipo_eh_inteiro(Tipo t);     // int, long
int  tipo_eh_ordenavel(Tipo t);   // numerico ou char
Tipo tipo_promover(Tipo a, Tipo b);              // resultado de a OP b numerico
int  tipo_atribuivel(Tipo destino, Tipo origem); // COMPAT_*

/*
 * simbolos.c
 */

typedef enum { SIM_VAR, SIM_PARAM, SIM_FUNC } CategoriaSimbolo;

typedef struct Escopo {
    int id;
    int nivel;                   /* 0 = global */
    char* nome;                  /* "global", nome da funcao ou "bloco_N" */
    struct Escopo* pai;
    struct Simbolo* primeiro;
    struct Simbolo* ultimo;
} Escopo;

typedef struct Simbolo {
    char* nome;
    CategoriaSimbolo categoria;
    Tipo tipo;                   /* variavel/parametro: seu tipo; funcao: tipo de retorno */
    Pos pos;                     /* onde foi declarado */
    Escopo* escopo;

    int inicializada;            /* recebeu valor? (declaracao com '=', atribuicao, read, parametro) */
    int usada;                   /* foi lida em alguma expressao? */

    int n_params;                /* so para funcoes */
    Tipo* params;

    struct Simbolo* prox_escopo; /* lista dentro do escopo */
    struct Simbolo* prox_hist;   /* lista historica */
} Simbolo;

void     ts_iniciar(void);
Escopo*  ts_escopo_atual(void);
int      ts_nivel_atual(void);
int      ts_entrar_escopo(const char* nome);
void     ts_sair_escopo(void);

Simbolo* ts_declarar(const char* nome, CategoriaSimbolo cat, Tipo tipo, Pos pos); /* NULL se ja existe no escopo atual */
Simbolo* ts_avulso(const char* nome, CategoriaSimbolo cat, Tipo tipo, Pos pos);   /* simbolo fora da tabela (p/ recuperar de redeclaracao) */
Simbolo* ts_buscar_local(const char* nome);
Simbolo* ts_buscar(const char* nome);          /* do escopo atual ate o global */
void     ts_add_param(Simbolo* funcao, Tipo t);

void     ts_imprimir(FILE* f);

/*
 * ast.c
 */

typedef struct ASTNode {
    char* label;
    struct ASTNode** filhos;
    int num_filhos;

    Tipo tipo;
    int eh_lvalue;
    int eh_const;
    double valor;
    struct Simbolo* simbolo;
    Pos pos;
} ASTNode;

ASTNode* criarNo(const char* label, int num_filhos, ...);
ASTNode* criarNoFolha(const char* label);
void ast_adicionar_filho(ASTNode* pai, ASTNode* filho);
void ast_anexar_rotulo(ASTNode* no, const char* extra);   /* "Operacao" -> "Operacao (+)" */
void imprimirArvore(ASTNode* raiz, FILE* f, int nivel);

/*
 * lexico.c
 */

// tamanho tabela hash do analisador lexico
#define TAMANHO_TABELA 53

typedef enum {
    IDENTIFIER, FUNC, IF, ELIF, ELSE, WHILE, FOR, RETURN, TYPE,
    OP_ATTRIBUTION, OP_LOGIC, OP_ARITHMETIC, OP_RELATIONAL, OP_BITWISE, OP_POINTER, OP_TERNARY,
    OPEN_BRACKETS, CLOSE_BRACKETS, OPEN_PAREN, CLOSE_PAREN, SEMICOLON, COMMA,
    VAL_CHAR, VAL_STRING, VAL_INT, VAL_FLOAT, VAL_BOOL,
    WRONG_CHAR, WRONG_STR, WRONG_OP, WRONG_ID, ERRONEOUS,
    PRINT, READ, INCLUDE, KW_FUNC, KW_POINTER
} ClasseToken;

typedef struct node {
    char *lexema;
    ClasseToken classe;
    int linha;
    struct node *prox;
} Node;

typedef struct tabelaHash {
    Node* tabela[TAMANHO_TABELA];
} TabelaHash;

typedef struct tokenNode {
    char* classe_nome;
    char* lexema;
    int linha;
    int coluna;
    struct tokenNode *prox;
} TokenNode;

TabelaHash* iniciarTabelaHash();
int funcaoHash(const char* lexema);
void inserirToken(TabelaHash* th, ClasseToken classe, const char *lexema, int linha);
char* pegarNomeClasse(ClasseToken classe);
void imprimirTabelaHash(const TabelaHash* th, FILE* f);

void registrarTokenLido(const char* classe, const char* lexema, int linha, int coluna);
void imprimirListaTokens(FILE* f);

/*
 * semantica.c
 */

typedef enum { OPC_ARIT, OPC_REL, OPC_LOG, OPC_BIT, OPC_PTR } CategoriaOp;

void sem_iniciar(void);
void sem_finalizar(void);

/* ---- escopos (atributo HERDADO: escopo/nivel corrente) */
int  sem_abrir_bloco(void);            /* devolve o nivel do novo escopo */
void sem_fechar_bloco(int nivel);
void sem_voltar_global(void);          /* usada na recuperacao de erros sintaticos */

/* ---- funcoes (atributo HERDADO: tipo de retorno esperado) */
void sem_inicio_funcao(const char* tipo_ret, const char* nome, Pos p);
void sem_param(const char* tipo, int eh_ptr, const char* nome, Pos p);
void sem_fim_funcao(void);

/* ---- declaracoes e atribuicoes */
void sem_declaracao(const char* tipo, int eh_ptr, const char* nome, const char* op, ASTNode* init, Pos p);
void sem_atribuicao(const char* nome, const char* op, ASTNode* expr, Pos p);
void sem_atribuicao_ptr(const char* op_ptr, const char* nome, const char* op, ASTNode* expr, Pos p);

/* ---- expressoes (atributos SINTETIZADOS: tipo, eh_lvalue, valor) */
void sem_literal(ASTNode* no, TipoBase base, const char* lexema, Pos p);
void sem_identificador(ASTNode* no, const char* nome, Pos p);
void sem_unario(ASTNode* no, CategoriaOp cat, const char* op, ASTNode* a, Pos p);
void sem_binario(ASTNode* no, CategoriaOp cat, const char* op, ASTNode* a, ASTNode* b, Pos p);
void sem_chamada(ASTNode* no, const char* nome, const ASTNode* args, Pos p);

/* ---- comandos */
void sem_condicao(ASTNode* expr, const char* estrutura, Pos p);
void sem_return(ASTNode* expr, Pos p);                       /* expr == NULL => "return;" */
void sem_io(int eh_read, const char* fmt, const ASTNode* args, Pos p);   /* args == NULL => sem argumentos */

#endif //TRABALHO_FINAL_COMPILER_H
