%option noyywrap nounput noinput never-interactive
%x COMENTARIO

%{
#include <errno.h>
#include <limits.h>
#include "bison.tab.h"

int linha = 1;
int erro_lexico = 0;
static int inicio_comentario;

#define YY_USER_ACTION yylloc.first_line = yylloc.last_line = linha;

/* Editores do Windows podem gravar a marca UTF-8 (BOM) no inicio do arquivo. */
static void pula_bom(void)
{
    unsigned char bom[3];
    if (fread(bom, 1, 3, yyin) != 3 || memcmp(bom, "\xEF\xBB\xBF", 3) != 0)
        rewind(yyin);
}

#define YY_USER_INIT pula_bom();

static int falha_lexica(const char *lexema, int numero_linha)
{
    fprintf(stderr, "ERRO LEXICO: \"%s\" - LINHA: %d\n", lexema, numero_linha);
    erro_lexico = 1;
    return 0;
}
%}

%%

    /* Consumir comentarios */

"//"[^\n]* ;

"/*" {
    inicio_comentario = linha;
    BEGIN(COMENTARIO);
}

<COMENTARIO>"*/" {
    BEGIN(INITIAL);
}

<COMENTARIO>[^*\n]+ ;

<COMENTARIO>"*" ;

<COMENTARIO>\n {
    linha++;
}

<COMENTARIO><<EOF>> {
    return falha_lexica("/*", inicio_comentario);
}

    /* Palavras Chave */

(if) {
    return T_IF;
}

(else) {
    return T_ELSE;
}

(int) {
    return T_KW_INT;
}

(void) {
    return T_VOID;
}

(return) {
    return T_RETURN;
}

(while) {
    return T_WHILE;
}

    /* Identificadores e Numeros */

[_a-zA-Z]+[_a-zA-Z0-9]* {
    yylval.id = aloca(yyleng + 1);
    strcpy(yylval.id, yytext);
    return T_ID;
}

[0-9]+ {
    errno = 0;
    long numero = strtol(yytext, NULL, 10);
    if (errno == ERANGE || numero > INT_MAX)
        return falha_lexica(yytext, linha);
    yylval.ival = (int)numero;
    return T_INT;
}

    /* Bytes acima de 0x7F formam caracteres UTF-8, como "c" com cedilha.
       Entram no lexema para que a mensagem mostre a palavra inteira. */
[_a-zA-Z0-9\x80-\xFF]+ {
    return falha_lexica(yytext, linha);
}

    /* Operadores */

"<=" {
    return T_LE;
}

"<" {
    return T_LT;
}

>= {
    return T_GE;
}

> {
    return T_GT;
}

== {
    return T_EQ;
}

!= {
    return T_NE;
}

= {
    return T_ASSIGN;
}

\+ {
    return T_MAIS;
}

\- {
    return T_MENOS;
}

\* {
    return T_MULT;
}

\/ {
    return T_DIV;
}

    /* Delimitadores */

\( {
    return T_LPAR;
}

\) {
    return T_RPAR;
}

\[ {
    return T_LBRACK;
}

\] {
    return T_RBRACK;
}

\{ {
    return T_LBRACE;
}

\} {
    return T_RBRACE;
}

; {
    return T_SEMI;
}

, {
    return T_COMMA;
}

    /* Quebra de linha e espacos em branco */

\n {
    linha++;
}

[ \t\r]+ ;

<<EOF>> {
    yylloc.first_line = linha;
    return 0;
}

    /* Erro lexico */

. {
    return falha_lexica(yytext, linha);
}
%%
