#include "compiler.h"

#include <stdlib.h>
#include <string.h>

int erros_encontrados = 0;
int avisos_encontrados = 0;

static ErrorNode* cabeca_erros = NULL;
static ErrorNode* cauda_erros = NULL;

static void inserirErroOrdenado(ErrorNode* n, const int linha, const int coluna) {
    ErrorNode** pp = &cabeca_erros;

    while (*pp && ((*pp)->linha < linha || ((*pp)->linha == linha && (*pp)->coluna <= coluna)))
        pp = &(*pp)->prox;

    n->prox = *pp;
    *pp = n;

    if (!n->prox) cauda_erros = n;
}

void registrarErro(const char* tipo, const char* mensagem, const int linha, const int coluna, const char* token) {
    ErrorNode* n = (ErrorNode*) malloc(sizeof(ErrorNode));
    n->tipo = strdup(tipo);
    n->mensagem = strdup(mensagem);
    n->linha = linha;
    n->coluna = coluna;
    n->token = strdup(token);
    n->prox = NULL;

    inserirErroOrdenado(n, linha, coluna);
}

void imprimirListaErros(FILE* f) {
    if (!cabeca_erros) {
        fprintf(f, "Nenhum erro encontrado durante a compilacao.\n");
        return;
    }

    const ErrorNode* atual = cabeca_erros;

    while (atual) {
        fprintf(f, "--------------------------------------------------\n");
        fprintf(f, "Tipo Erro    : %s\n", atual->tipo);
        fprintf(f, "Localizacao  : Linha %d, Coluna %d\n", atual->linha, atual->coluna);
        fprintf(f, "Token Gerador: '%s'\n", atual->token);
        fprintf(f, "Motivo       : %s\n", atual->mensagem);
        atual = atual->prox;
    }
    fprintf(f, "--------------------------------------------------\n");
}