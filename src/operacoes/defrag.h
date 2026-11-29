#ifndef DEFRAG_H
#define DEFRAG_H

#include "../modelo/memoria.h"

typedef enum {
    DEFRAG_INIT,
    DEFRAG_END,
    DEFRAG_OPT
} DefragOption;

typedef struct {
    int blocos_movidos;
    int memoria_deslocada;
} ResultadoDefrag;

ResultadoDefrag defrag(Memoria *mem, DefragOption opcao);

#endif