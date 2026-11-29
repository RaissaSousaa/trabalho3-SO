#ifndef ALOCACAO_H
#define ALOCACAO_H
#include <stdio.h>
#include "../modelo/memoria.h"
#include "../algoritmos/first_fit.h"
#include "../algoritmos/best_fit.h"
#include "../algoritmos/worst_fit.h"
#include "../algoritmos/next_fit.h"
#include "../exibicao/exibicao.h"
#include "inicializacao.h"
int alloc(Memoria *mem, int tamanho, FitAlg alg);
void inserir_bloco(Memoria *mem, int pos, Bloco novo);
#endif
