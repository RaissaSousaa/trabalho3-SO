#ifndef ESTATISTICAS_H
#define ESTATISTICAS_H
//numeros mostrados no stats
typedef struct {
    int total; //tamanho total da memoria
    int ocupado; //soma dos blocos alocados
    int livre; //soma dos buracos
    int buracos; //quantidade de buracos (fragmentacao externa)
    int maior_buraco; //tamanho do maior buraco
    double uso; //ocupado / total em porcentagem
} Estatisticas;
#endif
