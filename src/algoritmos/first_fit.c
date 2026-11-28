#include "first_fit.h"

//first fit: pega o primeiro buraco (menor endereco) onde o pedido cabe
//retorna a posicao do buraco no vetor ou -1 se nenhum servir
int buscar_first_fit(Memoria *mem, int tamanho) {
    for (int i = 0; i < mem->qtd_blocos; i++) {
        if (mem->blocos[i].livre && mem->blocos[i].tamanho >= tamanho) {
            return i;
        }
    }
    return -1;
}
