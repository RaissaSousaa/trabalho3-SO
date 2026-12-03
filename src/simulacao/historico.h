#ifndef HISTORICO_H
#define HISTORICO_H
#include "../modelo/memoria.h"
//guarda uma copia da memoria para cada passo (usado no voltar da simulacao)
typedef struct {
    Memoria *estados; //vetor com as copias da memoria
    int qtd_estados; //quantas copias foram guardadas
    int capacidade; //tamanho atual do vetor
    int atual; //copia que esta sendo mostrada
} Historico;
void inicializar_historico(Historico *historico);
int iniciar_historico(Historico *historico, const Memoria *mem);
int salvar_estado(Historico *historico, const Memoria *mem);
int estado_anterior(Historico *historico, Memoria *mem);
int estado_proximo(Historico *historico, Memoria *mem);
int estado_inicial(Historico *historico, Memoria *mem);
void destruir_historico(Historico *historico);
#endif
