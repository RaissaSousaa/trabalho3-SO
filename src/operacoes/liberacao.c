#include "liberacao.h"

//tira o bloco da posicao pos do vetor
//os blocos depois dele andam uma casa para a esquerda
void remover_bloco(Memoria *mem, int pos) {
    for (int i = pos; i < mem->qtd_blocos - 1; i++) {
        mem->blocos[i] = mem->blocos[i + 1];
    }
    mem->qtd_blocos--;
}

//coalescencia: junta buracos que estao um do lado do outro
//retorna quantas juncoes foram feitas
int coalescer(Memoria *mem) {
    int juncoes = 0;
    int i = 0;
    while (i < mem->qtd_blocos - 1) {
        if (mem->blocos[i].livre && mem->blocos[i + 1].livre) {
            //o buraco da esquerda engole o da direita
            mem->blocos[i].tamanho += mem->blocos[i + 1].tamanho;
            remover_bloco(mem, i + 1);
            juncoes++;
        } else {
            i++;
        }
    }
    return juncoes;
}

//marca o bloco da posicao pos como livre e junta com os buracos vizinhos
void liberar_bloco(Memoria *mem, int pos) {
    mem->blocos[pos].livre = 1;
    mem->blocos[pos].id = 0;
    coalescer(mem);
}

//libera o bloco alocado que tem esse id
//retorna 1 se liberou e 0 se deu erro (e a memoria nao muda)
int free_id(Memoria *mem, int id) {
    if (!checar_init(mem)) {
        return 0;
    }
    for (int i = 0; i < mem->qtd_blocos; i++) {
        if (!mem->blocos[i].livre && mem->blocos[i].id == id) {
            liberar_bloco(mem, i);
            return 1;
        }
    }
    printf("Erro: não existe bloco alocado com id %d\n", id);
    return 0;
}

//libera o bloco alocado que comeca exatamente nesse endereco
//retorna 1 se liberou e 0 se deu erro (e a memoria nao muda)
int free_addr(Memoria *mem, int endereco) {
    if (!checar_init(mem)) {
        return 0;
    }
    for (int i = 0; i < mem->qtd_blocos; i++) {
        if (!mem->blocos[i].livre && mem->blocos[i].inicio == endereco) {
            liberar_bloco(mem, i);
            return 1;
        }
    }
    printf("Erro: o endereço %d não é o início de um bloco alocado\n", endereco);
    return 0;
}
