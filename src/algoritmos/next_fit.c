#include "next_fit.h"

// Next Fit:
// A busca começa pelo primeiro buraco cujo fim é maior que o ponteiro.
// Se chegar ao fim da memória, volta para o início.
// O primeiro buraco encontrado onde o pedido cabe é escolhido.

// Importante:
// Se o ponteiro estiver dentro de um buraco, o buraco inteiro é examinado.
// Ou seja, não começamos a procurar a partir do ponteiro dentro do buraco.
// O bloco sempre será colocado no início do buraco.
int buscar_next_fit(Memoria *mem, int tamanho) {

    // Primeiro procura os buracos que estão a partir do ponteiro
    // na ordem crescente de endereço.
    for (int i = 0; i < mem->qtd_blocos; i++) {

        Bloco b = mem->blocos[i];

        if (!b.livre) {
            continue;
        }

        // O fim do buraco é:
        // inicio + tamanho
        //
        // Se o fim for maior que o ponteiro,
        // esse é um buraco que deve ser examinado nesta primeira volta.
        if (b.inicio + b.tamanho > mem->ponteiro_next) {

            if (b.tamanho >= tamanho) {
                return i;
            }
        }
    }

    // Se não encontrou, volta para o início da memória.
    // Agora examinamos os buracos cujo fim é menor ou igual
    // ao ponteiro.
    for (int i = 0; i < mem->qtd_blocos; i++) {

        Bloco b = mem->blocos[i];

        if (!b.livre) {
            continue;
        }

        if (b.inicio + b.tamanho <= mem->ponteiro_next) {

            if (b.tamanho >= tamanho) {
                return i;
            }
        }
    }

    return -1;
}