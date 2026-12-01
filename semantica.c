
#include "utils.h"
#include <limits.h>

typedef struct Escopo {
    int id;
    const char *funcao;
    const struct Escopo *pai;
} Escopo;

static Simbolo cabeca;
static Simbolo *ultimo = &cabeca;
static int numero_escopo;
static int erros;

static void erro(const NoAST *no, const char *nome, const char *motivo)
{
    const char *categoria = "identificador";
    if (no->tipo == AST_OPERADOR || no->tipo == AST_ATRIBUICAO) categoria = "operador";
    if (no->tipo == AST_IF || no->tipo == AST_WHILE) categoria = "comando";
    fprintf(stderr, "ERRO SEMANTICO: %s \"%s\" - LINHA: %d (%s)\n",
            categoria, nome, no->linha, motivo);
    erros++;
}

static Tipo tipo_variavel(const NoAST *decl)
{
    return decl->vetor ? TIPO_INT_ARRAY : decl->tipo_declarado;
}

static Simbolo *busca_simbolo(const char *nome, int escopo)
{
    for (Simbolo *s = cabeca.prox; s != NULL; s = s->prox) {
        if (s->escopo == escopo && strcmp(s->declaracao->nome, nome) == 0)
            return s;
    }
    return NULL;
}

static void insere_simbolo(NoAST *decl, const Escopo *escopo)
{
    if (busca_simbolo(decl->nome, escopo->id) != NULL) {
        erro(decl, decl->nome, "declaracao duplicada no mesmo escopo");
        return;
    }
    Simbolo *novo = aloca(sizeof *novo);
    novo->declaracao = decl;
    novo->escopo = escopo->id;
    novo->funcao = escopo->funcao;
    novo->bloco = escopo->pai != NULL && escopo->pai->pai != NULL;
    ultimo->prox = novo;
    ultimo = novo;
    decl->simbolo = novo;
}

static Simbolo *busca_simbolo_visivel(NoAST *no, const Escopo *escopo)
{
    for (; escopo != NULL; escopo = escopo->pai) {
        Simbolo *s = busca_simbolo(no->nome, escopo->id);
        if (s != NULL) {
            no->simbolo = s;
            return s;
        }
    }
    erro(no, no->nome, "nao declarado neste ponto");
    return NULL;
}

static void declara_variavel(NoAST *no, const Escopo *escopo)
{
    if (no->tipo_declarado == TIPO_VOID)
        erro(no, no->nome, "variavel ou parametro nao pode ser void");
    if (no->tipo == AST_DECLARACAO && no->vetor && no->numero == 0)
        erro(no, no->nome, "tamanho do vetor deve ser positivo");
    insere_simbolo(no, escopo);
}

static Tipo verifica_expressao(NoAST *no, const Escopo *escopo);

/* Serve para diagnosticos. A AST e o codigo emitido conservam a operacao. */
static void calcula_constante(NoAST *no)
{
    if (!no->filho[0]->constante || !no->filho[1]->constante) return;
    long long a = no->filho[0]->numero, b = no->filho[1]->numero;
    const char *op = no->operador;
    long long valor;
    if      (strcmp(op, "+") == 0)  valor = a + b;
    else if (strcmp(op, "-") == 0)  valor = a - b;
    else if (strcmp(op, "*") == 0)  valor = a * b;
    else if (strcmp(op, "/") == 0)  valor = a / b;
    else if (strcmp(op, "<") == 0)  valor = a < b;
    else if (strcmp(op, "<=") == 0) valor = a <= b;
    else if (strcmp(op, ">") == 0)  valor = a > b;
    else if (strcmp(op, ">=") == 0) valor = a >= b;
    else if (strcmp(op, "==") == 0) valor = a == b;
    else                            valor = a != b;
    if (valor >= INT_MIN && valor <= INT_MAX) {
        no->constante = 1;
        no->numero = (int)valor;
    }
}

static Tipo verifica_chamada(NoAST *no, const Escopo *escopo)
{
    Simbolo *s = busca_simbolo_visivel(no, escopo);
    NoAST *funcao = s ? s->declaracao : NULL;
    if (funcao != NULL && funcao->tipo != AST_FUNCAO) {
        erro(no, no->nome, "nao e uma funcao");
        funcao = NULL;
    }
    NoAST *param = funcao ? funcao->filho[0] : NULL;
    int excedente = 0;
    for (NoAST *arg = no->filho[0]; arg != NULL; arg = arg->proximo) {
        Tipo tipo = verifica_expressao(arg, escopo);
        if (param == NULL) {
            excedente = 1;
        } else {
            if (tipo != TIPO_ERRO && (tipo != tipo_variavel(param) ||
                (param->vetor && arg->entre_parenteses)))
                erro(arg, no->nome, "tipo de argumento incompativel com o parametro");
            param = param->proximo;
        }
    }
    if (funcao == NULL) return TIPO_ERRO;
    if (excedente || param != NULL)
        erro(no, no->nome, "quantidade de argumentos incorreta");
    return funcao->tipo_declarado;
}

static Tipo verifica_expressao(NoAST *no, const Escopo *escopo)
{
    switch (no->tipo) {
    case AST_NUMERO:
        no->constante = 1;
        return TIPO_INT;
    case AST_CHAMADA:
        return verifica_chamada(no, escopo);
    case AST_VARIAVEL: {
        Simbolo *s = busca_simbolo_visivel(no, escopo);
        if (no->filho[0] != NULL) {
            Tipo indice = verifica_expressao(no->filho[0], escopo);
            if (indice != TIPO_INT && indice != TIPO_ERRO)
                erro(no, no->nome, "indice deve ser inteiro");
            if (s != NULL && !s->declaracao->vetor)
                erro(no, no->nome, "nao e um vetor");
            return s != NULL && s->declaracao->vetor && indice == TIPO_INT ? TIPO_INT : TIPO_ERRO;
        }
        if (s == NULL) return TIPO_ERRO;
        if (s->declaracao->tipo == AST_FUNCAO) {
            erro(no, no->nome, "funcao usada como variavel");
            return TIPO_ERRO;
        }
        return tipo_variavel(s->declaracao);
    }
    case AST_OPERADOR:
    case AST_ATRIBUICAO: {
        Tipo esq = verifica_expressao(no->filho[0], escopo);
        Tipo dir = verifica_expressao(no->filho[1], escopo);
        const char *op = no->tipo == AST_ATRIBUICAO ? "=" : no->operador;
        if (esq == TIPO_ERRO || dir == TIPO_ERRO) return TIPO_ERRO;
        if (esq != TIPO_INT || dir != TIPO_INT) {
            erro(no, op, "operandos devem ser inteiros");
            return TIPO_ERRO;
        }
        if (strcmp(op, "/") == 0 && no->filho[1]->constante && no->filho[1]->numero == 0) {
            erro(no, op, "divisao por zero");
            return TIPO_ERRO;
        }
        if (no->tipo == AST_OPERADOR) calcula_constante(no);
        return TIPO_INT;
    }
    default:
        return TIPO_ERRO;
    }
}

static const Simbolo *variavel_comparada(const NoAST *cond, int *valor)
{
    if (cond->tipo != AST_OPERADOR) return NULL;

    const NoAST *var = cond->filho[0];
    const NoAST *literal = cond->filho[1];
    if (var->tipo == AST_NUMERO) {
        var = literal;
        literal = cond->filho[0];
    }
    if (var->tipo != AST_VARIAVEL || var->filho[0] != NULL ||
        literal->tipo != AST_NUMERO)
        return NULL;

    *valor = literal->numero;
    return var->simbolo;
}

static int condicoes_complementares(const NoAST *a, const NoAST *b)
{
    int valor_a, valor_b;
    const Simbolo *var_a = variavel_comparada(a, &valor_a);
    const Simbolo *var_b = variavel_comparada(b, &valor_b);
    if (var_a == NULL || var_a != var_b || valor_a != valor_b) return 0;

    return (strcmp(a->operador, "==") == 0 && strcmp(b->operador, "!=") == 0) ||
           (strcmp(a->operador, "!=") == 0 && strcmp(b->operador, "==") == 0);
}

/* Retorna 1 se o fluxo pode continuar e registra a condicao quando so a falha do if permite isso. */
static int verifica_comando(NoAST *no, const Escopo *escopo, const NoAST *funcao,
                            const NoAST **condicao);

static int verifica_bloco(NoAST *bloco, const Escopo *escopo, const NoAST *funcao)
{
    for (NoAST *var = bloco->filho[0]; var != NULL; var = var->proximo)
        declara_variavel(var, escopo);
    int continua = 1;
    const NoAST *condicao_anterior = NULL;
    for (NoAST *cmd = bloco->filho[1]; cmd != NULL; cmd = cmd->proximo) {
        const NoAST *condicao = NULL;
        int seguinte = verifica_comando(cmd, escopo, funcao, &condicao);
        if (!seguinte) continua = 0;
        if (condicao_anterior != NULL && condicao != NULL &&
            condicoes_complementares(condicao_anterior, condicao))
            continua = 0;
        condicao_anterior = condicao;
    }
    return continua;
}

static int verifica_comando(NoAST *no, const Escopo *escopo, const NoAST *funcao,
                            const NoAST **condicao)
{
    switch (no->tipo) {
    case AST_BLOCO: {
        Escopo bloco = {++numero_escopo, funcao->nome, escopo};
        return verifica_bloco(no, &bloco, funcao);
    }
    case AST_IF:
    case AST_WHILE: {
        NoAST *cond = no->filho[0];
        Tipo tipo = verifica_expressao(cond, escopo);
        if (tipo != TIPO_INT && tipo != TIPO_ERRO)
            erro(no, no->tipo == AST_IF ? "if" : "while", "condicao deve ser inteira");
        int segue_corpo = verifica_comando(no->filho[1], escopo, funcao, NULL);
        if (no->tipo == AST_WHILE)
            return !(cond->constante && cond->numero != 0);
        int segue_else = no->filho[2] ? verifica_comando(no->filho[2], escopo, funcao, NULL) : 1;
        if (cond->constante) return cond->numero ? segue_corpo : segue_else;
        if (condicao != NULL && tipo == TIPO_INT && !segue_corpo && no->filho[2] == NULL)
            *condicao = cond;
        return segue_corpo || segue_else;
    }
    case AST_RETURN: {
        NoAST *valor = no->filho[0];
        Tipo tipo = valor ? verifica_expressao(valor, escopo) : TIPO_VOID;
        if (funcao->tipo_declarado == TIPO_VOID && valor != NULL)
            erro(no, funcao->nome, "funcao void nao pode retornar expressao");
        if (funcao->tipo_declarado == TIPO_INT && tipo != TIPO_INT && tipo != TIPO_ERRO)
            erro(no, funcao->nome, "funcao int deve retornar um inteiro");
        return 0;
    }
    case AST_VAZIO:
        return 1;
    default:
        if (verifica_expressao(no, escopo) == TIPO_INT_ARRAY)
            erro(no, no->nome, "vetor sem indice fora de argumento de vetor");
        return 1;
    }
}

int analisa_programa(NoAST *programa)
{
    Escopo global = {0, NULL, NULL};
    static NoAST input = {.tipo = AST_FUNCAO, .tipo_declarado = TIPO_INT, .nome = "input"};
    static NoAST x = {.tipo = AST_PARAMETRO, .tipo_declarado = TIPO_INT, .nome = "x"};
    static NoAST output = {.tipo = AST_FUNCAO, .tipo_declarado = TIPO_VOID, .nome = "output", .filho = {&x}};
    insere_simbolo(&input, &global);
    insere_simbolo(&output, &global);

    NoAST *ultima = NULL;
    for (NoAST *no = programa->filho[0]; no != NULL; no = no->proximo) {
        ultima = no;
        if (no->tipo == AST_DECLARACAO) {
            declara_variavel(no, &global);
            continue;
        }
        /* A propria funcao ja esta visivel durante a analise do corpo. */
        insere_simbolo(no, &global);
        Escopo local = {++numero_escopo, no->nome, &global};
        for (NoAST *param = no->filho[0]; param != NULL; param = param->proximo)
            declara_variavel(param, &local);
        if (verifica_bloco(no->filho[1], &local, no) && no->tipo_declarado == TIPO_INT)
            erro(no, no->nome, "funcao int pode terminar sem retornar um inteiro");
    }
    if (ultima == NULL || ultima->tipo != AST_FUNCAO || strcmp(ultima->nome, "main") != 0 ||
        ultima->tipo_declarado != TIPO_VOID || ultima->filho[0] != NULL)
        erro(ultima ? ultima : programa, "main", "a ultima declaracao deve ser void main(void)");
    return erros == 0;
}

void imprime_lista(void)
{
    puts("\n---- TABELA DE SIMBOLOS ----");
    printf("%-20s %-10s %-12s %-6s %s\n", "Nome", "Tipo", "Categoria", "Linha", "Escopo");
    for (Simbolo *s = cabeca.prox; s != NULL; s = s->prox) {
        NoAST *no = s->declaracao;
        const char *categoria = "var";
        if (no->tipo == AST_FUNCAO) categoria = "funcao";
        if (no->tipo == AST_PARAMETRO) categoria = "parametro";
        printf("%-20s %-10s %-12s %-6d %s", no->nome, tipo_para_str(tipo_variavel(no)),
               categoria, no->linha, s->funcao ? s->funcao : "global");
        if (s->funcao) printf("()");
        if (s->bloco) printf("/bloco%d", s->escopo);
        putchar('\n');
    }
}

void libera_lista(void)
{
    while (cabeca.prox != NULL) {
        Simbolo *s = cabeca.prox;
        cabeca.prox = s->prox;
        free(s);
    }
}
