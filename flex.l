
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

static int falha_lexica(const char *lexema, int numero_linha)
{
    fprintf(stderr, "ERRO LEXICO: \"%s\" - LINHA: %d\n", lexema, numero_linha);
    erro_lexico = 1;
    return 0;
}
%}

%%

"/*"                    { inicio_comentario = linha; BEGIN(COMENTARIO); }
<COMENTARIO>"*/"        { BEGIN(INITIAL); }
<COMENTARIO>[^*\n]+     ;
<COMENTARIO>"*"         ;
<COMENTARIO>\n          { linha++; }
<COMENTARIO><<EOF>>     { return falha_lexica("/*", inicio_comentario); }

"if"                    { return T_IF; }
"else"                  { return T_ELSE; }
"int"                   { return T_KW_INT; }
"void"                  { return T_VOID; }
"return"                { return T_RETURN; }
"while"                 { return T_WHILE; }

[a-zA-Z]+               {
                            yylval.id = aloca(yyleng + 1);
                            strcpy(yylval.id, yytext);
                            return T_ID;
                        }
[0-9]+                  {
                            errno = 0;
                            long numero = strtol(yytext, NULL, 10);
                            if (errno == ERANGE || numero > INT_MAX)
                                return falha_lexica(yytext, linha);
                            yylval.ival = (int)numero;
                            return T_INT;
                        }
[a-zA-Z0-9_]+           { return falha_lexica(yytext, linha); }

"<="                    { return T_LE; }
"<"                     { return T_LT; }
">="                    { return T_GE; }
">"                     { return T_GT; }
"=="                    { return T_EQ; }
"!="                    { return T_NE; }
"="                     { return T_ASSIGN; }
"+"                     { return T_MAIS; }
"-"                     { return T_MENOS; }
"*"                     { return T_MULT; }
"/"                     { return T_DIV; }
"("                     { return T_LPAR; }
")"                     { return T_RPAR; }
"["                     { return T_LBRACK; }
"]"                     { return T_RBRACK; }
"{"                     { return T_LBRACE; }
"}"                     { return T_RBRACE; }
";"                     { return T_SEMI; }
","                     { return T_COMMA; }

\n                      { linha++; }
[ \t\r]+                ;
<<EOF>>                 { yylloc.first_line = linha; return 0; }
.                       { return falha_lexica(yytext, linha); }
%%
