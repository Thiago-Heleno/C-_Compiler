/* Teste: distinguir palavras reservadas de identificadores semelhantes */
void main(void) {
    int iff;       /* 'iff' deve ser IDENTIFICADOR, não IF */
    int if1;       /* 'if1' idem */
    int Int;       /* case-sensitive: 'Int' é IDENTIFICADOR, não INT (keyword) */
    int my_if_var;
    iff = 001; // Na tabela de simbolos, iff deve ser 1 (inteiro)
    if1 = iff + 2;
    Int = if1 * 3;
    my_if_var = Int + iff;
    if (my_if_var < 20) output(Int);
    else output(iff);
}
