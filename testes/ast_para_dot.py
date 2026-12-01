#!/usr/bin/env python3
"""Converte a saida de texto indentado da AST para o formato DOT do Graphviz.

Uso:
    ./meu_compilador programa.cm | python ast_para_dot.py > ast.dot
    dot -Tpng ast.dot -o ast.png

Ou lendo de um arquivo:
    python ast_para_dot.py saida_ast.txt > ast.dot
"""
import sys


def ler_linhas(args):
    if len(args) > 1:
        with open(args[1], encoding="utf-8") as f:
            return f.readlines()
    return sys.stdin.readlines()


def escapar(texto):
    return texto.replace("\\", "\\\\").replace('"', '\\"')


def main():
    linhas = ler_linhas(sys.argv)

    print("digraph AST {")
    print("  node [shape=box, fontname=\"monospace\"];")

    contador = 0
    # pilha de (nivel_de_indentacao, id_do_no)
    pilha = []

    for linha in linhas:
        if not linha.strip():
            continue
        indent = len(linha) - len(linha.lstrip(" "))
        rotulo = linha.strip()

        meu_id = f"n{contador}"
        contador += 1

        print(f'  {meu_id} [label="{escapar(rotulo)}"];')

        # Desempilha ate achar o pai (nivel de indentacao menor).
        while pilha and pilha[-1][0] >= indent:
            pilha.pop()

        if pilha:
            pai = pilha[-1][1]
            print(f"  {pai} -> {meu_id};")

        pilha.append((indent, meu_id))

    print("}")


if __name__ == "__main__":
    main()
