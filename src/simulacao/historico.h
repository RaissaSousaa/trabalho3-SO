#ifndef HISTORICO_H
#define HISTORICO_H

#include "../modelo/memoria.h"

typedef struct {
    Memoria *estados;  // vetor de estados completos da memória
    int qtd_estados;   // quantidade de estados armazenados
    int capacidade;    // capacidade atual do vetor
    int atual;         // índice do estado atualmente exibido
} Historico;

// Inicializa o histórico vazio
void inicializar_historico(Historico *historico);

// Salva o estado atual da memória como primeiro estado
int iniciar_historico(Historico *historico, const Memoria *mem);

// Salva um novo estado da memória
int salvar_estado(Historico *historico, const Memoria *mem);

// Volta um estado.
// Retorna 1 se conseguiu voltar e 0 se já estiver no primeiro.
int estado_anterior(Historico *historico, Memoria *mem);

// Avança um estado.
// Retorna 1 se conseguiu avançar e 0 se já estiver no último.
int estado_proximo(Historico *historico, Memoria *mem);

// Volta para o estado inicial.
int estado_inicial(Historico *historico, Memoria *mem);

// Libera toda a memória usada pelo histórico.
void destruir_historico(Historico *historico);

#endif