/* Teste de lexer: tokens, comentários e whitespace (C-Minus do Louden) */
void main(void) {
    /* declaração de variáveis */
    int x;
    int y;
    int iff;
    int while1;
    iff = 10 + x;    /* 'iff' NÃO é keyword, deve ser identificador */
    while1 = iff + 1;
}
