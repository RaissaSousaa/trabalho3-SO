#include "next_fit.h"

//next fit: comeca a busca no primeiro buraco que termina depois do ponteiro
//(o buraco onde o ponteiro esta e olhado inteiro) e segue em ordem de endereco
//se chegar no fim da memoria, volta para o inicio
//retorna a posicao do buraco no vetor ou -1 se nenhum servir
int buscar_next_fit(Memoria *mem, int tamanho) {
    //primeira volta: buracos que terminam depois do ponteiro
    for (int i = 0; i < mem->qtd_blocos; i++) {
        Bloco b = mem->blocos[i];
        if (b.livre && b.inicio + b.tamanho > mem->ponteiro_next && b.tamanho >= tamanho) {
            return i;
        }
    }
    //segunda volta: do inicio da memoria ate o ponteiro
    for (int i = 0; i < mem->qtd_blocos; i++) {
        Bloco b = mem->blocos[i];
        if (b.livre && b.inicio + b.tamanho <= mem->ponteiro_next && b.tamanho >= tamanho) {
            return i;
        }
    }
    return -1;
}
