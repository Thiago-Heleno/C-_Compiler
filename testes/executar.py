
"""Compila cada .cm e confere o resultado indicado no primeiro comentario."""

from pathlib import Path
import os
import re
import subprocess
import sys

from tac import Interrupcao, executar

PASTA = Path(__file__).resolve().parent
PADRAO = PASTA.parent / "build" / ("cmenos.exe" if os.name == "nt" else "cmenos")
ERROS = {"lexicos": "LEXICO", "sintaticos": "SINTATICO", "semanticos": "SEMANTICO"}


def verifica(compilador, fonte):
    comentario = fonte.read_text(encoding="utf-8-sig").splitlines()[0][2:-2].strip()
    processo = subprocess.run([compilador, fonte], capture_output=True, text=True,
                              encoding="utf-8", errors="replace", timeout=10)
    grupo = fonte.parent.name
    if grupo in ERROS:
        assert processo.returncode == 1 and not processo.stdout, "fonte invalida aceita ou com saida parcial"
        mensagens = processo.stderr.splitlines()
        esperadas = comentario.split(" | ")
        assert len(mensagens) == len(esperadas), processo.stderr
        for mensagem, esperada in zip(mensagens, esperadas):
            numero, trecho = esperada.removeprefix("linha ").split(": ", 1)
            assert mensagem.startswith(f"ERRO {ERROS[grupo]}:"), mensagem
            assert trecho in mensagem and re.search(rf" - LINHA: {numero}\b", mensagem), mensagem
        return

    assert processo.returncode == 0 and not processo.stderr, processo.stderr
    tabela, resto = processo.stdout.split("---- AST ----\n")
    arvore, codigo = resto.split("---- CODIGO INTERMEDIARIO ----\n")
    assert "---- TABELA DE SIMBOLOS ----" in tabela
    assert arvore.startswith("programa\n") and "  funcao void main\n" in arvore
    referencia = fonte.with_suffix(".esperado")
    if referencia.exists():
        # O alinhamento das colunas da tabela depende do tamanho dos nomes.
        normalizada = [" ".join(linha.split()) for linha in tabela.splitlines() if linha.strip()]
        obtido = "\n".join(normalizada) + "\n" + arvore.strip("\n") + "\n" + codigo.strip()
        assert obtido == referencia.read_text(encoding="utf-8").strip(), "tabela, AST ou TAC divergente"

    entrada, esperado = comentario.removeprefix("entrada:").split("|")
    try:
        saida = executar(codigo, list(map(int, entrada.split())))
    except Interrupcao as erro:
        assert esperado.strip() == f"trap: {erro}", f"interrupcao inesperada: {erro}"
    else:
        assert esperado.strip().startswith("saida:"), "faltou interromper a execucao"
        valores = esperado.split(":", 1)[1].split()
        assert saida == list(map(int, valores)), f"saida obtida {saida}, esperada {valores}"


if __name__ == "__main__":
    compilador = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else PADRAO
    if not compilador.is_file():
        sys.exit(f"Compile o projeto primeiro. Executavel ausente: {compilador}")
    arquivos = sorted(PASTA.glob("*/*.cm"))
    falhas = 0
    for arquivo in arquivos:
        try:
            verifica(compilador, arquivo)
        except Exception as erro:
            falhas += 1
            print(f"FALHOU {arquivo.relative_to(PASTA)}: {type(erro).__name__}: {erro}")
        else:
            print(f"OK     {arquivo.relative_to(PASTA)}")
    print(f"{len(arquivos) - falhas}/{len(arquivos)} testes passaram.")
    sys.exit(1 if falhas or not arquivos else 0)
