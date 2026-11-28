#include "alocacao.h"

//coloca um bloco novo na posicao pos do vetor
//os blocos de pos em diante andam uma casa para a direita
void inserir_bloco(Memoria *mem, int pos, Bloco novo) {
    for (int i = mem->qtd_blocos; i > pos; i--) {
        mem->blocos[i] = mem->blocos[i - 1];
    }
    mem->blocos[pos] = novo;
    mem->qtd_blocos++;
}

//aloca um bloco de "tamanho" bytes usando o algoritmo escolhido
//retorna o id do bloco novo ou -1 se der erro (e a memoria nao muda)
int alloc(Memoria *mem, int tamanho, FitAlg alg) {
    if (!checar_init(mem)) {
        return -1;
    }
    if (tamanho <= 0) {
        printf("Erro: tamanho inválido para alloc (%d)\n", tamanho);
        return -1;
    }
    //cada algoritmo so escolhe o buraco, o resto e igual para todos
    int pos;
    if (alg == FIRST) {
        pos = buscar_first_fit(mem, tamanho);
    } else if (alg == BEST) {
        pos = buscar_best_fit(mem, tamanho);
    } else if (alg == WORST) {
        pos = buscar_worst_fit(mem, tamanho);
    } else {
        //next fit fica com outra parte do trabalho
        printf("Erro: Next Fit ainda não implementado\n");
        return -1;
    }
    //nenhum buraco comporta o pedido
    if (pos == -1) {
        Estatisticas e = calcular_estatisticas(mem);
        printf("Erro: sem espaço contíguo para %d bytes (livre total: %d, maior buraco: %d)\n", tamanho, e.livre, e.maior_buraco);
        return -1;
    }
    //se sobrar espaco no buraco, a sobra vira um buraco novo logo depois
    if (mem->blocos[pos].tamanho > tamanho) {
        Bloco sobra;
        sobra.id = 0;
        sobra.inicio = mem->blocos[pos].inicio + tamanho;
        sobra.tamanho = mem->blocos[pos].tamanho - tamanho;
        sobra.livre = 1;
        inserir_bloco(mem, pos + 1, sobra);
    }
    //o bloco alocado fica no inicio do buraco escolhido
    mem->blocos[pos].id = mem->proximo_id;
    mem->blocos[pos].tamanho = tamanho;
    mem->blocos[pos].livre = 0;
    //ids sao sequenciais e nunca voltam (so aumenta quando a alocacao da certo)
    mem->proximo_id++;
    //o ponteiro do next fit vai para logo depois do ultimo bloco alocado
    mem->ponteiro_next = mem->blocos[pos].inicio + tamanho;
    return mem->blocos[pos].id;
}
