#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>

#include "compiler.h"

#define OP_DEREF "$" // ($ <- quero o 'valor')
#define OP_ADDR  "@" // (@ <- endereco como em e-mail)

// categorias de tipo de erro
#define E_NAO_DECL  "Identificador nao declarado"
#define E_REDECL    "Redeclaracao"
#define E_DECL      "Declaracao invalida"
#define E_TIPOS     "Tipos incompativeis"
#define E_OPERACAO  "Operacao invalida"
#define E_CHAMADA   "Chamada de funcao invalida"
#define E_RETORNO   "Retorno invalido"
#define E_CONDICAO  "Condicao invalida"
#define E_DIV_ZERO  "Divisao por zero"
#define E_PONTEIRO  "Uso invalido de ponteiro"

/* ---- atributos HERDADOS mantidos como contexto da analise ---- */
static Simbolo* funcao_atual = NULL;   /* funcao cujo corpo esta sendo analisado */
static int      funcao_tem_return = 0;

static int usar_valor(ASTNode* n);     /* definida mais abaixo */

/* ============================================================
 * Relato de erros e avisos
 * ============================================================ */
static void relatar(const char* tipo, Pos p, const char* token, const char* fmt, va_list ap) {
    char msg[300];
    vsnprintf(msg, sizeof(msg), fmt, ap);
    registrarErro(tipo, msg, p.linha, p.coluna, token ? token : "");
}

static void erro_sem(Pos p, const char* categoria, const char* token, const char* fmt, ...) {
    char tipo[96];
    snprintf(tipo, sizeof(tipo), "Semantico - %s", categoria);
    va_list ap; va_start(ap, fmt);
    relatar(tipo, p, token, fmt, ap);
    va_end(ap);
    erros_encontrados++;
}

static void aviso_sem(Pos p, const char* token, const char* fmt, ...) {
    va_list ap; va_start(ap, fmt);
    relatar("Aviso (semantico)", p, token, fmt, ap);
    va_end(ap);
    avisos_encontrados++;
}

static int eh_op(const char* op, const char* s) { return strcmp(op, s) == 0; }

/* ============================================================
 * Escopos
 * ============================================================ */
static void sair_escopo_com_avisos(void) {
    Escopo* e = ts_escopo_atual();
    if (e->nivel > 0)
        for (Simbolo* s = e->primeiro; s; s = s->prox_escopo)
            if (s->categoria == SIM_VAR && !s->usada)
                aviso_sem(s->pos, s->nome, "variavel '%s' declarada mas nunca lida", s->nome);
    ts_sair_escopo();
}

void sem_iniciar(void) {
    ts_iniciar();
    funcao_atual = NULL;
    funcao_tem_return = 0;
}

void sem_finalizar(void) { sem_voltar_global(); }

int sem_abrir_bloco(void) { return ts_entrar_escopo(NULL); }

void sem_fechar_bloco(int nivel) {
    while (ts_nivel_atual() >= nivel && ts_nivel_atual() > 0) sair_escopo_com_avisos();
}

void sem_voltar_global(void) {
    while (ts_nivel_atual() > 0) sair_escopo_com_avisos();
    funcao_atual = NULL;
}

/* ============================================================
 * Funcoes
 * ============================================================ */
void sem_inicio_funcao(const char* tipo_ret, const char* nome, Pos p) {
    sem_voltar_global();
    Tipo ret = tipo_de_nome(tipo_ret);
    Simbolo* s = ts_declarar(nome, SIM_FUNC, ret, p);
    if (!s) {
        Simbolo* ant = ts_buscar_local(nome);
        erro_sem(p, E_REDECL, nome, "'%s' ja foi declarado neste escopo (linha %d)", nome, ant->pos.linha);
        s = ts_avulso(nome, SIM_FUNC, ret, p);
    }
    s->inicializada = 1;
    funcao_atual = s;
    funcao_tem_return = 0;
    ts_entrar_escopo(nome);          /* parametros e corpo vivem neste escopo */
}

void sem_param(const char* tipo, int eh_ptr, const char* nome, Pos p) {
    Tipo t = tipo_de_nome(tipo);
    t.ptr = eh_ptr ? 1 : 0;
    if (tipo_eh_void(t))
        erro_sem(p, E_DECL, nome, "parametro '%s' nao pode ser do tipo void", nome);
    Simbolo* s = ts_declarar(nome, SIM_PARAM, t, p);
    if (!s) erro_sem(p, E_REDECL, nome, "parametro '%s' duplicado", nome);
    else { s->inicializada = 1; s->usada = 1; }
    if (funcao_atual) ts_add_param(funcao_atual, t);   /* a assinatura inclui o parametro mesmo se duplicado */
}

void sem_fim_funcao(void) {
    if (funcao_atual && !tipo_eh_void(funcao_atual->tipo) && !funcao_tem_return)
        erro_sem(funcao_atual->pos, E_RETORNO, funcao_atual->nome,
                 "funcao '%s' retorna %s mas nao possui nenhum comando return",
                 funcao_atual->nome, tipo_str(funcao_atual->tipo));
    sem_voltar_global();
}

void sem_return(ASTNode* e, Pos p) {
    funcao_tem_return = 1;
    if (!funcao_atual) return;
    Tipo ret = funcao_atual->tipo;
    if (!e) {
        if (!tipo_eh_void(ret))
            erro_sem(p, E_RETORNO, "return", "'return' sem valor em funcao '%s' que retorna %s",
                     funcao_atual->nome, tipo_str(ret));
        return;
    }
    if (!usar_valor(e)) return;
    if (tipo_eh_void(ret)) {
        erro_sem(p, E_RETORNO, "return", "funcao '%s' e' void e nao pode retornar valor", funcao_atual->nome);
        return;
    }
       if (tipo_atribuivel(ret, e->tipo) == COMPAT_NAO)
        erro_sem(p, E_RETORNO, "return", "funcao '%s' retorna %s, mas a expressao e' %s",
                 funcao_atual->nome, tipo_str(ret), tipo_str(e->tipo));
}

/* ============================================================
 * Uso de valores
 *   - rejeita void
 *   - avisa leitura de variavel ainda nao inicializada
 * Devolve 0 se o operando e' invalido (ja reportado -> nao cascatear).
 * ============================================================ */
static int usar_valor(ASTNode* n) {
    if (tipo_eh_erro(n->tipo)) return 0;
    if (tipo_eh_void(n->tipo)) {
        erro_sem(n->pos, E_TIPOS, n->simbolo ? n->simbolo->nome : n->label,
                 "expressao do tipo void nao pode ser usada como valor");
        n->tipo = tipo_novo(TB_ERRO, 0);
        return 0;
    }
    if (n->eh_lvalue && n->simbolo && !n->simbolo->inicializada) {
        aviso_sem(n->pos, n->simbolo->nome, "variavel '%s' lida antes de receber valor", n->simbolo->nome);
        n->simbolo->inicializada = 1;          /* avisa uma vez so */
    }
    return 1;
}

/* ============================================================
 * Declaracoes e atribuicoes
 * ============================================================ */
static void checar_atrib(Tipo dest, const char* op, ASTNode* e, Pos p, const char* alvo) {
    if (tipo_eh_erro(e->tipo)) return;
    if (eh_op(op, "=")) {
        if (tipo_atribuivel(dest, e->tipo) == COMPAT_NAO)
            erro_sem(p, E_TIPOS, alvo, "nao e' possivel atribuir %s a '%s' (tipo %s)",
                     tipo_str(e->tipo), alvo, tipo_str(dest));
        return;
    }
    /* atribuicao composta: += -= *= /= */
    if (op[0] == '+' && dest.ptr == 0 && dest.base == TB_STRING && e->tipo.ptr == 0 && e->tipo.base == TB_STRING)
        return;
    if (!tipo_eh_numerico(dest) || !tipo_eh_numerico(e->tipo)) {
        erro_sem(p, E_OPERACAO, op, "operador '%s' exige operandos numericos (encontrado %s e %s)",
                 op, tipo_str(dest), tipo_str(e->tipo));
        return;
    }
    if (op[0] == '/' && e->eh_const && e->valor == 0)
        erro_sem(p, E_DIV_ZERO, op, "divisao por zero em '%s'", op);
}

void sem_declaracao(const char* tipo, int eh_ptr, const char* nome, const char* op, ASTNode* init, Pos p) {
    Tipo t = tipo_de_nome(tipo);
    t.ptr = eh_ptr ? 1 : 0;
    if (tipo_eh_void(t)) {
        erro_sem(p, E_DECL, nome, "variavel '%s' nao pode ser do tipo void", nome);
        t = tipo_novo(TB_ERRO, 0);
    }
    Simbolo* s = ts_declarar(nome, SIM_VAR, t, p);
    if (!s) {
        Simbolo* ant = ts_buscar_local(nome);
        erro_sem(p, E_REDECL, nome, "'%s' ja foi declarado neste escopo (linha %d)", nome, ant->pos.linha);
    }
    if (!init) return;

    if (!eh_op(op, "="))
        erro_sem(p, E_DECL, op, "a inicializacao de '%s' deve usar '=' (encontrado '%s')", nome, op);
    if (usar_valor(init) && !tipo_eh_erro(t))
        checar_atrib(t, "=", init, p, nome);
    if (s) s->inicializada = 1;
}

void sem_atribuicao(const char* nome, const char* op, ASTNode* e, Pos p) {
    Simbolo* s = ts_buscar(nome);
    int ok = usar_valor(e);
    if (!s) {
        erro_sem(p, E_NAO_DECL, nome, "variavel '%s' nao foi declarada", nome);
        return;
    }
    if (s->categoria == SIM_FUNC) {
        erro_sem(p, E_TIPOS, nome, "'%s' e' uma funcao e nao pode receber atribuicao", nome);
        return;
    }
    if (ok) {
        if (!eh_op(op, "=") && !s->inicializada)
            aviso_sem(p, nome, "variavel '%s' lida antes de receber valor (%s)", nome, op);
        checar_atrib(s->tipo, op, e, p, nome);
    }
    s->inicializada = 1;
}

void sem_atribuicao_ptr(const char* op_ptr, const char* nome, const char* op, ASTNode* e, Pos p) {
    Simbolo* s = ts_buscar(nome);
    int ok = usar_valor(e);
    if (eh_op(op_ptr, OP_ADDR)) {
        erro_sem(p, E_PONTEIRO, op_ptr, "nao e' possivel atribuir ao endereco '%s%s'", op_ptr, nome);
        return;
    }
    if (!s) {
        erro_sem(p, E_NAO_DECL, nome, "variavel '%s' nao foi declarada", nome);
        return;
    }
    if (s->categoria == SIM_FUNC || s->tipo.ptr == 0) {
        if (!tipo_eh_erro(s->tipo))
            erro_sem(p, E_PONTEIRO, nome, "'%s' nao e' ponteiro (tipo %s); operador '%s' invalido",
                     nome, tipo_str(s->tipo), op_ptr);
        return;
    }
    if (!s->inicializada)
        aviso_sem(p, nome, "ponteiro '%s' usado antes de receber valor", nome);
    s->inicializada = 1;
    if (ok) checar_atrib(tipo_novo(s->tipo.base, s->tipo.ptr - 1), op, e, p, nome);
}

/* ============================================================
 * Expressoes - atributos sintetizados
 * ============================================================ */
void sem_literal(ASTNode* no, TipoBase base, const char* lexema, Pos p) {
    no->pos = p;
    no->tipo = tipo_novo(base, 0);
    if (base == TB_INT || base == TB_FLOAT) {
        no->eh_const = 1;
        no->valor = strtod(lexema, NULL);
        if (base == TB_INT && no->valor > 2147483647.0) no->tipo = tipo_novo(TB_LONG, 0);
    }
}

void sem_identificador(ASTNode* no, const char* nome, Pos p) {
    no->pos = p;
    no->tipo = tipo_novo(TB_ERRO, 0);
    Simbolo* s = ts_buscar(nome);
    if (!s) {
        erro_sem(p, E_NAO_DECL, nome, "identificador '%s' nao foi declarado", nome);
        return;
    }
    s->usada = 1;
    if (s->categoria == SIM_FUNC) {
        erro_sem(p, E_TIPOS, nome, "funcao '%s' usada como variavel (faltam parenteses?)", nome);
        return;
    }
    no->simbolo = s;
    no->tipo = s->tipo;
    no->eh_lvalue = 1;
}

void sem_unario(ASTNode* no, CategoriaOp cat, const char* op, ASTNode* a, Pos p) {
    no->pos = p;
    no->tipo = tipo_novo(TB_ERRO, 0);
    ast_anexar_rotulo(no, op);

    if (cat == OPC_PTR && eh_op(op, OP_ADDR)) {              /* $x : endereco */
        if (tipo_eh_erro(a->tipo)) return;
        if (!a->eh_lvalue) {
            erro_sem(p, E_PONTEIRO, op, "operador '%s' exige uma variavel como operando", op);
            return;
        }
        no->tipo = tipo_novo(a->tipo.base, a->tipo.ptr + 1);
        no->simbolo = a->simbolo;
        return;
    }
    if (!usar_valor(a)) return;
    Tipo t = a->tipo;

    switch (cat) {
    case OPC_PTR:                                            /* @p : desreferencia */
        if (t.ptr == 0) {
            erro_sem(p, E_PONTEIRO, op, "operador '%s' exige ponteiro, mas o operando e' %s", op, tipo_str(t));
            return;
        }
        no->tipo = tipo_novo(t.base, t.ptr - 1);
        no->eh_lvalue = 1;
        break;
    case OPC_ARIT:
        if (!eh_op(op, "+") && !eh_op(op, "-")) {
            erro_sem(p, E_OPERACAO, op, "operador '%s' nao e' unario", op);
        } else if (!tipo_eh_numerico(t)) {
            erro_sem(p, E_OPERACAO, op, "operador unario '%s' exige operando numerico, encontrado %s", op, tipo_str(t));
        } else {
            no->tipo = t;
            if (a->eh_const) { no->eh_const = 1; no->valor = eh_op(op, "-") ? -a->valor : a->valor; }
        }
        break;
    case OPC_LOG:
        if (!(eh_op(op, "NOT") || eh_op(op, "not"))) {
            erro_sem(p, E_OPERACAO, op, "operador '%s' e' binario e foi usado como unario", op);
        } else if (t.ptr != 0 || t.base != TB_BOOL) {
            erro_sem(p, E_OPERACAO, op, "'%s' exige operando bool, encontrado %s", op, tipo_str(t));
        } else {
            no->tipo = t;
        }
        break;
    case OPC_BIT:
        if (!eh_op(op, "bnot")) {
            erro_sem(p, E_OPERACAO, op, "operador '%s' e' binario e foi usado como unario", op);
        } else if (!tipo_eh_inteiro(t)) {
            erro_sem(p, E_OPERACAO, op, "'%s' exige operando inteiro, encontrado %s", op, tipo_str(t));
        } else {
            no->tipo = t;
        }
        break;
    default: break;
    }
}

void sem_binario(ASTNode* no, CategoriaOp cat, const char* op, ASTNode* a, ASTNode* b, Pos p) {
    no->pos = p;
    no->tipo = tipo_novo(TB_ERRO, 0);
    ast_anexar_rotulo(no, op);

    const int ok_a = usar_valor(a);
    const int ok_b = usar_valor(b);
    if (!ok_a || !ok_b) return;                 /* operando ja invalido: nao cascatear */
    const Tipo ta = a->tipo;
    const Tipo tb = b->tipo;

    switch (cat) {
    case OPC_ARIT: {
        if (eh_op(op, "+") && ta.ptr == 0 && tb.ptr == 0 && ta.base == TB_STRING && tb.base == TB_STRING) {
            no->tipo = ta;                      /* concatenacao */
            return;
        }
        if (!tipo_eh_numerico(ta) || !tipo_eh_numerico(tb)) {
            erro_sem(p, E_OPERACAO, op, "operador '%s' nao se aplica a %s e %s", op, tipo_str(ta), tipo_str(tb));
            return;
        }
        if (eh_op(op, "%") && !(tipo_eh_inteiro(ta) && tipo_eh_inteiro(tb))) {
            erro_sem(p, E_OPERACAO, op, "operador '%%' exige operandos inteiros, encontrado %s e %s",
                     tipo_str(ta), tipo_str(tb));
            return;
        }
        int divisao = eh_op(op, "/") || eh_op(op, "%");
        if (divisao && b->eh_const && b->valor == 0)
            erro_sem(p, E_DIV_ZERO, op, "divisao por zero (divisor constante igual a 0)");
        no->tipo = tipo_promover(ta, tb);
        if (a->eh_const && b->eh_const && !(divisao && b->valor == 0)) {      /* dobra de constantes */
            int inteiros = tipo_eh_inteiro(no->tipo);
            no->eh_const = 1;
            if      (eh_op(op, "+")) no->valor = a->valor + b->valor;
            else if (eh_op(op, "-")) no->valor = a->valor - b->valor;
            else if (eh_op(op, "*")) no->valor = a->valor * b->valor;
            else if (eh_op(op, "/")) no->valor = inteiros ? trunc(a->valor / b->valor) : a->valor / b->valor;
            else if (eh_op(op, "%")) no->valor = (double)((long long)a->valor % (long long)b->valor);
            else no->eh_const = 0;              /* '^' nao e' dobrado */
        }
        break;
    }
    case OPC_REL: {
        const int igualdade = eh_op(op, "==") || eh_op(op, "!=");
        int ok;
        if (igualdade) ok = (tipo_eh_numerico(ta) && tipo_eh_numerico(tb)) || tipo_igual(ta, tb);
        else           ok = (tipo_eh_numerico(ta) && tipo_eh_numerico(tb)) ||
                            (tipo_eh_ordenavel(ta) && tipo_igual(ta, tb));
        if (!ok) {
            erro_sem(p, E_OPERACAO, op, "nao e' possivel comparar %s com %s usando '%s'",
                     tipo_str(ta), tipo_str(tb), op);
            return;
        }
        no->tipo = tipo_novo(TB_BOOL, 0);
        break;
    }
    case OPC_LOG:
        if (eh_op(op, "NOT") || eh_op(op, "not")) {
            erro_sem(p, E_OPERACAO, op, "operador '%s' e' unario e foi usado como binario", op);
            return;
        }
        if (ta.ptr || tb.ptr || ta.base != TB_BOOL || tb.base != TB_BOOL) {
            erro_sem(p, E_OPERACAO, op, "operador '%s' exige operandos bool, encontrado %s e %s",
                     op, tipo_str(ta), tipo_str(tb));
            return;
        }
        no->tipo = tipo_novo(TB_BOOL, 0);
        break;
    case OPC_BIT:
        if (eh_op(op, "bnot")) {
            erro_sem(p, E_OPERACAO, op, "operador 'bnot' e' unario e foi usado como binario");
            return;
        }
        if (!tipo_eh_inteiro(ta) || !tipo_eh_inteiro(tb)) {
            erro_sem(p, E_OPERACAO, op, "operador '%s' exige operandos inteiros, encontrado %s e %s",
                     op, tipo_str(ta), tipo_str(tb));
            return;
        }
        no->tipo = tipo_promover(ta, tb);
        break;
    default: break;
    }
}

void sem_chamada(ASTNode* no, const char* nome, const ASTNode* args, const Pos p) {
    no->pos = p;
    no->tipo = tipo_novo(TB_ERRO, 0);
    ast_anexar_rotulo(no, nome);

    int validos[64];
    const int n = args->num_filhos;
    for (int i = 0; i < n; i++) {
        const int ok = usar_valor(args->filhos[i]);
        if (i < 64) validos[i] = ok;
    }

    Simbolo* s = ts_buscar(nome);
    if (!s) { erro_sem(p, E_NAO_DECL, nome, "funcao '%s' nao foi declarada", nome); return; }
    if (s->categoria != SIM_FUNC) {
        erro_sem(p, E_CHAMADA, nome, "'%s' e' %s e nao pode ser chamado como funcao", nome, tipo_str(s->tipo));
        return;
    }
    s->usada = 1;
    no->simbolo = s;
    no->tipo = s->tipo;                         /* tipo da chamada = tipo de retorno (mesmo com erro nos args) */

    if (n != s->n_params) {
        erro_sem(p, E_CHAMADA, nome, "funcao '%s' espera %d argumento(s), mas recebeu %d",
                 nome, s->n_params, n);
        return;
    }
    for (int i = 0; i < n; i++) {
        if (i < 64 && !validos[i]) continue;
        if (tipo_atribuivel(s->params[i], args->filhos[i]->tipo) == COMPAT_NAO)
            erro_sem(args->filhos[i]->pos, E_CHAMADA, nome, "argumento %d de '%s': esperado %s, recebido %s",
                     i + 1, nome, tipo_str(s->params[i]), tipo_str(args->filhos[i]->tipo));
    }
}

/* ============================================================
 * Comandos
 * ============================================================ */
void sem_condicao(ASTNode* e, const char* estrutura, const Pos p) {
    if (!usar_valor(e)) return;
    if (e->tipo.ptr != 0 || e->tipo.base != TB_BOOL)
        erro_sem(p, E_CONDICAO, estrutura, "a condicao do '%s' deve ser bool, mas a expressao e' %s",
                 estrutura, tipo_str(e->tipo));
}

void sem_io(const int eh_read, const char* fmt, const ASTNode* args, const Pos p) {
    (void)fmt; (void)p;
    const int n = args ? args->num_filhos : 0;
    for (int i = 0; i < n; i++) {
        ASTNode* a = args->filhos[i];
        if (eh_read) {
            if (a->simbolo && a->simbolo->categoria != SIM_FUNC)
                a->simbolo->inicializada = 1;
        } else {
            usar_valor(a);
        }
    }
}