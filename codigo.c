
#include "utils.h"

static int temporario;
static int rotulo;
static int usa_indice;

static void imprime_variavel(const NoAST *no)
{
    printf("%s@%d", no->nome, no->simbolo->escopo);
}

static int gera_expressao(const NoAST *no);

static int gera_indice(const NoAST *var)
{
    int indice = gera_expressao(var->filho[0]);
    printf("ifneg t%d goto indice_negativo\n", indice);
    usa_indice = 1;
    return indice;
}

static int gera_chamada(const NoAST *no)
{
    if (strcmp(no->nome, "input") == 0) {
        int destino = ++temporario;
        printf("t%d = input\n", destino);
        return destino;
    }
    if (strcmp(no->nome, "output") == 0) {
        int valor = gera_expressao(no->filho[0]);
        printf("output t%d\n", valor);
        return 0;
    }
    int quantidade = 0;
    for (const NoAST *arg = no->filho[0]; arg != NULL; arg = arg->proximo) {
        if (arg->tipo == AST_VARIAVEL && arg->filho[0] == NULL && arg->simbolo->declaracao->vetor) {
            printf("argref ");
            imprime_variavel(arg);
            putchar('\n');
        } else {
            int valor = gera_expressao(arg);
            printf("arg t%d\n", valor);
        }
        quantidade++;
    }
    int destino = 0;
    if (no->simbolo->declaracao->tipo_declarado == TIPO_INT) {
        destino = ++temporario;
        printf("t%d = ", destino);
    }
    printf("call %s, %d\n", no->nome, quantidade);
    return destino;
}

static int gera_expressao(const NoAST *no)
{
    switch (no->tipo) {
    case AST_NUMERO: {
        int destino = ++temporario;
        printf("t%d = %d\n", destino, no->numero);
        return destino;
    }
    case AST_VARIAVEL: {
        int indice = no->filho[0] ? gera_indice(no) : 0;
        int destino = ++temporario;
        printf("t%d = ", destino);
        imprime_variavel(no);
        if (indice) printf("[t%d]", indice);
        putchar('\n');
        return destino;
    }
    case AST_ATRIBUICAO: {
        const NoAST *var = no->filho[0];
        /* O endereco do destino e determinado antes de avaliar o lado direito. */
        int indice = var->filho[0] ? gera_indice(var) : 0;
        int valor = gera_expressao(no->filho[1]);
        imprime_variavel(var);
        if (indice) printf("[t%d]", indice);
        printf(" = t%d\n", valor);
        return valor;
    }
    case AST_OPERADOR: {
        int esq = gera_expressao(no->filho[0]);
        int dir = gera_expressao(no->filho[1]);
        int destino = ++temporario;
        printf("t%d = t%d %s t%d\n", destino, esq, no->operador, dir);
        return destino;
    }
    case AST_CHAMADA:
        return gera_chamada(no);
    default:
        abort();
    }
}

static void gera_declaracao(const NoAST *no, const char *categoria)
{
    printf("%s ", categoria);
    imprime_variavel(no);
    if (no->vetor && no->tipo != AST_PARAMETRO) printf("[%d]", no->numero);
    putchar('\n');
}

static void gera_comando(const NoAST *no)
{
    switch (no->tipo) {
    case AST_BLOCO:
        for (const NoAST *var = no->filho[0]; var != NULL; var = var->proximo)
            gera_declaracao(var, "local");
        for (const NoAST *cmd = no->filho[1]; cmd != NULL; cmd = cmd->proximo)
            gera_comando(cmd);
        break;
    case AST_IF: {
        int cond = gera_expressao(no->filho[0]);
        int falso = ++rotulo;
        printf("ifz t%d goto L%d\n", cond, falso);
        gera_comando(no->filho[1]);
        if (no->filho[2] != NULL) {
            int fim = ++rotulo;
            printf("goto L%d\nL%d:\n", fim, falso);
            gera_comando(no->filho[2]);
            printf("L%d:\n", fim);
        } else {
            printf("L%d:\n", falso);
        }
        break;
    }
    case AST_WHILE: {
        int inicio = ++rotulo;
        int fim = ++rotulo;
        printf("L%d:\n", inicio);
        int cond = gera_expressao(no->filho[0]);
        printf("ifz t%d goto L%d\n", cond, fim);
        gera_comando(no->filho[1]);
        printf("goto L%d\nL%d:\n", inicio, fim);
        break;
    }
    case AST_RETURN:
        if (no->filho[0] != NULL) {
            int valor = gera_expressao(no->filho[0]);
            printf("return t%d\n", valor);
        } else {
            puts("return");
        }
        break;
    case AST_VAZIO:
        break;
    default:
        gera_expressao(no);
    }
}

void gera_codigo(const NoAST *programa)
{
    for (const NoAST *no = programa->filho[0]; no != NULL; no = no->proximo) {
        if (no->tipo == AST_DECLARACAO) {
            gera_declaracao(no, "global");
        } else {
            printf("func %s\n", no->nome);
            for (const NoAST *p = no->filho[0]; p != NULL; p = p->proximo)
                gera_declaracao(p, p->vetor ? "paramref" : "param");
            gera_comando(no->filho[1]);
            puts("endfunc");
        }
    }
    if (usa_indice) puts("indice_negativo:\ntrap indice_negativo");
}
