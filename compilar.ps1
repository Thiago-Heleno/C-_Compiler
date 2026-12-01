
param([string]$Ferramentas)

$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    if (!$Ferramentas -and !(Get-Command win_bison -ErrorAction SilentlyContinue)) {
        $Ferramentas = Join-Path $env:LOCALAPPDATA 'Programs/WinFlexBison'
    }
    $bison = if ($Ferramentas) { Join-Path $Ferramentas 'win_bison.exe' } else { 'win_bison' }
    $flex = if ($Ferramentas) { Join-Path $Ferramentas 'win_flex.exe' } else { 'win_flex' }
    New-Item -ItemType Directory -Force build | Out-Null
    & $bison -Wall -Werror -d -o build/bison.tab.c bison.y
    if ($LASTEXITCODE -ne 0) { throw 'Falha ao gerar o parser.' }
    & $flex -o build/lex.yy.c flex.l
    if ($LASTEXITCODE -ne 0) { throw 'Falha ao gerar o scanner.' }
    gcc -std=c99 -Wall -Wextra -I. build/bison.tab.c build/lex.yy.c ast.c semantica.c codigo.c -o build/cmenos.exe
    if ($LASTEXITCODE -ne 0) { throw 'Falha ao compilar o programa.' }
} finally {
    Pop-Location
}
