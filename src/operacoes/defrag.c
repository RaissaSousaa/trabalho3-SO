#include <stdio.h>
#include <stdlib.h>
#include "defrag.h"
#include "inicializacao.h"

//conta quantos blocos estao alocados
int contar_alocados(Memoria *mem) {
    int n = 0;
    for (int i = 0; i < mem->qtd_blocos; i++) {
        if (!mem->blocos[i].livre) {
            n++;
        }
    }
    return n;
}

//os k primeiros blocos alocados ficam colados no inicio e os outros colados no fim
//todo o espaco livre vira um buraco so, entre os dois grupos
//aplicar = 0 so calcula o resultado, aplicar = 1 tambem muda a memoria
ResultadoDefrag mover_blocos(Memoria *mem, int k, int aplicar) {
    ResultadoDefrag r = {0, 0};
    Bloco *novos = malloc(mem->tamanho * sizeof(Bloco));
    if (novos == NULL) {
        printf("Erro: não foi possível realizar o defrag\n");
        return r;
    }
    //quanto espaco livre existe no total
    int livre = mem->tamanho;
    for (int i = 0; i < mem->qtd_blocos; i++) {
        if (!mem->blocos[i].livre) {
            livre -= mem->blocos[i].tamanho;
        }
    }
    Bloco buraco = {0, 0, livre, 1};
    int qtd = 0;
    int j = 0; //posicao do bloco entre os alocados
    int endereco = 0;
    for (int i = 0; i < mem->qtd_blocos; i++) {
        Bloco b = mem->blocos[i];
        if (b.livre) {
            continue;
        }
        //antes do bloco k entra o buraco
        if (j == k && livre > 0) {
            buraco.inicio = endereco;
            novos[qtd] = buraco;
            qtd++;
            endereco += livre;
        }
        //um bloco so conta como movido se o endereco mudou
        if (b.inicio != endereco) {
            r.blocos_movidos++;
            r.memoria_deslocada += b.tamanho;
        }
        b.inicio = endereco;
        novos[qtd] = b;
        qtd++;
        endereco += b.tamanho;
        j++;
    }
    //se k for a quantidade de blocos, o buraco fica no fim
    if (j == k && livre > 0) {
        buraco.inicio = endereco;
        novos[qtd] = buraco;
        qtd++;
    }
    if (aplicar) {
        free(mem->blocos);
        mem->blocos = novos;
        mem->qtd_blocos = qtd;
    } else {
        free(novos);
    }
    return r;
}

//compacta a memoria mantendo a ordem e os ids dos blocos
//init: espaco livre no inicio | end: espaco livre no fim
//opt: testa todos os k e usa o que move menos bytes (em empate, o maior k)
ResultadoDefrag defrag(Memoria *mem, DefragOption opcao) {
    ResultadoDefrag r = {0, 0};
    if (!checar_init(mem)) {
        return r;
    }
    int n = contar_alocados(mem);
    int k = 0;
    if (opcao == DEFRAG_END) {
        k = n;
    } else if (opcao == DEFRAG_OPT) {
        int melhor = mover_blocos(mem, 0, 0).memoria_deslocada;
        for (int t = 1; t <= n; t++) {
            int custo = mover_blocos(mem, t, 0).memoria_deslocada;
            if (custo <= melhor) {
                melhor = custo;
                k = t;
            }
        }
    }
    r = mover_blocos(mem, k, 1);
    //depois do defrag o ponteiro do next fit volta para 0
    mem->ponteiro_next = 0;
    return r;
}
