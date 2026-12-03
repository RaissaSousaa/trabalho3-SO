#include <stdlib.h>
#include <string.h>
#include "historico.h"

//copia a memoria inteira, inclusive o vetor de blocos
//(so fazer destino = *origem nao serve, porque as duas iam usar o mesmo vetor)
//retorna 1 se deu certo e 0 se faltou memoria
static int copiar_memoria(const Memoria *origem, Memoria *destino) {
    *destino = *origem;
    destino->blocos = NULL;
    if (origem->blocos == NULL || origem->qtd_blocos == 0) {
        return 1;
    }
    destino->blocos = malloc(origem->qtd_blocos * sizeof(Bloco));
    if (destino->blocos == NULL) {
        return 0;
    }
    memcpy(destino->blocos, origem->blocos, origem->qtd_blocos * sizeof(Bloco));
    return 1;
}

//apaga uma copia guardada no historico
static void liberar_copia(Memoria *mem) {
    free(mem->blocos);
    memset(mem, 0, sizeof(Memoria));
}

//aumenta o vetor de copias quando ele esta cheio
static int aumentar_capacidade(Historico *historico) {
    if (historico->qtd_estados < historico->capacidade) {
        return 1;
    }
    int nova_capacidade = historico->capacidade * 2;
    if (nova_capacidade == 0) {
        nova_capacidade = 10;
    }
    Memoria *novo = realloc(historico->estados, nova_capacidade * sizeof(Memoria));
    if (novo == NULL) {
        return 0;
    }
    historico->estados = novo;
    historico->capacidade = nova_capacidade;
    return 1;
}

//troca a memoria atual por uma copia de um estado guardado
static int restaurar_estado(Memoria *mem, const Memoria *estado) {
    Memoria nova;
    if (!copiar_memoria(estado, &nova)) {
        return 0;
    }
    free(mem->blocos);
    *mem = nova;
    return 1;
}

//deixa o historico vazio
void inicializar_historico(Historico *historico) {
    historico->estados = NULL;
    historico->qtd_estados = 0;
    historico->capacidade = 0;
    historico->atual = -1;
}

//comeca o historico guardando o estado antes do primeiro comando
int iniciar_historico(Historico *historico, const Memoria *mem) {
    inicializar_historico(historico);
    if (!aumentar_capacidade(historico) || !copiar_memoria(mem, &historico->estados[0])) {
        free(historico->estados);
        inicializar_historico(historico);
        return 0;
    }
    historico->qtd_estados = 1;
    historico->atual = 0;
    return 1;
}

//guarda o estado da memoria depois de um comando
//se tinha voltado passos antes, os estados que estavam na frente sao descartados
int salvar_estado(Historico *historico, const Memoria *mem) {
    for (int i = historico->atual + 1; i < historico->qtd_estados; i++) {
        liberar_copia(&historico->estados[i]);
    }
    historico->qtd_estados = historico->atual + 1;
    if (!aumentar_capacidade(historico)) {
        return 0;
    }
    if (!copiar_memoria(mem, &historico->estados[historico->qtd_estados])) {
        return 0;
    }
    historico->atual = historico->qtd_estados;
    historico->qtd_estados++;
    return 1;
}

//volta um passo (retorna 0 se ja estiver no primeiro)
int estado_anterior(Historico *historico, Memoria *mem) {
    if (historico->atual <= 0) {
        return 0;
    }
    historico->atual--;
    return restaurar_estado(mem, &historico->estados[historico->atual]);
}

//avanca um passo (retorna 0 se ja estiver no ultimo)
int estado_proximo(Historico *historico, Memoria *mem) {
    if (historico->atual >= historico->qtd_estados - 1) {
        return 0;
    }
    historico->atual++;
    return restaurar_estado(mem, &historico->estados[historico->atual]);
}

//volta para o estado antes do primeiro comando
int estado_inicial(Historico *historico, Memoria *mem) {
    if (historico->qtd_estados == 0) {
        return 0;
    }
    historico->atual = 0;
    return restaurar_estado(mem, &historico->estados[0]);
}

//apaga todas as copias guardadas
void destruir_historico(Historico *historico) {
    for (int i = 0; i < historico->qtd_estados; i++) {
        liberar_copia(&historico->estados[i]);
    }
    free(historico->estados);
    inicializar_historico(historico);
}
