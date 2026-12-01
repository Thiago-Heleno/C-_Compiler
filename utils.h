
#ifndef UTILS_H
#define UTILS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum { TIPO_INT, TIPO_VOID, TIPO_INT_ARRAY, TIPO_ERRO } Tipo;
typedef enum {
    AST_PROGRAMA, AST_DECLARACAO, AST_FUNCAO, AST_PARAMETRO, AST_BLOCO,
    AST_IF, AST_WHILE, AST_RETURN, AST_VAZIO, AST_ATRIBUICAO, AST_OPERADOR,
    AST_VARIAVEL, AST_CHAMADA, AST_NUMERO
} TipoNoAST;

typedef struct Simbolo Simbolo;
typedef struct NoAST {
    TipoNoAST tipo;
    Tipo tipo_declarado;
    int linha;
    int numero;              /* Constante inteira ou tamanho do vetor. */
    int constante;
    int vetor;
    int entre_parenteses;
    char *nome;
    const char *operador;
    struct NoAST *filho[3];
    struct NoAST *proximo;
    struct NoAST *proximo_alocado;
    Simbolo *simbolo;
} NoAST;

typedef struct {
    NoAST *primeiro;
    NoAST *ultimo;
} ListaAST;

struct Simbolo {
    NoAST *declaracao;
    const char *funcao;
    int escopo;
    int bloco;
    Simbolo *prox;
};

static inline void *aloca(size_t tamanho)
{
    void *p = calloc(1, tamanho);
    if (p == NULL) {
        fprintf(stderr, "Erro ao alocar memoria.\n");
        exit(EXIT_FAILURE);
    }
    return p;
}

static inline const char *tipo_para_str(Tipo tipo)
{
    switch (tipo) {
    case TIPO_INT:       return "int";
    case TIPO_VOID:      return "void";
    case TIPO_INT_ARRAY: return "int[]";
    default:             return "erro";
    }
}

/* Funcoes da arvore sintatica abstrata (AST). Logica em ast.c. */
NoAST *novo_no(TipoNoAST tipo, int linha, NoAST *a, NoAST *b, NoAST *c);
NoAST *nova_declaracao(TipoNoAST classe, Tipo tipo, char *nome, int linha);
void imprime_ast(const NoAST *no, int indentacao);
void libera_ast(void);

/* Analise semantica e tabela de simbolos. Logica em semantica.c. */
int analisa_programa(NoAST *programa);
void imprime_lista(void);
void libera_lista(void);

/* Geracao do codigo intermediario de tres enderecos (TAC). Logica em codigo.c. */
void gera_codigo(const NoAST *programa);

#endif
