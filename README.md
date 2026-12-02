
# Compilador C−

Compilador em C99 para a linguagem do Apêndice A de Kenneth C. Louden. Para cada fonte válida, o programa imprime a tabela de símbolos, a árvore sintática abstrata (AST) e o código intermediário de três endereços (TAC), nessa ordem. Um erro de compilação vai para a saída de erro com a linha do fonte e encerra o programa com código 1.

## Materiais de entrega

- [Relatório em PDF](Relatório/relatorio.pdf) e [fonte LaTeX](Relatório/relatorio.tex).
- [Exemplo de compilação bem-sucedida](testes/validos/estrutura.cm) e [saída com tabela de símbolos, AST e TAC](saidas/estrutura.txt).
- [Exemplo com passagem de parâmetros](testes/validos/referencia.cm) e [saída com tabela de símbolos, AST e TAC](saidas/referencia.txt).
- [Makefile](makefile/Makefile) para gerar e compilar o scanner e o parser junto com os demais fontes.
- [Exemplo de recuperação sintática](testes/sintaticos/dois_erros.cm).
- [Suíte de testes](testes/executar.py).

## Recompilar o relatório

Extraia o pacote completo. O LaTeX usa as imagens em `Relatório/imagens/` e lê os trechos de código e a saída de exemplo das pastas `compilador/`, `testes/` e `saidas/`. Com o Tectonic no `PATH`, execute a partir da pasta principal do projeto.

```powershell
Set-Location .\Relatório
tectonic relatorio.tex
```

O diagrama pode ser editado em [ast-estrutura.dot](Relatório/imagens/ast-estrutura.dot). Para gerar novamente o PDF da figura após editar o DOT, use o Graphviz na pasta `Relatório/`.

```powershell
dot -Tpdf .\imagens\ast-estrutura.dot -o .\imagens\ast-estrutura.pdf
```

## Requisitos

- **Flex** e **Bison 3.6 ou superior** para gerar o scanner e o parser.
- **GCC** com suporte a C99. No Windows, use o GCC do MinGW.
- **Python 3.9 ou superior** é opcional e serve para executar a suíte de testes.

## Compilar e executar no Windows

Com o MinGW instalado, confirme que `mingw32-make` e `gcc` estão no `PATH` do PowerShell.

```powershell
Get-Command mingw32-make, gcc
```

### Preparar Flex e Bison

Se `win_bison --version` e `win_flex --version` funcionarem, siga para a compilação. Caso contrário, este bloco baixa e extrai o WinFlexBison 2.5.25, com Bison 3.8.2 e Flex 2.6.4. [Distribuição oficial](https://github.com/lexxmark/winflexbison/releases/tag/v2.5.25)

```powershell
$zip = Join-Path $env:TEMP 'win_flex_bison-2.5.25.zip'
$ferramentas = Join-Path $env:LOCALAPPDATA 'WinFlexBison\2.5.25'
$url = 'https://github.com/lexxmark/winflexbison/releases/download/v2.5.25/win_flex_bison-2.5.25.zip'

Invoke-WebRequest -UseBasicParsing -Uri $url -OutFile $zip
Expand-Archive -LiteralPath $zip -DestinationPath $ferramentas -Force
$env:Path = "$ferramentas;$env:Path"

win_bison --version
win_flex --version
```

O `PATH` acima vale para o terminal atual. Se abrir outro terminal, repita a definição de `$ferramentas` e a linha que atualiza `$env:Path`.

### Compilar da pasta principal

No mesmo terminal, entre na pasta `Compilador-C-Menos`, que contém o `README.md` e as pastas `makefile/` e `compilador/`. A partir dali, compile e execute um exemplo de aula.

```powershell
mingw32-make -f makefile/Makefile
.\build\cmenos.exe .\testesaula\tac1.c
```

Se `mingw32-make` falhar ao iniciar `win_bison`, verifique o `PATH` no terminal em que está compilando. Se aparecer `makefile/Makefile: No such file or directory`, confira a pasta atual com `Get-Location`.

Para executar as etapas de compilação manualmente, use os mesmos comandos do Makefile.

```powershell
New-Item -ItemType Directory -Force build | Out-Null
win_bison -d -o build/bison.tab.c compilador/bison.y
win_flex -o build/lex.yy.c compilador/flex.l
gcc -std=c99 -Icompilador build/bison.tab.c build/lex.yy.c compilador/ast.c compilador/semantica.c compilador/codigo.c -o build/cmenos.exe
```

Esses comandos bastam para compilar. O `-std=c99` é necessário em GCCs antigos, como o 4.7, que não aceitam declarar variáveis dentro do `for` no modo padrão. Durante o desenvolvimento, você pode acrescentar flags de aviso para detectar erros cedo: `-Wall -Werror` no `win_bison` e `-Wall -Wextra` no `gcc`.

Passe o caminho de um arquivo C− ao executável. O exemplo a seguir usa o mesmo conteúdo em `.cm` e `.txt`.

```powershell
.\build\cmenos.exe .\testes\validos\estrutura.cm
Copy-Item .\testes\validos\estrutura.cm .\build\exemplo.txt
.\build\cmenos.exe .\build\exemplo.txt
```

O programa calcula `1 + 2 * 3`. Na AST, a multiplicação aparece como filha da soma. No TAC, a multiplicação é emitida primeiro. Sem argumento, o compilador procura `exemplo.txt` no diretório atual.

No Linux, com GNU Make, Flex, Bison e GCC, use `make -f makefile/Makefile` na raiz do projeto. Para compilar manualmente, execute estes comandos.

```sh
mkdir -p build
bison -d -o build/bison.tab.c compilador/bison.y
flex -o build/lex.yy.c compilador/flex.l
gcc -std=c99 -Icompilador build/bison.tab.c build/lex.yy.c compilador/ast.c compilador/semantica.c compilador/codigo.c -o build/cmenos
./build/cmenos testes/validos/estrutura.cm
```

## Como o fonte vira código intermediário

| Arquivo | Responsabilidade |
| --- | --- |
| `flex.l` | Reconhece os tokens, conta linhas e interrompe a leitura no primeiro erro léxico. |
| `bison.y` | Reconhece a gramática, monta a AST e inicia as demais fases. Usa o ponto e vírgula para retomar a análise após um erro sintático. |
| `utils.h` e `ast.c` | Definem os nós e listas da árvore, sua impressão e a liberação da memória. |
| `semantica.c` | Percorre a AST em ordem de declaração. Registra os símbolos na lista encadeada, resolve cada uso até a declaração visível e verifica tipos, chamadas e retornos. |
| `codigo.c` | Percorre a árvore validada e emite temporários, acessos a vetores, chamadas, retornos e desvios. |

### Regras que aparecem nos testes

- Um identificador começa com uma letra ou `_` e continua com letras, dígitos ou `_`, como `valor2` e `meu_valor`. Maiúsculas e minúsculas são distintas, então `Int` é um identificador. Os comentários usam `/* ... */`, que não se aninham, ou `//` até o fim da linha. Essas duas regras ampliam o léxico do Apêndice A. Como `//` tem prioridade, `a//*x*/b` é lido como `a` seguido de um comentário de linha. As constantes decimais precisam caber em um `int` do compilador. Uma marca BOM UTF-8 no início do arquivo é ignorada.
- As declarações precedem o uso. A própria função já está visível no seu corpo, o que permite recursão. Parâmetros e variáveis do bloco principal da função compartilham o escopo. Um bloco interno pode declarar outro símbolo com o mesmo nome.
- A última declaração deve ser `void main(void)`. As funções predefinidas são `int input(void)` e `void output(int x)`. Na tabela, a linha 0 identifica essas duas declarações.
- O compilador exige tamanho positivo para vetores declarados. Um parâmetro `int a[]` recebe por referência um identificador de vetor. O TAC interrompe a execução ao encontrar um índice negativo. O limite superior segue a convenção do livro e fica a cargo do programa C−.
- A análise de retorno é conservadora. Uma função `int` deve devolver um inteiro em cada caminho que a análise considera capaz de chegar ao fim. Ela reconhece condições constantes, ramos `if/else` e comparações complementares com `==` e `!=` em dois `if` consecutivos sem `else` que testam a mesma variável inteira contra o mesmo literal.
- As operações permanecem explícitas no TAC, inclusive quando os dois operandos são literais. O compilador reconhece divisores constantes iguais a zero durante a análise semântica.

### Como ler o TAC

Em `x@2`, o número identifica o escopo da declaração de `x`. Cada chamada tem seus próprios parâmetros, variáveis locais e temporários. Os operandos e argumentos são avaliados da esquerda para a direita. Na atribuição a um elemento de vetor, o índice é calculado antes do lado direito.

`arg` empilha o valor de um argumento e `argref` empilha a referência a um vetor. `call f, n` consome os últimos `n` argumentos na ordem em que foram empilhados. Isso preserva argumentos de uma chamada externa durante chamadas aninhadas. `return` encerra a chamada e `endfunc` também permite a saída implícita de uma função `void`.

## Testes

Execute a suíte a partir da raiz do repositório:

```powershell
python -B .\testes\executar.py
```

No Linux, use `python3 -B testes/executar.py`.

A suíte requer Python 3.9 ou superior e usa apenas a biblioteca padrão. Em `testes/validos`, o primeiro comentário informa os valores de entrada e a saída ou interrupção esperada. O executor em `testes/tac.py` roda o TAC gerado para conferir esses resultados. O arquivo `estrutura.esperado` também confere a tabela, a forma da AST e cada instrução do TAC de um exemplo pequeno.

Os arquivos de `testes/lexicos`, `testes/sintaticos` e `testes/semanticos` indicam no primeiro comentário a linha e o trecho de mensagem esperados. A suíte verifica o código de saída e cada diagnóstico. Para ver a mensagem de um caso isolado:

```powershell
.\build\cmenos.exe .\testes\sintaticos\dois_erros.cm
```

A gramática, os escopos e as regras da linguagem são descritos nas seções A.1 e A.2 do [livro de Louden](https://www.cs.sjsu.edu/faculty/louden/cmptext/contents.htm).
