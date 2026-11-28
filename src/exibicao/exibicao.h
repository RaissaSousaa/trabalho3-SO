#ifndef EXIBICAO_H
#define EXIBICAO_H
#include <stdio.h>
#include <stdlib.h>
#include "../modelo/memoria.h"
#include "../modelo/estatisticas.h"
#include "../operacoes/inicializacao.h"
Estatisticas calcular_estatisticas(Memoria *mem);
void montar_mapa(Memoria *mem, char *uso, char *ids);
void show(Memoria *mem);
void stats(Memoria *mem);
#endif
