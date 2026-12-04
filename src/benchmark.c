//teste de desempenho do simulador: roda a mesma carga com paginas normais (4 KB) e com huge pages (2 MB)
//baseado no exemplo de huge pages da aula (malloc x mmap com MAP_HUGETLB)
//so funciona no linux
//configurar huge pages: sudo sysctl -w vm.nr_hugepages=800
//verificar quantidade alocada: cat /proc/meminfo | grep Huge
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/mman.h>
#include "modelo/memoria.h"
#include "operacoes/inicializacao.h"
#include "operacoes/alocacao.h"
#include "operacoes/liberacao.h"
#include "operacoes/defrag.h"
#include "exibicao/exibicao.h"

//mesmo tamanho de buffer e mesmo passo do exemplo da aula
#define BUFFER_SIZE (212*1024*1024)
#define STRIDE 4096
//cada unidade da memoria simulada representa uma pagina de 4 KB do buffer
#define UNIDADES (BUFFER_SIZE/STRIDE)
//quantas operacoes (alloc ou free) o teste faz
#define NUM_OPERACOES 5000
//maior pedido de alloc sorteado, em unidades (2048 x 4 KB = 8 MB)
#define MAIOR_PEDIDO 2048
//semente fixa: as duas versoes sorteiam exatamente as mesmas operacoes
#define SEMENTE 42

//tempo atual em segundos (igual ao exemplo da aula)
double get_time_sec() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

//escreve um byte em cada pagina dos blocos alocados (igual ao laco do exemplo da aula)
//retorna quantas escritas foram feitas
long long escrever_blocos(Memoria *mem, char *buf, int op) {
    long long escritas = 0;
    for (int b = 0; b < mem->qtd_blocos; b++) {
        if (mem->blocos[b].livre) {
            continue;
        }
        int fim = mem->blocos[b].inicio + mem->blocos[b].tamanho;
        for (int p = mem->blocos[b].inicio; p < fim; p++) {
            buf[(size_t)p * STRIDE] = (char)(op + p);
            escritas++;
        }
    }
    return escritas;
}

//sorteia um dos blocos alocados e libera ele
void liberar_sorteado(Memoria *mem) {
    int alocados = 0;
    for (int b = 0; b < mem->qtd_blocos; b++) {
        if (!mem->blocos[b].livre) {
            alocados++;
        }
    }
    if (alocados == 0) {
        return;
    }
    int escolhido = rand() % alocados;
    for (int b = 0; b < mem->qtd_blocos; b++) {
        if (mem->blocos[b].livre) {
            continue;
        }
        if (escolhido == 0) {
            free_id(mem, mem->blocos[b].id);
            return;
        }
        escolhido--;
    }
}

//aloca um bloco de tamanho sorteado com um algoritmo sorteado (first, best, worst ou next)
//se nao couber em nenhum buraco mas couber no espaco livre total, faz defrag antes
//se nao couber nem no espaco livre total, nao aloca
void alocar_sorteado(Memoria *mem) {
    int tamanho = 1 + rand() % MAIOR_PEDIDO;
    FitAlg alg = rand() % 4;
    Estatisticas e = calcular_estatisticas(mem);
    if (e.maior_buraco < tamanho && e.livre >= tamanho) {
        defrag(mem, DEFRAG_END);
        e = calcular_estatisticas(mem);
    }
    if (e.maior_buraco >= tamanho) {
        alloc(mem, tamanho, alg);
    }
}

//roda a carga inteira escrevendo no buffer recebido
//retorna o tempo em segundos e guarda em *escritas quantas escritas foram feitas
double rodar_teste(char *buf, long long *escritas) {
    Memoria mem = {0};
    //mesma semente nas duas execucoes: mesmos sorteios, mesmas operacoes
    srand(SEMENTE);
    init(&mem, UNIDADES);
    *escritas = 0;
    double start = get_time_sec();
    for (int op = 0; op < NUM_OPERACOES; op++) {
        //1 em cada 3 operacoes e um free, as outras sao alloc
        if (rand() % 3 == 0) {
            liberar_sorteado(&mem);
        } else {
            alocar_sorteado(&mem);
        }
        *escritas += escrever_blocos(&mem, buf, op);
    }
    double tempo = get_time_sec() - start;
    encerrar(&mem);
    return tempo;
}

int main() {
    //1. reserva os dois buffers: um com paginas normais e outro com huge pages
    char *std_buf = malloc(BUFFER_SIZE);
    if (std_buf == NULL) {
        printf("Erro: não foi possível alocar o buffer normal\n");
        return 1;
    }
    char *huge_buf = mmap(NULL, BUFFER_SIZE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_HUGETLB, -1, 0);
    if (huge_buf == MAP_FAILED) {
        printf("Erro: não foi possível alocar o buffer com huge pages\n");
        printf("Configure antes: sudo sysctl -w vm.nr_hugepages=800\n");
        free(std_buf);
        return 1;
    }
    //2. primeiro toque nas paginas, fora da medicao (igual ao exemplo da aula)
    memset(std_buf, 0, BUFFER_SIZE);
    memset(huge_buf, 0, BUFFER_SIZE);
    //3. roda a mesma carga nos dois buffers
    printf("Memória simulada: %d MB (%d páginas de 4 KB)\n", BUFFER_SIZE / (1024 * 1024), UNIDADES);
    printf("Operações: %d (alloc, free e defrag sorteados com semente %d)\n\n", NUM_OPERACOES, SEMENTE);
    long long escritas_std;
    long long escritas_huge;
    double time_std = rodar_teste(std_buf, &escritas_std);
    double time_huge = rodar_teste(huge_buf, &escritas_huge);
    //4. mostra o resultado
    printf("Escritas page 4KB: %lld\n", escritas_std);
    printf("Escritas page 2MB: %lld\n\n", escritas_huge);
    printf("Tempo page 4KB: %.3f s\n", time_std);
    printf("Tempo page 2MB: %.3f s\n", time_huge);
    printf("Ganho com Huge Pages: %.1f%%\n", (time_std - time_huge) / time_std * 100);
    free(std_buf);
    munmap(huge_buf, BUFFER_SIZE);
    return 0;
}
