#include "inicializacao.h"

//cria a memoria com um unico bloco livre do tamanho todo
//se ja existia uma memoria, ela e apagada e tudo recomeca (ids e ponteiro do next fit)
//retorna 1 se deu certo e 0 se deu erro
int init(Memoria *mem, int tamanho) {
    if (tamanho <= 0) {
        printf("Erro: tamanho inválido para init (%d)\n", tamanho);
        return 0;
    }
    //apaga a memoria antiga (se tiver)
    encerrar(mem);
    //cada bloco tem pelo menos 1 byte, entao nunca vai ter mais blocos que bytes
    mem->blocos = malloc(tamanho * sizeof(Bloco));
    if (mem->blocos == NULL) {
        printf("Erro: não foi possível criar a memória de %d bytes\n", tamanho);
        return 0;
    }
    mem->tamanho = tamanho;
    mem->proximo_id = 1;
    mem->ponteiro_next = 0;
    mem->iniciada = 1;
    //no comeco a memoria inteira e um buraco so
    mem->blocos[0].id = 0;
    mem->blocos[0].inicio = 0;
    mem->blocos[0].tamanho = tamanho;
    mem->blocos[0].livre = 1;
    mem->qtd_blocos = 1;
    return 1;
}

//libera o vetor de blocos e deixa a memoria como nao iniciada
void encerrar(Memoria *mem) {
    free(mem->blocos);
    mem->blocos = NULL;
    mem->tamanho = 0;
    mem->qtd_blocos = 0;
    mem->iniciada = 0;
}

//confere se o init ja foi feito, se nao foi mostra o erro
//retorna 1 se a memoria ja existe e 0 se nao existe
int checar_init(Memoria *mem) {
    if (mem->iniciada) {
        return 1;
    }
    printf("Erro: memória não inicializada (use init primeiro)\n");
    return 0;
}
