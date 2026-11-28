#ifndef MEMORIA_H
#define MEMORIA_H
#include "bloco.h"
//algoritmos de alocacao
typedef enum {
    FIRST,
    BEST,
    WORST,
    NEXT
} FitAlg;
//estado completo da memoria simulada
typedef struct {
    int tamanho; //tamanho total da memoria em bytes
    Bloco *blocos; //vetor com todos os blocos em ordem de endereco
    int qtd_blocos; //quantos blocos tem no vetor
    int proximo_id; //id que o proximo bloco alocado vai receber
    int ponteiro_next; //endereco logo apos o ultimo bloco alocado (usado no next fit)
    int iniciada; //1 depois que o init foi feito
} Memoria;
#endif
