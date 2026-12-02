ifeq ($(OS),Windows_NT)
BISON = win_bison
FLEX = win_flex
PROGRAM = build/cmenos.exe
else
BISON = bison
FLEX = flex
PROGRAM = build/cmenos
endif

CC = gcc
CFLAGS ?= -std=c99 -Wall -Wextra

.PHONY: all
.DELETE_ON_ERROR:

all: $(PROGRAM)

$(PROGRAM): makefile/Makefile compilador/bison.y compilador/flex.l compilador/ast.c compilador/semantica.c compilador/codigo.c compilador/utils.h | build
	$(BISON) -d -o build/bison.tab.c compilador/bison.y
	$(FLEX) -o build/lex.yy.c compilador/flex.l
	$(CC) $(CFLAGS) -Icompilador build/bison.tab.c build/lex.yy.c compilador/ast.c compilador/semantica.c compilador/codigo.c -o $@

build:
	mkdir build
