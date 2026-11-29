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

static ResultadoDefrag defrag_opt(Memoria *mem) {

    ResultadoDefrag resultado;
    resultado.blocos_movidos = 0;
    resultado.memoria_deslocada = 0;

    
    // Primeiro pegamos somente os blocos ocupados,
    // ignorando os buracos existentes.
    int qtd_ocupados = 0;

    for (int i = 0; i < mem->qtd_blocos; i++) {
        if (!mem->blocos[i].livre) {
            qtd_ocupados++;
        }
    }

    Bloco *ocupados = NULL;

    if (qtd_ocupados > 0) {

        ocupados = malloc(qtd_ocupados * sizeof(Bloco));

        if (ocupados == NULL) {
            printf("Erro: não foi possível realizar o defrag\n");
            return resultado;
        }

        int pos = 0;

        for (int i = 0; i < mem->qtd_blocos; i++) {

            if (!mem->blocos[i].livre) {
                ocupados[pos] = mem->blocos[i];
                pos++;
            }
        }
    }

    // Testa todos os possíveis valores de k.
    //  k = 0       -> todos os blocos no final
    //  k = qtd     -> todos os blocos no início
    int melhor_k = 0;
    int melhor_custo = -1;

    for (int k = 0; k <= qtd_ocupados; k++) {

        int custo = 0;

        // Os k primeiros blocos ficam no início.
        int endereco = 0;

        for (int i = 0; i < k; i++) {

            if (ocupados[i].inicio != endereco) {
                custo += ocupados[i].tamanho;
            }

            endereco += ocupados[i].tamanho;
        }

        // Os blocos restantes ficam no final. 
        // Primeiro descobrimos onde começa o grupo
        // que ficará no final.
        int tamanho_sufixo = 0;

        for (int i = k; i < qtd_ocupados; i++) {
            tamanho_sufixo += ocupados[i].tamanho;
        }

        endereco = mem->tamanho - tamanho_sufixo;

        for (int i = k; i < qtd_ocupados; i++) {

            if (ocupados[i].inicio != endereco) {
                custo += ocupados[i].tamanho;
            }

            endereco += ocupados[i].tamanho;
        }

        // Escolhe o menor custo.
        // Em caso de empate, escolhe o maior k.
        
        if (melhor_custo == -1 ||
            custo < melhor_custo ||
            (custo == melhor_custo && k > melhor_k)) {

            melhor_custo = custo;
            melhor_k = k;
        }
    }

    // Agora que descobrimos o melhor k,
    // construímos a nova memória.
    Bloco *novos = malloc((qtd_ocupados + 1) * sizeof(Bloco));

    if (novos == NULL) {
        free(ocupados);

        printf("Erro: não foi possível realizar o defrag\n");
        return resultado;
    }

    int pos = 0;

    // Primeiro grupo: os k primeiros blocos
    // ficam colados no início.
    int endereco_inicio = 0;

    for (int i = 0; i < melhor_k; i++) {

        Bloco novo = ocupados[i];

        novo.inicio = endereco_inicio;

        if (novo.inicio != ocupados[i].inicio) {
            resultado.blocos_movidos++;
            resultado.memoria_deslocada += novo.tamanho;
        }

        novos[pos] = novo;
        pos++;

        endereco_inicio += novo.tamanho;
    }

    // Descobrimos onde começa o grupo final.
    int tamanho_sufixo = 0;

    for (int i = melhor_k; i < qtd_ocupados; i++) {
        tamanho_sufixo += ocupados[i].tamanho;
    }

    int endereco_final = mem->tamanho - tamanho_sufixo;

    // O espaço entre os dois grupos vira
    // o único buraco da memória.
    int tamanho_buraco = endereco_final - endereco_inicio;

    if (tamanho_buraco > 0) {

        novos[pos].id = 0;
        novos[pos].inicio = endereco_inicio;
        novos[pos].tamanho = tamanho_buraco;
        novos[pos].livre = 1;

        pos++;
    }

    // Segundo grupo: os blocos restantes
    // ficam colados no final.
    for (int i = melhor_k; i < qtd_ocupados; i++) {

        Bloco novo = ocupados[i];

        novo.inicio = endereco_final;

        if (novo.inicio != ocupados[i].inicio) {
            resultado.blocos_movidos++;
            resultado.memoria_deslocada += novo.tamanho;
        }

        novos[pos] = novo;
        pos++;

        endereco_final += novo.tamanho;
    }

    free(mem->blocos);
    free(ocupados);

    mem->blocos = novos;
    mem->qtd_blocos = pos;

    // O Next Fit sempre volta para o endereço 0.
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

    if (opcao == DEFRAG_OPT) {
        return defrag_opt(mem);
    }

    printf("Erro: opção de defrag ainda não implementada\n");

    return resultado;
}