#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "compiler.h"

static Escopo*  atual = NULL;
static int      contador_escopos = 0;
static Simbolo* hist_cabeca = NULL;
static Simbolo* hist_cauda  = NULL;

void ts_iniciar(void) {
    atual = NULL;
    contador_escopos = 0;
    ts_entrar_escopo("global");
}

Escopo* ts_escopo_atual(void) { return atual; }
int     ts_nivel_atual(void)  { return atual ? atual->nivel : -1; }

int ts_entrar_escopo(const char* nome) {
    Escopo* e = (Escopo*) calloc(1, sizeof(Escopo));
    e->id = contador_escopos++;
    e->nivel = atual ? atual->nivel + 1 : 0;
    e->pai = atual;
    if (nome) e->nome = strdup(nome);
    else { e->nome = (char*) malloc(24); snprintf(e->nome, 24, "bloco_%d", e->id); }
    atual = e;                  /* o Escopo nao e' liberado: simbolos guardam ponteiro para ele */
    return e->nivel;
}

void ts_sair_escopo(void) {
    if (atual && atual->pai) atual = atual->pai;
}

Simbolo* ts_avulso(const char* nome, CategoriaSimbolo cat, Tipo tipo, Pos pos) {
    Simbolo* s = (Simbolo*) calloc(1, sizeof(Simbolo));
    s->nome = strdup(nome);
    s->categoria = cat;
    s->tipo = tipo;
    s->pos = pos;
    s->escopo = atual;
    return s;
}

Simbolo* ts_buscar_local(const char* nome) {
    for (Simbolo* s = atual->primeiro; s; s = s->prox_escopo)
        if (strcmp(s->nome, nome) == 0) return s;
    return NULL;
}

Simbolo* ts_buscar(const char* nome) {
    for (Escopo* e = atual; e; e = e->pai)
        for (Simbolo* s = e->primeiro; s; s = s->prox_escopo)
            if (strcmp(s->nome, nome) == 0) return s;
    return NULL;
}

Simbolo* ts_declarar(const char* nome, CategoriaSimbolo cat, Tipo tipo, Pos pos) {
    if (ts_buscar_local(nome)) return NULL;
    Simbolo* s = ts_avulso(nome, cat, tipo, pos);
    if (!atual->primeiro) atual->primeiro = s; else atual->ultimo->prox_escopo = s;
    atual->ultimo = s;
    if (!hist_cabeca) hist_cabeca = s; else hist_cauda->prox_hist = s;
    hist_cauda = s;
    return s;
}

void ts_add_param(Simbolo* f, Tipo t) {
    f->params = (Tipo*) realloc(f->params, (f->n_params + 1) * sizeof(Tipo));
    f->params[f->n_params++] = t;
}

static const char* nome_categoria(CategoriaSimbolo c) {
    return c == SIM_VAR ? "variavel" : c == SIM_PARAM ? "parametro" : "funcao";
}

void ts_imprimir(FILE* f) {
    const char* linha = "==================================================================================================================";
    fprintf(f, "%s\n", linha);
    fprintf(f, "| %-14s| %-10s| %-14s| %-10s| %-3s | %-5s | %-4s | %-5s | %-26s |\n",
            "Nome", "Categoria", "Tipo", "Escopo", "Niv", "Linha", "Init", "Usada", "Parametros");
    fprintf(f, "%s\n", linha);
    for (Simbolo* s = hist_cabeca; s; s = s->prox_hist) {
        char params[96] = "-";
        if (s->categoria == SIM_FUNC) {
            params[0] = '\0';
            for (int i = 0; i < s->n_params; i++) {
                if (i) strncat(params, ", ", sizeof(params) - strlen(params) - 1);
                strncat(params, tipo_str(s->params[i]), sizeof(params) - strlen(params) - 1);
            }
            if (!s->n_params) strcpy(params, "(nenhum)");
        }
        fprintf(f, "| %-14s| %-10s| %-14s| %-10s| %-3d | %-5d | %-4s | %-5s | %-26s |\n",
                s->nome, nome_categoria(s->categoria), tipo_str(s->tipo), s->escopo->nome,
                s->escopo->nivel, s->pos.linha,
                s->categoria == SIM_FUNC ? "-" : (s->inicializada ? "sim" : "nao"),
                s->categoria == SIM_FUNC ? "-" : (s->usada ? "sim" : "nao"),
                params);
    }
    fprintf(f, "%s\n", linha);
}
