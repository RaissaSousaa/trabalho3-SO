#include "defrag.h"
#include <stdio.h>
#include <stdlib.h>

// Compacta deixando o espaço livre no início da memória.

// Antes:
// [id=1][livre][id=3][livre]

// Depois:
// [livre][id=1][id=3]

// A ordem dos blocos alocados e seus ids são preservados.
static ResultadoDefrag defrag_init(Memoria *mem) {

    ResultadoDefrag resultado;
    resultado.blocos_movidos = 0;
    resultado.memoria_deslocada = 0;

    // Primeiro calculamos quanto da memória está ocupado.
    int ocupado = 0;

    for (int i = 0; i < mem->qtd_blocos; i++) {
        if (!mem->blocos[i].livre) {
            ocupado += mem->blocos[i].tamanho;
        }
    }

    // O espaço livre ficará no início.
    int inicio_blocos = mem->tamanho - ocupado;

    // Precisamos de um novo vetor para não sobrescrever
    // blocos que ainda serão usados durante a movimentação.
    Bloco *novos = malloc(mem->tamanho * sizeof(Bloco));

    if (novos == NULL) {
        printf("Erro: não foi possível realizar o defrag\n");
        return resultado;
    }

    int pos = 0;

    // Se existir espaço livre, ele será o primeiro bloco.
    if (inicio_blocos > 0) {
        novos[pos].id = 0;
        novos[pos].inicio = 0;
        novos[pos].tamanho = inicio_blocos;
        novos[pos].livre = 1;
        pos++;
    }

    // Os blocos alocados continuam na mesma ordem.
    int endereco = inicio_blocos;

    for (int i = 0; i < mem->qtd_blocos; i++) {

        Bloco antigo = mem->blocos[i];

        if (antigo.livre) {
            continue;
        }

        Bloco novo = antigo;

        // O bloco será colocado no novo endereço.
        novo.inicio = endereco;

        // Um bloco conta como movido somente se
        // seu endereço inicial realmente mudou.
        if (novo.inicio != antigo.inicio) {
            resultado.blocos_movidos++;
            resultado.memoria_deslocada += antigo.tamanho;
        }

        novos[pos] = novo;
        pos++;

        endereco += novo.tamanho;
    }

    // Substitui o vetor antigo pelo novo.
    free(mem->blocos);
    mem->blocos = novos;
    mem->qtd_blocos = pos;

    // Depois de qualquer defrag, o ponteiro do Next Fit volta para 0.
    mem->ponteiro_next = 0;

    return resultado;
}

static ResultadoDefrag defrag_end(Memoria *mem) {

    ResultadoDefrag resultado;
    resultado.blocos_movidos = 0;
    resultado.memoria_deslocada = 0;

    // Os blocos alocados serão colocados a partir do endereço 0.
    int endereco = 0;

    // Novo vetor de blocos.
    Bloco *novos = malloc(mem->tamanho * sizeof(Bloco));

    if (novos == NULL) {
        printf("Erro: não foi possível realizar o defrag\n");
        return resultado;
    }

    int pos = 0;

    // Percorremos os blocos na ordem atual.
    // Isso mantém a ordem relativa dos blocos alocados.
    for (int i = 0; i < mem->qtd_blocos; i++) {

        Bloco antigo = mem->blocos[i];

        if (antigo.livre) {
            continue;
        }

        Bloco novo = antigo;

        // Novo endereço começa em 0 e vai avançando.
        novo.inicio = endereco;

        // Conta somente se o endereço realmente mudou.
        if (novo.inicio != antigo.inicio) {
            resultado.blocos_movidos++;
            resultado.memoria_deslocada += antigo.tamanho;
        }

        novos[pos] = novo;
        pos++;

        endereco += novo.tamanho;
    }

    // O espaço livre restante fica no final.
    int livre = mem->tamanho - endereco;

    if (livre > 0) {
        novos[pos].id = 0;
        novos[pos].inicio = endereco;
        novos[pos].tamanho = livre;
        novos[pos].livre = 1;
        pos++;
    }

    free(mem->blocos);

    mem->blocos = novos;
    mem->qtd_blocos = pos;

    // Depois do defrag o ponteiro volta para 0.
    mem->ponteiro_next = 0;

    return resultado;
}

ResultadoDefrag defrag(Memoria *mem, DefragOption opcao) {

    ResultadoDefrag resultado;
    resultado.blocos_movidos = 0;
    resultado.memoria_deslocada = 0;

    if (!checar_init(mem)) {
        return resultado;
    }

    if (opcao == DEFRAG_INIT) {
        return defrag_init(mem);
    }

    if (opcao == DEFRAG_END) {
        return defrag_end(mem);
    }

    printf("Erro: opção de defrag ainda não implementada\n");

    return resultado;
}