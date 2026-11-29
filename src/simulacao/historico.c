#include "historico.h"

#include <stdlib.h>
#include <string.h>

#define CAPACIDADE_INICIAL 10


// Faz uma cópia completa da memória.
// Não podemos fazer simplesmente:
//     destino = *origem;
// porque "blocos" é um ponteiro.
// Nesse caso teríamos duas Memorias apontando para o mesmo vetor.
// Por isso fazemos uma cópia profunda (deep copy).

static int copiar_memoria(const Memoria *origem, Memoria *destino) {

    // Copia os campos simples da estrutura.
    destino->tamanho = origem->tamanho;
    destino->qtd_blocos = origem->qtd_blocos;
    destino->proximo_id = origem->proximo_id;
    destino->ponteiro_next = origem->ponteiro_next;
    destino->iniciada = origem->iniciada;

    // Se não existem blocos, não precisamos alocar vetor.
    if (origem->blocos == NULL || origem->qtd_blocos == 0) {
        destino->blocos = NULL;
        return 1;
    }

    destino->blocos = malloc(origem->qtd_blocos * sizeof(Bloco));

    if (destino->blocos == NULL) {
        return 0;
    }

    memcpy(
        destino->blocos,
        origem->blocos,
        origem->qtd_blocos * sizeof(Bloco)
    );

    return 1;
}


// Libera os blocos de uma memória que está sendo usada
// como estado do histórico.
static void liberar_memoria_estado(Memoria *mem) {

    free(mem->blocos);

    mem->blocos = NULL;
    mem->tamanho = 0;
    mem->qtd_blocos = 0;
    mem->proximo_id = 0;
    mem->ponteiro_next = 0;
    mem->iniciada = 0;
}


// Garante espaço para armazenar mais um estado.
static int aumentar_capacidade(Historico *historico) {

    if (historico->qtd_estados < historico->capacidade) {
        return 1;
    }

    int nova_capacidade;

    if (historico->capacidade == 0) {
        nova_capacidade = CAPACIDADE_INICIAL;
    } else {
        nova_capacidade = historico->capacidade * 2;
    }

    Memoria *novo = realloc(
        historico->estados,
        nova_capacidade * sizeof(Memoria)
    );

    if (novo == NULL) {
        return 0;
    }

    historico->estados = novo;
    historico->capacidade = nova_capacidade;

    return 1;
}


// Remove os estados que estavam depois do estado atual.
// Isso é importante quando fazemos:
// Estado 0 → Estado 1 → Estado 2 → Estado 3
// voltamos para Estado 1
// e depois executamos um novo comando.
// O Estado 2 e o Estado 3 deixam de fazer parte do caminho atual.

static void remover_estados_futuros(Historico *historico) {

    for (int i = historico->atual + 1;
         i < historico->qtd_estados;
         i++) {

        liberar_memoria_estado(&historico->estados[i]);
    }

    historico->qtd_estados = historico->atual + 1;
}


// Substitui a memória atual pela cópia de um estado.
static int restaurar_estado(
    Memoria *mem,
    const Memoria *estado
) {

    Memoria nova_memoria;

    if (!copiar_memoria(estado, &nova_memoria)) {
        return 0;
    }

    // A memória que estava sendo usada deixa de ser necessária.
    free(mem->blocos);

    // A partir daqui a memória atual passa a ser a cópia.
    *mem = nova_memoria;

    return 1;
}


// Funções Públicas.
void inicializar_historico(Historico *historico) {

    historico->estados = NULL;
    historico->qtd_estados = 0;
    historico->capacidade = 0;
    historico->atual = -1;
}


// Salva o estado inicial da memória.
//
// Esse estado representa a situação ANTES do primeiro comando
// do roteiro.
int iniciar_historico(
    Historico *historico,
    const Memoria *mem
) {

    inicializar_historico(historico);

    if (!aumentar_capacidade(historico)) {
        return 0;
    }

    if (!copiar_memoria(
            mem,
            &historico->estados[0])) {

        free(historico->estados);

        historico->estados = NULL;
        historico->capacidade = 0;

        return 0;
    }

    historico->qtd_estados = 1;
    historico->atual = 0;

    return 1;
}


// Salva o estado atual da memória.
//
// Normalmente será chamado depois que um comando do roteiro
// for executado.
int salvar_estado(
    Historico *historico,
    const Memoria *mem
) {

    // Se voltamos para trás e executamos um novo comando,
    // os estados futuros precisam ser descartados.
    if (historico->atual < historico->qtd_estados - 1) {
        remover_estados_futuros(historico);
    }

    if (!aumentar_capacidade(historico)) {
        return 0;
    }

    int nova_posicao = historico->qtd_estados;

    if (!copiar_memoria(
            mem,
            &historico->estados[nova_posicao])) {

        return 0;
    }

    historico->qtd_estados++;
    historico->atual = nova_posicao;

    return 1;
}


// Volta um passo.
int estado_anterior(
    Historico *historico,
    Memoria *mem
) {

    if (historico->atual <= 0) {
        return 0;
    }

    historico->atual--;

    return restaurar_estado(
        mem,
        &historico->estados[historico->atual]
    );
}


// Avança um passo.
int estado_proximo(
    Historico *historico,
    Memoria *mem
) {

    if (historico->atual >= historico->qtd_estados - 1) {
        return 0;
    }

    historico->atual++;

    return restaurar_estado(
        mem,
        &historico->estados[historico->atual]
    );
}


// Volta para o estado antes do primeiro comando.
int estado_inicial(
    Historico *historico,
    Memoria *mem
) {

    if (historico->qtd_estados == 0) {
        return 0;
    }

    historico->atual = 0;

    return restaurar_estado(
        mem,
        &historico->estados[0]
    );
}


// Libera todos os estados armazenados.
void destruir_historico(Historico *historico) {

    for (int i = 0; i < historico->qtd_estados; i++) {
        liberar_memoria_estado(&historico->estados[i]);
    }

    free(historico->estados);

    historico->estados = NULL;
    historico->qtd_estados = 0;
    historico->capacidade = 0;
    historico->atual = -1;
}