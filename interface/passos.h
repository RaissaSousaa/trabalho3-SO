#ifndef PASSOS_H
#define PASSOS_H
#include "../src/modelo/memoria.h"
#include "../src/simulacao/historico.h"
#define MAX_PASSOS 1000
#define MAX_EXAMINADOS 64
//tipos de comando
#define TIPO_INIT 1
#define TIPO_ALLOC 2
#define TIPO_FREE 3
#define TIPO_DEFRAG 4
#define TIPO_OUTRO 5
//tudo que a tela precisa saber sobre um passo
typedef struct {
    char comando[100]; //linha do roteiro
    char mensagem[150]; //o que aconteceu
    char detalhe[200]; //informacao extra (coalescencia, blocos movidos)
    int erro; //1 se o comando deu erro
    int tipo; //TIPO_INIT, TIPO_ALLOC...
    int alvo_inicio; //bloco alocado ou liberado (-1 se nao tem)
    int alvo_tamanho;
    int buraco_inicio; //buraco escolhido no alloc ou buraco que sobrou depois do free (-1 se nao tem)
    int buraco_tamanho;
    int qtd_examinados; //buracos que o alloc olhou, na ordem
    int examinados_inicio[MAX_EXAMINADOS];
    int examinados_tamanho[MAX_EXAMINADOS];
} Passo;
//roteiro carregado com todos os passos ja executados
typedef struct {
    char nome[256]; //nome do arquivo
    Passo passos[MAX_PASSOS + 1]; //passos[0] e o estado antes do primeiro comando
    int total; //quantidade de comandos do roteiro
    Historico historico; //copia da memoria depois de cada passo
    Memoria mem; //memoria que aparece na tela
} Roteiro;
int carregar_roteiro(Roteiro *r, const char *arquivo);
void liberar_roteiro(Roteiro *r);
Memoria *estado_antes(Roteiro *r);
int inicio_do_id(Memoria *mem, int id);
#endif
