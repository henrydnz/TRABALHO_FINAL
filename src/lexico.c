#include "compiler.h"

#include <stdlib.h>
#include <string.h>

TabelaHash* iniciarTabelaHash() {
    TabelaHash* th = (TabelaHash*) malloc(sizeof(TabelaHash));
    for (int i = 0; i < TAMANHO_TABELA; i++) {
        th->tabela[i] = NULL;
    }
    return th;
}

int funcaoHash(const char* lexema) {
    size_t hash = 5381;
    unsigned char c;
    while((c=(unsigned char)*lexema++)) hash=((hash<<5)+hash)+c;
    return hash%TAMANHO_TABELA;
}

void inserirToken(TabelaHash* th, const ClasseToken classe, const char *lexema, const int linha) {
    const int indice = funcaoHash(lexema);
    Node* n = (Node*) malloc(sizeof(Node));
    n->classe = classe;
    n->lexema = strdup(lexema);
    n->linha = linha;
    n->prox = th->tabela[indice];
    th->tabela[indice] = n;
}

char* pegarNomeClasse(const ClasseToken classe) {
    switch (classe) {
        case IDENTIFIER: return "IDENTIFIER"; case FUNC: return "FUNC"; case IF: return "IF";
        case ELIF: return "ELIF"; case ELSE: return "ELSE"; case WHILE: return "WHILE";
        case FOR: return "FOR"; case RETURN: return "RETURN"; case TYPE: return "TYPE";
        case OP_ATTRIBUTION: return "OP_ATTRIBUTION"; case OP_LOGIC: return "OP_LOGIC";
        case OP_ARITHMETIC: return "OP_ARITHMETIC"; case OP_RELATIONAL: return "OP_RELATIONAL";
        case OP_BITWISE: return "OP_BITWISE"; case OP_POINTER: return "OP_POINTER";
        case OP_TERNARY: return "OP_TERNARY"; case PRINT: return "PRINT"; case READ: return "READ";
        case INCLUDE: return "INCLUDE"; case KW_FUNC: return "KW_FUNC"; case KW_POINTER: return "KW_POINTER";
        default: return "OTHER";
    }
}

static void separador(FILE* f) {
    for(int i = 15+20+5+8+10; i; i--) fprintf(f, "=");
    fprintf(f,"\n");
}

void imprimirTabelaHash(const TabelaHash* th, FILE* f) {
    separador(f);
    fprintf(f, "| %-15s| %-20s| %-5s |\n", "Classe", "Lexema", "Linha");
    separador(f);
    for (int i = 0; i < TAMANHO_TABELA; i++) {
        Node* x = th->tabela[i];
        while (x) {
            fprintf(f, "| %-15s| %-20s| %-5d |\n", pegarNomeClasse(x->classe), x->lexema, x->linha);
            x = x->prox;
        }
    }
    separador(f);
}

static TokenNode* cabeca_tokens = NULL;
static TokenNode* cauda_tokens = NULL;

void registrarTokenLido(const char* classe, const char* lexema, const int linha, const int coluna) {
    TokenNode* n = (TokenNode*) malloc(sizeof(TokenNode));
    n->classe_nome = strdup(classe);
    n->lexema = strdup(lexema);
    n->linha = linha;
    n->coluna = coluna;
    n->prox = NULL;

    if(!cabeca_tokens) { cabeca_tokens = n; cauda_tokens = n; }
    else { cauda_tokens->prox = n; cauda_tokens = n; }
}

void imprimirListaTokens(FILE* f) {
    separador(f);
    fprintf(f, "| %-15s| %-20s| %-5s | %-6s |\n", "Classe_Lexica", "Lexema LIDO", "Linha", "Coluna");
    separador(f);
    const TokenNode* atual = cabeca_tokens;
    while(atual) {
        fprintf(f, "| %-15s| %-20s| %-5d | %-6d |\n", atual->classe_nome, atual->lexema, atual->linha, atual->coluna);
        atual = atual->prox;
    }
    separador(f);
}
