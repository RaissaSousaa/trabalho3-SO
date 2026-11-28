#ifndef LIBERACAO_H
#define LIBERACAO_H
#include <stdio.h>
#include "../modelo/memoria.h"
#include "inicializacao.h"
int free_id(Memoria *mem, int id);
int free_addr(Memoria *mem, int endereco);
int coalescer(Memoria *mem);
void liberar_bloco(Memoria *mem, int pos);
void remover_bloco(Memoria *mem, int pos);
#endif
