#include "worst_fit.h"

//worst fit: pega o maior buraco onde o pedido cabe
//em empate fica o de menor endereco (por isso usa > e nao >=)
//retorna a posicao do buraco no vetor ou -1 se nenhum servir
int buscar_worst_fit(Memoria *mem, int tamanho) {
    int escolhido = -1;
    for (int i = 0; i < mem->qtd_blocos; i++) {
        if (mem->blocos[i].livre && mem->blocos[i].tamanho >= tamanho) {
            if (escolhido == -1 || mem->blocos[i].tamanho > mem->blocos[escolhido].tamanho) {
                escolhido = i;
            }
        }
    }
    return escolhido;
}
