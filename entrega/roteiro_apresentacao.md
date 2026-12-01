# Roteiro de apresentação do compilador C−

## 1. Compilar e mostrar as três saídas

Executar na raiz do repositório, no PowerShell:

```powershell
New-Item -ItemType Directory -Force build | Out-Null
win_bison -Wall -Werror -d -o build/bison.tab.c bison.y
win_flex -o build/lex.yy.c flex.l
gcc -std=c99 -Wall -Wextra -I. build/bison.tab.c build/lex.yy.c ast.c semantica.c codigo.c -o build/cmenos.exe
.\build\cmenos.exe .\testes\validos\estrutura.cm
```

Abrir `testes/validos/estrutura.cm` e apontar a declaração de `x`, a atribuição `x = 1 + 2 * 3;` e a chamada `output(x)`. Na tabela, localizar a linha e o escopo da declaração de `x`. Na AST, mostrar a multiplicação como filha da soma. No TAC, acompanhar `t4 = t2 * t3`, `t5 = t1 + t4` e o valor enviado a `output`.

## 2. Seguir a expressão pelo código-fonte

Abrir a [figura da AST](imagens/ast-estrutura.pdf) e seguir o caminho da atribuição ao operador de multiplicação. Usar a indentação da saída textual para mostrar a mesma relação entre os nós.

- Em `flex.l`, mostrar como o scanner reconhece um número e informa sua linha. Em `bison.y`, mostrar as regras `soma_expressao` e `termo` e a chamada a `novo_no_binario`.
- Em `utils.h` e `ast.c`, mostrar os filhos de um nó da AST e como `imprime_ast` visita a árvore.
- Em `semantica.c`, usar `busca_simbolo_visivel` para explicar por que o `x` usado no comando aponta para a declaração em `main`. Em `verifica_chamada`, mostrar a conferência do argumento de `output`.
- Em `codigo.c`, mostrar como `gera_expressao` emite primeiro as instruções dos operandos. Explicar que `x@1` representa a declaração do escopo 1 no código intermediário.

## 3. Demonstrar a recuperação sintática

```powershell
.\build\cmenos.exe .\testes\sintaticos\dois_erros.cm
```

Mostrar os diagnósticos das linhas 3 e 4. No parser, abrir `yyreport_syntax_error` e a produção `error T_SEMI`. Explicar como a análise retoma depois de um ponto e vírgula para localizar o erro seguinte.

## 4. Mostrar a verificação automatizada

```powershell
python -B .\testes\executar.py
```

Explicar que a suíte compara diagnósticos em fontes inválidos e executa o código intermediário dos válidos para conferir o resultado. Preparar os dois integrantes para responder como funcionam o escopo por bloco, a passagem de vetores por referência e a emissão de saltos de um `if` ou `while`.
