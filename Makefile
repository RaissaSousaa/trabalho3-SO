#compilador e opcoes
CC = gcc
CFLAGS = -Wall -Wextra -std=c11
#todos os .c que estao nas pastas dentro de src (o main fica separado)
FONTES = $(wildcard src/*/*.c)
#arquivos da simulacao visual
INTERFACE = $(wildcard interface/*.c)
#pasta do raylib baixado (com as pastas include e lib dentro)
RAYLIB = raylib
#no windows os executaveis terminam com .exe e o raylib usa outras bibliotecas
ifeq ($(OS),Windows_NT)
    EXT = .exe
    RODAR =
    APAGAR = del /Q
    LIBS_RAYLIB = -lraylib -lopengl32 -lgdi32 -lwinmm
else
    EXT =
    RODAR = ./
    APAGAR = rm -f
    LIBS_RAYLIB = -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
endif
#compila o simulador de linha de comando (nao precisa do raylib)
all: simulador$(EXT)
#simulador de linha de comando
simulador$(EXT): src/main.c $(FONTES)
	$(CC) $(CFLAGS) -o $@ src/main.c $(FONTES)
#roda o exemplo do enunciado
exemplo: simulador$(EXT)
	$(RODAR)simulador$(EXT) roteiros/exemplo.cmd
#compila a simulacao visual (precisa do raylib)
interface: simulacao_visual$(EXT)
simulacao_visual$(EXT): $(INTERFACE) $(FONTES)
	$(CC) $(CFLAGS) -I$(RAYLIB)/include -o $@ $(INTERFACE) $(FONTES) -L$(RAYLIB)/lib $(LIBS_RAYLIB)
#abre a simulacao visual
visual: simulacao_visual$(EXT)
	$(RODAR)simulacao_visual$(EXT)
#teste de desempenho com huge pages (so no linux)
benchmark: src/benchmark.c $(FONTES)
	$(CC) $(CFLAGS) -o $@ src/benchmark.c $(FONTES)
#compila e roda o teste (precisa configurar as huge pages antes)
bench: benchmark
	./benchmark
#apaga os executaveis
clean:
	$(APAGAR) simulador$(EXT) simulacao_visual$(EXT) benchmark
.PHONY: all exemplo interface visual bench clean
