//
// Created by rique on 29/11/2026.
//

#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <ctype.h>

#include "compiler.h"

ASTNode* criarNo(const char* label, const int num_filhos, ...) {
    ASTNode* no = (ASTNode*) calloc(1, sizeof(ASTNode));

    no->label = strdup(label);
    no->num_filhos = num_filhos;

    if (num_filhos > 0) {
        no->filhos = (ASTNode**) malloc(num_filhos * sizeof(ASTNode*));
        va_list args;
        va_start(args, num_filhos);
        for (int i = 0; i < num_filhos; i++) no->filhos[i] = va_arg(args, ASTNode*);
        va_end(args);
    }

    return no;
}

ASTNode* criarNoFolha(const char* label) { return criarNo(label, 0); }

void ast_adicionar_filho(ASTNode* pai, ASTNode* filho) {
    pai->filhos = (ASTNode**) realloc(pai->filhos, (pai->num_filhos + 1) * sizeof(ASTNode*));
    pai->filhos[pai->num_filhos++] = filho;
}

void ast_anexar_rotulo(ASTNode* no, const char* extra) {
    const size_t n = strlen(no->label) + strlen(extra) + 4;
    char* novo = (char*) malloc(n);
    snprintf(novo, n, "%s (%s)", no->label, extra);
    free(no->label);
    no->label = novo;
}

void imprimirArvore(ASTNode* raiz, FILE* f, const int nivel) {
    if (!raiz) return;
    for (int i = 0; i < nivel; i++) fprintf(f, "  |   ");
    fprintf(f, "|-- %s", raiz->label);
    if (raiz->tipo.base != TB_NENHUM) {              /* anotacoes semanticas */
        fprintf(f, "  [%s", tipo_str(raiz->tipo));
        if (raiz->eh_const) fprintf(f, ", const=%g", raiz->valor);
        fprintf(f, "]");
    }
    fprintf(f, "\n");
    for (int i = 0; i < raiz->num_filhos; i++)
        imprimirArvore(raiz->filhos[i], f, nivel + 1);
}