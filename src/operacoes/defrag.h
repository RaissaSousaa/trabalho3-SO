#ifndef DEFRAG_H
#define DEFRAG_H
#include "../modelo/memoria.h"
//opcoes do defrag
typedef enum {
    DEFRAG_INIT, //espaco livre no inicio da memoria
    DEFRAG_END, //espaco livre no fim da memoria
    DEFRAG_OPT //um buraco so, na posicao que move menos bytes
} DefragOption;
//resultado mostrado depois do defrag
typedef struct {
    int blocos_movidos; //quantos blocos mudaram de endereco
    int memoria_deslocada; //soma dos tamanhos dos blocos movidos
} ResultadoDefrag;
ResultadoDefrag defrag(Memoria *mem, DefragOption opcao);
#endif
