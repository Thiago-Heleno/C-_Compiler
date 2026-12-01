
#include "utils.h"

/* Inclui tambem nos que o parser descartou ao recuperar um erro. */
static NoAST *nos_alocados = NULL;

NoAST *novo_no(TipoNoAST tipo, int linha, NoAST *a, NoAST *b, NoAST *c)
{
    NoAST *no = aloca(sizeof *no);
    no->tipo = tipo;
    no->linha = linha;
    no->filho[0] = a;
    no->filho[1] = b;
    no->filho[2] = c;
    no->proximo_alocado = nos_alocados;
    nos_alocados = no;
    return no;
}

NoAST *nova_declaracao(TipoNoAST classe, Tipo tipo, char *nome, int linha)
{
    NoAST *no = novo_no(classe, linha, NULL, NULL, NULL);
    no->tipo_declarado = tipo;
    no->nome = nome;
    return no;
}

void imprime_ast(const NoAST *no, int indentacao)
{
    for (; no != NULL; no = no->proximo) {
        printf("%*s", indentacao, "");
        switch (no->tipo) {
        case AST_PROGRAMA: puts("programa"); break;
        case AST_BLOCO: puts("bloco"); break;
        case AST_IF: puts("if"); break;
        case AST_WHILE: puts("while"); break;
        case AST_RETURN: puts("return"); break;
        case AST_VAZIO: puts(";"); break;
        case AST_ATRIBUICAO: puts("="); break;
        case AST_OPERADOR: puts(no->operador); break;
        case AST_NUMERO: printf("%d\n", no->numero); break;
        case AST_VARIAVEL:
            printf("%s%s\n", no->filho[0] ? "indice " : "", no->nome);
            break;
        case AST_CHAMADA: printf("chamada %s\n", no->nome); break;
        case AST_FUNCAO:
            printf("funcao %s %s\n", tipo_para_str(no->tipo_declarado), no->nome);
            break;
        case AST_PARAMETRO:
        case AST_DECLARACAO:
            printf("%s %s %s", no->tipo == AST_PARAMETRO ? "parametro" : "declaracao",
                   tipo_para_str(no->tipo_declarado), no->nome);
            if (no->vetor) {
                if (no->tipo == AST_PARAMETRO) printf("[]");
                else printf("[%d]", no->numero);
            }
            putchar('\n');
            break;
        }
        for (int i = 0; i < 3; i++) {
            imprime_ast(no->filho[i], indentacao + 2);
        }
    }
}

void libera_ast(void)
{
    while (nos_alocados != NULL) {
        NoAST *no = nos_alocados;
        nos_alocados = no->proximo_alocado;
        free(no->nome);
        free(no);
    }
}
