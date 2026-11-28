#include "exibicao.h"

//calcula os numeros do stats (tambem usado na mensagem de erro do alloc)
Estatisticas calcular_estatisticas(Memoria *mem) {
    Estatisticas e;
    e.total = mem->tamanho;
    e.ocupado = 0;
    e.buracos = 0;
    e.maior_buraco = 0;
    for (int i = 0; i < mem->qtd_blocos; i++) {
        if (mem->blocos[i].livre) {
            e.buracos++;
            if (mem->blocos[i].tamanho > e.maior_buraco) {
                e.maior_buraco = mem->blocos[i].tamanho;
            }
        } else {
            e.ocupado += mem->blocos[i].tamanho;
        }
    }
    e.livre = e.total - e.ocupado;
    e.uso = 0;
    if (e.total > 0) {
        e.uso = 100.0 * e.ocupado / e.total;
    }
    return e;
}

//monta as duas linhas do mapa, um caractere por byte
//uso: # para byte ocupado e . para byte livre
//ids: numero do bloco dono do byte (so cabe 1 caractere, entao usa o ultimo digito do id)
//os dois vetores precisam ter espaco para tamanho + 1 caracteres
void montar_mapa(Memoria *mem, char *uso, char *ids) {
    for (int i = 0; i < mem->qtd_blocos; i++) {
        Bloco b = mem->blocos[i];
        for (int j = b.inicio; j < b.inicio + b.tamanho; j++) {
            if (b.livre) {
                uso[j] = '.';
                ids[j] = '.';
            } else {
                uso[j] = '#';
                ids[j] = '0' + b.id % 10;
            }
        }
    }
    uso[mem->tamanho] = '\0';
    ids[mem->tamanho] = '\0';
}

//imprime uma linha de tracos
void imprimir_tracos(int quantidade) {
    for (int i = 0; i < quantidade; i++) {
        printf("-");
    }
    printf("\n");
}

//mostra o mapa da memoria, os blocos ativos e as estatisticas (igual ao exemplo do enunciado)
void show(Memoria *mem) {
    if (!checar_init(mem)) {
        return;
    }
    char *uso = malloc(mem->tamanho + 1);
    char *ids = malloc(mem->tamanho + 1);
    if (uso == NULL || ids == NULL) {
        printf("Erro: sem memória para montar o mapa\n");
        free(uso);
        free(ids);
        return;
    }
    montar_mapa(mem, uso, ids);
    printf("Mapa de Memória (%d bytes)\n", mem->tamanho);
    imprimir_tracos(mem->tamanho + 2);
    printf("[%s]\n", uso);
    printf("[%s]\n", ids);
    imprimir_tracos(mem->tamanho + 2);
    printf("\n\n");
    //lista os blocos alocados em ordem de endereco
    printf("Blocos ativos:");
    int achou = 0;
    for (int i = 0; i < mem->qtd_blocos; i++) {
        Bloco b = mem->blocos[i];
        if (!b.livre) {
            if (achou) {
                printf(" |");
            }
            //nao tem fragmentacao interna, entao usado = tamanho do bloco
            printf(" [id=%d] @%d +%dB (usado=%dB)", b.id, b.inicio, b.tamanho, b.tamanho);
            achou = 1;
        }
    }
    if (!achou) {
        printf(" nenhum");
    }
    printf("\n");
    stats(mem);
    free(uso);
    free(ids);
}

//mostra as estatisticas de uso e de fragmentacao externa
void stats(Memoria *mem) {
    if (!checar_init(mem)) {
        return;
    }
    Estatisticas e = calcular_estatisticas(mem);
    printf("== Estatísticas ==\n");
    printf("Tamanho total: %d bytes\n", e.total);
    printf("Ocupado: %d bytes | Livre: %d bytes\n", e.ocupado, e.livre);
    printf("Buracos (fragmentação externa): %d\n", e.buracos);
    printf("Maior buraco livre: %d bytes\n", e.maior_buraco);
    printf("Uso efetivo: %.2f%%\n", e.uso);
}
