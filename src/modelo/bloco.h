#ifndef BLOCO_H
#define BLOCO_H
//um pedaco da memoria, pode estar livre (buraco) ou alocado
typedef struct {
    int id; //id do bloco alocado (0 quando esta livre)
    int inicio; //endereco onde o bloco comeca
    int tamanho; //tamanho do bloco em bytes
    int livre; //1 se for buraco, 0 se estiver alocado
} Bloco;
#endif
