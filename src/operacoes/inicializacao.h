#ifndef INICIALIZACAO_H
#define INICIALIZACAO_H
#include <stdio.h>
#include <stdlib.h>
#include "../modelo/memoria.h"
int init(Memoria *mem, int tamanho);
void encerrar(Memoria *mem);
int checar_init(Memoria *mem);
#endif
