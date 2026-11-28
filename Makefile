#compilador e opcoes
CC = gcc
CFLAGS = -Wall -Wextra -std=c11
#todos os .c que estao nas pastas dentro de src (o main fica separado)
FONTES = $(wildcard src/*/*.c)
#no windows os executaveis terminam com .exe
ifeq ($(OS),Windows_NT)
    EXT = .exe
    RODAR =
    APAGAR = del /Q
else
    EXT =
    RODAR = ./
    APAGAR = rm -f
endif
#compila o simulador
all: simulador$(EXT)
#simulador de linha de comando
simulador$(EXT): src/main.c $(FONTES)
	$(CC) $(CFLAGS) -o $@ src/main.c $(FONTES)
#roda o exemplo do enunciado
exemplo: simulador$(EXT)
	$(RODAR)simulador$(EXT) roteiros/exemplo.cmd
#apaga o executavel
clean:
	$(APAGAR) simulador$(EXT)
.PHONY: all exemplo clean
