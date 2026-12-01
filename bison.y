%{
    #include "utils.h"

    extern int yylex(void);
    extern FILE *yyin;
    extern char *yytext;
    extern int erro_lexico;
    void yyerror(const char *mensagem);

    static NoAST *raiz;
    static int erros_sintaticos;

    static ListaAST anexa_no(ListaAST lista, NoAST *no) {
        if (no == NULL) return lista;
        if (lista.ultimo == NULL) lista.primeiro = no;
        else lista.ultimo->proximo = no;
        lista.ultimo = no;
        return lista;
    }

    static NoAST *novo_no_binario(const char *op, NoAST *esq, NoAST *dir, int linha) {
        NoAST *no = novo_no(AST_OPERADOR, linha, esq, dir, NULL);
        no->operador = op;
        return no;
    }
%}

%code requires {
    #include "utils.h"
}

%require "3.6"
%locations
%define parse.error custom
%define parse.lac full

%union {
    int ival;
    char *id;
    Tipo tipo;
    NoAST *no;
    ListaAST lista;
    const char *op;
}

/* ---- TOKENS ---- */

%token<id>   T_ID
%token<ival> T_INT

/* Palavras Chave */
%token T_IF
%token T_ELSE
%token T_KW_INT
%token T_VOID
%token T_RETURN
%token T_WHILE

/* Operadores */
%token T_LE
%token T_LT
%token T_GE
%token T_GT
%token T_EQ
%token T_NE
%token T_ASSIGN
%token T_MAIS
%token T_MENOS
%token T_MULT
%token T_DIV

/* Delimitadores */
%token T_LPAR
%token T_RPAR
%token T_LBRACK
%token T_RBRACK
%token T_LBRACE
%token T_RBRACE
%token T_SEMI
%token T_COMMA

%destructor { free($$); } <id>

%type<tipo> tipo_especificador
%type<no> declaracao var_declaracao fun_declaracao param composto_decl statement
%type<no> expressao_decl selecao_decl iteracao_decl retorno_decl
%type<no> expressao simples_expressao soma_expressao termo fator var ativacao
%type<lista> declaracao_lista params param_lista local_declaracoes statement_lista args arg_lista
%type<op> relacional

/* Resolucao do conflito dangling-else */
%precedence T_LOWER_THAN_ELSE
%precedence T_ELSE

%start programa

%%

programa :
      declaracao_lista { raiz = novo_no(AST_PROGRAMA, @1.first_line, $1.primeiro, NULL, NULL); }
    ;

declaracao_lista :
      declaracao_lista declaracao { $$ = anexa_no($1, $2); }
    | declaracao { $$ = anexa_no((ListaAST){0}, $1); }
    ;

declaracao :
      var_declaracao
    | fun_declaracao
    | error T_SEMI { yyerrok; $$ = NULL; }
    ;

var_declaracao :
      tipo_especificador T_ID T_SEMI
        { $$ = nova_declaracao(AST_DECLARACAO, $1, $2, @2.first_line); }
    | tipo_especificador T_ID T_LBRACK T_INT T_RBRACK T_SEMI
        {
            $$ = nova_declaracao(AST_DECLARACAO, $1, $2, @2.first_line);
            $$->vetor = 1;
            $$->numero = $4;
        }
    ;

tipo_especificador :
      T_KW_INT { $$ = TIPO_INT; }
    | T_VOID { $$ = TIPO_VOID; }
    ;

fun_declaracao :
      tipo_especificador T_ID T_LPAR params T_RPAR composto_decl
        {
            $$ = nova_declaracao(AST_FUNCAO, $1, $2, @2.first_line);
            $$->filho[0] = $4.primeiro;
            $$->filho[1] = $6;
        }
    /* Pula ate o ")" para analisar o corpo e evitar um erro falso no "}". */
    | tipo_especificador T_ID T_LPAR error T_RPAR composto_decl
        { free($2); $$ = NULL; }
    ;

params :
      param_lista
    | T_VOID { $$ = (ListaAST){0}; }
    ;

param_lista :
      param_lista T_COMMA param { $$ = anexa_no($1, $3); }
    | param { $$ = anexa_no((ListaAST){0}, $1); }
    ;

param :
      tipo_especificador T_ID
        { $$ = nova_declaracao(AST_PARAMETRO, $1, $2, @2.first_line); }
    | tipo_especificador T_ID T_LBRACK T_RBRACK
        {
            $$ = nova_declaracao(AST_PARAMETRO, $1, $2, @2.first_line);
            $$->vetor = 1;
        }
    ;

/* As listas nao tem regra vazia. Assim, o estado logo apos "{" ja aceita
   "statement: error T_SEMI" e um erro no primeiro token do bloco e
   recuperado dentro do proprio bloco. */
composto_decl :
      T_LBRACE T_RBRACE
        { $$ = novo_no(AST_BLOCO, @1.first_line, NULL, NULL, NULL); }
    | T_LBRACE local_declaracoes T_RBRACE
        { $$ = novo_no(AST_BLOCO, @1.first_line, $2.primeiro, NULL, NULL); }
    | T_LBRACE statement_lista T_RBRACE
        { $$ = novo_no(AST_BLOCO, @1.first_line, NULL, $2.primeiro, NULL); }
    | T_LBRACE local_declaracoes statement_lista T_RBRACE
        { $$ = novo_no(AST_BLOCO, @1.first_line, $2.primeiro, $3.primeiro, NULL); }
    ;

local_declaracoes :
      local_declaracoes var_declaracao { $$ = anexa_no($1, $2); }
    | var_declaracao { $$ = anexa_no((ListaAST){0}, $1); }
    ;

statement_lista :
      statement_lista statement { $$ = anexa_no($1, $2); }
    | statement { $$ = anexa_no((ListaAST){0}, $1); }
    ;

statement :
      expressao_decl
    | composto_decl
    | selecao_decl
    | iteracao_decl
    | retorno_decl
    | error T_SEMI { yyerrok; $$ = NULL; }
    ;

expressao_decl :
      expressao T_SEMI { $$ = $1; }
    | T_SEMI { $$ = novo_no(AST_VAZIO, @1.first_line, NULL, NULL, NULL); }
    ;

selecao_decl :
      T_IF T_LPAR expressao T_RPAR statement %prec T_LOWER_THAN_ELSE
        { $$ = novo_no(AST_IF, @1.first_line, $3, $5, NULL); }
    | T_IF T_LPAR expressao T_RPAR statement T_ELSE statement
        { $$ = novo_no(AST_IF, @1.first_line, $3, $5, $7); }
    ;

iteracao_decl :
      T_WHILE T_LPAR expressao T_RPAR statement
        { $$ = novo_no(AST_WHILE, @1.first_line, $3, $5, NULL); }
    ;

retorno_decl :
      T_RETURN T_SEMI { $$ = novo_no(AST_RETURN, @1.first_line, NULL, NULL, NULL); }
    | T_RETURN expressao T_SEMI { $$ = novo_no(AST_RETURN, @1.first_line, $2, NULL, NULL); }
    ;

expressao :
      var T_ASSIGN expressao { $$ = novo_no(AST_ATRIBUICAO, @2.first_line, $1, $3, NULL); }
    | simples_expressao
    ;

var :
      T_ID
        {
            $$ = novo_no(AST_VARIAVEL, @1.first_line, NULL, NULL, NULL);
            $$->nome = $1;
        }
    | T_ID T_LBRACK expressao T_RBRACK
        {
            $$ = novo_no(AST_VARIAVEL, @1.first_line, $3, NULL, NULL);
            $$->nome = $1;
        }
    ;

simples_expressao :
      soma_expressao relacional soma_expressao { $$ = novo_no_binario($2, $1, $3, @2.first_line); }
    | soma_expressao
    ;

relacional :
      T_LE { $$ = "<="; }
    | T_LT { $$ = "<"; }
    | T_GE { $$ = ">="; }
    | T_GT { $$ = ">"; }
    | T_EQ { $$ = "=="; }
    | T_NE { $$ = "!="; }
    ;

soma_expressao :
      soma_expressao T_MAIS termo { $$ = novo_no_binario("+", $1, $3, @2.first_line); }
    | soma_expressao T_MENOS termo { $$ = novo_no_binario("-", $1, $3, @2.first_line); }
    | termo
    ;

termo :
      termo T_MULT fator { $$ = novo_no_binario("*", $1, $3, @2.first_line); }
    | termo T_DIV fator { $$ = novo_no_binario("/", $1, $3, @2.first_line); }
    | fator
    ;

fator :
      T_LPAR expressao T_RPAR { $$ = $2; $$->entre_parenteses = 1; }
    | var
    | ativacao
    | T_INT { $$ = novo_no(AST_NUMERO, @1.first_line, NULL, NULL, NULL); $$->numero = $1; }
    ;

ativacao :
      T_ID T_LPAR args T_RPAR
        {
            $$ = novo_no(AST_CHAMADA, @1.first_line, $3.primeiro, NULL, NULL);
            $$->nome = $1;
        }
    ;

args :
      arg_lista
    | %empty { $$ = (ListaAST){0}; }
    ;

arg_lista :
      arg_lista T_COMMA expressao { $$ = anexa_no($1, $3); }
    | expressao { $$ = anexa_no((ListaAST){0}, $1); }
    ;

%%

static const char *nome_token(yysymbol_kind_t token) {
    static const char *const nomes[YYNTOKENS] = {
        [YYSYMBOL_YYEOF] = "fim de arquivo",
        [YYSYMBOL_T_ID] = "identificador",
        [YYSYMBOL_T_INT] = "numero",
        [YYSYMBOL_T_IF] = "if",
        [YYSYMBOL_T_ELSE] = "else",
        [YYSYMBOL_T_KW_INT] = "int",
        [YYSYMBOL_T_VOID] = "void",
        [YYSYMBOL_T_RETURN] = "return",
        [YYSYMBOL_T_WHILE] = "while",
        [YYSYMBOL_T_LE] = "<=",
        [YYSYMBOL_T_LT] = "<",
        [YYSYMBOL_T_GE] = ">=",
        [YYSYMBOL_T_GT] = ">",
        [YYSYMBOL_T_EQ] = "==",
        [YYSYMBOL_T_NE] = "!=",
        [YYSYMBOL_T_ASSIGN] = "=",
        [YYSYMBOL_T_MAIS] = "+",
        [YYSYMBOL_T_MENOS] = "-",
        [YYSYMBOL_T_MULT] = "*",
        [YYSYMBOL_T_DIV] = "/",
        [YYSYMBOL_T_LPAR] = "(",
        [YYSYMBOL_T_RPAR] = ")",
        [YYSYMBOL_T_LBRACK] = "[",
        [YYSYMBOL_T_RBRACK] = "]",
        [YYSYMBOL_T_LBRACE] = "{",
        [YYSYMBOL_T_RBRACE] = "}",
        [YYSYMBOL_T_SEMI] = ";",
        [YYSYMBOL_T_COMMA] = ",",
    };
    return nomes[token] != NULL ? nomes[token] : yysymbol_name(token);
}


static int yyreport_syntax_error(const yypcontext_t *contexto) {
    if (erro_lexico) return 0;
    erros_sintaticos++;
    yysymbol_kind_t esperados[YYNTOKENS];
    int total = yypcontext_expected_tokens(contexto, esperados, YYNTOKENS);
    if (total < 0) return 2;
    yysymbol_kind_t recebido = yypcontext_token(contexto);
    const char *token = recebido == YYSYMBOL_YYEOF ? nome_token(recebido) : yytext;
    fprintf(stderr, "ERRO SINTATICO: token inesperado \"%s\", esperado ", token);
    for (int i = 0; i < total; i++) {
        const char *nome = nome_token(esperados[i]);
        fprintf(stderr, "%s\"%s\"", i ? " ou " : "", nome);
    }
    fprintf(stderr, " - LINHA: %d\n", yypcontext_location(contexto)->first_line);
    return 0;
}

void yyerror(const char *mensagem) {
    fprintf(stderr, "Erro do parser: %s\n", mensagem);
}

int main(int argc, char **argv) {
    const char *arquivo = argc > 1 ? argv[1] : "exemplo.txt";
    yyin = fopen(arquivo, "r");
    if (yyin == NULL) {
        fprintf(stderr, "Erro ao abrir arquivo '%s'\n", arquivo);
        return EXIT_FAILURE;
    }
    int valido = yyparse() == 0 && !erro_lexico && !erros_sintaticos;
    if (valido) valido = analisa_programa(raiz);
    if (valido) {
        imprime_lista();
        puts("\n---- AST ----");
        imprime_ast(raiz, 0);
        puts("\n---- CODIGO INTERMEDIARIO ----");
        gera_codigo(raiz);
    }
    libera_lista();
    libera_ast();
    fclose(yyin);
    return valido ? EXIT_SUCCESS : EXIT_FAILURE;
}
