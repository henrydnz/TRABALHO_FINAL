#include <stdio.h>
#include <stdlib.h>
#include "compiler.h"

extern int yyparse(void);
extern FILE* yyin;
extern ASTNode* raiz_programa;
extern TabelaHash* tabela_reservadas;

static FILE* abrir_saida(const char* caminho) {
    FILE* f = fopen(caminho, "w");
    if (!f) { fprintf(stderr, "ERRO: nao foi possivel criar '%s' (a pasta ../output existe?)\n", caminho); }
    return f;
}

int main(int argc, char **argv) {
    char nomeArquivo[100];
    char path[160];

    /* nome do arquivo: argumento da linha de comando ou digitado pelo usuario */
    if (argc > 1) snprintf(nomeArquivo, sizeof(nomeArquivo), "%s", argv[1]);
    else {
        printf("Digite o nome do arquivo fonte (ex: fonte1.txt): ");
        if (scanf("%99s", nomeArquivo) != 1) return 1;
    }

    snprintf(path, sizeof(path), "../fontes/%s", nomeArquivo);
    FILE *arquivo = fopen(path, "r");
    if (!arquivo) arquivo = fopen(nomeArquivo, "r");       /* tenta o nome como caminho direto */
    if (!arquivo) { printf("Erro ao abrir o arquivo %s.\n", path); return 1; }
    yyin = arquivo;

    FILE *f_ast = abrir_saida("../output/saida_arvore.txt");
    FILE *f_lex = abrir_saida("../output/saida_lexemas.txt");
    FILE *f_sym = abrir_saida("../output/saida_simbolos.txt");
    FILE *f_res = abrir_saida("../output/saida_reservadas.txt");
    FILE *f_err = abrir_saida("../output/saida_erros.txt");
    if (!f_ast || !f_lex || !f_sym || !f_res || !f_err) return 1;

    tabela_reservadas = iniciarTabelaHash();
    sem_iniciar();                                  /* tabela de simbolos + escopo global */

    printf("\nProcessando analise Lexica, Sintatica e Semantica...\n");
    yyparse();                                      /* a analise semantica ocorre durante o parsing */
    sem_finalizar();                                /* fecha escopos pendentes (avisos de variaveis nao usadas) */

    fprintf(f_lex, "=== Lexemas ===\n");
    imprimirListaTokens(f_lex);

    fprintf(f_sym, "=== Tabela de Simbolos (analise semantica) ===\n");
    ts_imprimir(f_sym);

    fprintf(f_res, "\n=== Palavras Reservadas ===\n");
    imprimirTabelaHash(tabela_reservadas, f_res);

    fprintf(f_ast, "=== Arvore Sintatica Anotada (tipo dos nos entre colchetes) ===\n");
    if (raiz_programa != NULL) imprimirArvore(raiz_programa, f_ast, 0);
    else fprintf(f_ast, "A Arvore Sintatica esta incompleta/vazia devido a erros sintaticos.\n");

    fprintf(f_err, "=== Relatorio de Erros e Avisos ===\n");
    imprimirListaErros(f_err);

    if (erros_encontrados + avisos_encontrados > 0) {
        printf("\n=== Relatorio de Erros e Avisos ===\n");
        imprimirListaErros(stdout);
    }

    fclose(f_ast);
    fclose(f_lex);
    fclose(f_sym);
    fclose(f_res);
    fclose(f_err);
    fclose(arquivo);

    if (erros_encontrados == 0) printf("\nPrograma compilado! (%d aviso(s))\n", avisos_encontrados);
    else printf("\nErro na compilacao: %d erro(s), %d aviso(s)!\n", erros_encontrados, avisos_encontrados);
    return erros_encontrados ? 1 : 0;
}
