
"""Executa o TAC dos exemplos para conferir valores, desvios e efeitos das chamadas."""

import operator
from collections import ChainMap


class Interrupcao(Exception):
    pass


def divisao(a, b):
    quociente = abs(a) // abs(b)
    return -quociente if (a < 0) != (b < 0) else quociente


OPERADORES = {
    "+": operator.add, "-": operator.sub, "*": operator.mul, "/": divisao,
    "<": operator.lt, "<=": operator.le, ">": operator.gt, ">=": operator.ge,
    "==": operator.eq, "!=": operator.ne,
}


def declara(memoria, destino):
    nome, _, tamanho = destino.partition("[")
    memoria[nome] = [None] * int(tamanho[:-1]) if tamanho else None


def executar(codigo, entrada):
    linhas = [linha.split() for linha in codigo.splitlines() if linha.strip()]
    funcoes = {}
    rotulos = {}
    globais = {}
    saida = []
    leituras = iter(entrada)
    passos = 0
    for i, instr in enumerate(linhas):
        if instr[0] == "func":
            funcoes[instr[1]] = i + 1
        elif instr[0].endswith(":"):
            rotulos[instr[0][:-1]] = i + 1
        elif instr[0] == "global":
            declara(globais, instr[1])

    def chama(nome, parametros):
        nonlocal passos
        memoria = ChainMap({}, globais)
        formais = iter(parametros)
        argumentos = []
        pc = funcoes[nome]

        def chamada(instr):
            quantidade = int(instr[2])
            inicio = len(argumentos) - quantidade
            assert inicio >= 0, "faltam argumentos no TAC"
            args = argumentos[inicio:]
            del argumentos[inicio:]
            return chama(instr[1].rstrip(","), args)

        def localizacao(operando):
            nome, _, indice = operando.partition("[")
            if indice:
                pos = memoria[indice[:-1]]
                assert pos >= 0, "acesso negativo sem desvio para trap"
                return memoria[nome], pos
            return (globais if nome in globais else memoria), nome

        def le(operando):
            if operando.isdecimal():
                return int(operando)
            local, chave = localizacao(operando)
            valor = local[chave]
            assert valor is not None, f"leitura sem inicializacao: {operando}"
            return valor

        while True:
            passos += 1
            assert passos <= 100000, "TAC nao terminou dentro do limite do teste"
            instr = linhas[pc]
            pc += 1
            op = instr[0]
            if op == "endfunc":
                return None
            if op == "return":
                return le(instr[1]) if len(instr) == 2 else None
            if op == "trap":
                raise Interrupcao(instr[1])
            if op == "local":
                declara(memoria, instr[1])
            elif op in ("param", "paramref"):
                valor = next(formais)
                assert isinstance(valor, list if op == "paramref" else int), op
                memoria[instr[1]] = valor
            elif op in ("arg", "argref"):
                valor = le(instr[1])
                assert isinstance(valor, list if op == "argref" else int), op
                argumentos.append(valor)
            elif op == "call":
                chamada(instr)
            elif op == "output":
                saida.append(le(instr[1]))
            elif op == "goto":
                pc = rotulos[instr[1]]
            elif op in ("ifz", "ifneg"):
                valor = le(instr[1])
                if (op == "ifz" and valor == 0) or (op == "ifneg" and valor < 0):
                    pc = rotulos[instr[3]]
            elif op.endswith(":"):
                continue
            elif len(instr) >= 3 and instr[1] == "=":
                if instr[2] == "input":
                    valor = next(leituras)
                elif instr[2] == "call":
                    valor = chamada(instr[2:])
                elif len(instr) == 5:
                    valor = int(OPERADORES[instr[3]](le(instr[2]), le(instr[4])))
                else:
                    valor = le(instr[2])
                local, chave = localizacao(op)
                local[chave] = valor
            else:
                raise ValueError(f"instrucao desconhecida: {' '.join(instr)}")

    chama("main", [])
    return saida
