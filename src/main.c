#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "modelo/memoria.h"
#include "operacoes/inicializacao.h"
#include "operacoes/alocacao.h"
#include "operacoes/liberacao.h"
#include "operacoes/defrag.h"
#include "exibicao/exibicao.h"

//transforma o nome do algoritmo no enum
//retorna -1 se o nome nao existir
int algoritmo_pelo_nome(char *nome) {
    if (strcmp(nome, "first") == 0) {
        return FIRST;
    }
    if (strcmp(nome, "best") == 0) {
        return BEST;
    }
    if (strcmp(nome, "worst") == 0) {
        return WORST;
    }
    if (strcmp(nome, "next") == 0) {
        return NEXT;
    }
    return -1;
}

//diz se a linha esta vazia ou e comentario (comeca com #)
int linha_ignorada(char *linha) {
    char primeira[2];
    if (sscanf(linha, "%1s", primeira) != 1) {
        return 1;
    }
    return primeira[0] == '#';
}

//executa uma linha de comando
//retorna 0 quando o usuario pede para sair e 1 para continuar
int executar_comando(Memoria *mem, char *linha) {
    char comando[32];
    char nome[32];
    int numero;
    if (linha_ignorada(linha)) {
        return 1;
    }
    sscanf(linha, "%31s", comando);
    if (strcmp(comando, "init") == 0) {
        if (sscanf(linha, "%*s %d", &numero) == 1) {
            init(mem, numero);
        } else {
            printf("Uso: init <tamanho>\n");
        }
    } else if (strcmp(comando, "alloc") == 0) {
        if (sscanf(linha, "%*s %d %31s", &numero, nome) == 2 && algoritmo_pelo_nome(nome) != -1) {
            alloc(mem, numero, algoritmo_pelo_nome(nome));
        } else {
            printf("Uso: alloc <tamanho> <first|best|worst|next>\n");
        }
    } else if (strcmp(comando, "freeid") == 0) {
        if (sscanf(linha, "%*s %d", &numero) == 1) {
            free_id(mem, numero);
        } else {
            printf("Uso: freeid <id>\n");
        }
    } else if (strcmp(comando, "freeaddr") == 0) {
        if (sscanf(linha, "%*s %d", &numero) == 1) {
            free_addr(mem, numero);
        } else {
            printf("Uso: freeaddr <endereco>\n");
        }
    } else if (strcmp(comando, "show") == 0) {
        show(mem);
    } else if (strcmp(comando, "stats") == 0) {
        stats(mem);
    } else if (strcmp(comando, "defrag") == 0) {
        if (sscanf(linha, "%*s %31s", nome) == 1) {
            DefragOption opcao;

            if (strcmp(nome, "init") == 0) {
                opcao = DEFRAG_INIT;
            } else if (strcmp(nome, "end") == 0) {
                opcao = DEFRAG_END;
            } else if (strcmp(nome, "opt") == 0) {
                opcao = DEFRAG_OPT;
            } else {
                printf("Uso: defrag <init|end|opt>\n");
                return 1;
            }
            ResultadoDefrag resultado = defrag(mem, opcao);
            printf("Blocos movidos: %d\n", resultado.blocos_movidos);
            printf("Memória deslocada: %d B\n", resultado.memoria_deslocada);
        } else {
            printf("Uso: defrag <init|end|opt>\n");
        }
    } else if (strcmp(comando, "sair") == 0 || strcmp(comando, "exit") == 0) {
        return 0;
    } else {
        printf("Comando desconhecido: %s\n", comando);
    }
    return 1;
}

int main(int argc, char *argv[]) {
#ifdef _WIN32
    //faz o terminal do windows mostrar os acentos
    system("chcp 65001 > nul");
#endif
    Memoria mem = {0};
    FILE *entrada = stdin;
    int interativo = 1;
    //se passar um arquivo de roteiro, le os comandos dele
    if (argc >= 2) {
        entrada = fopen(argv[1], "r");
        if (entrada == NULL) {
            printf("Erro: não foi possível abrir o arquivo %s\n", argv[1]);
            return 1;
        }
        interativo = 0;
    }
    if (interativo) {
        printf("Simulador de Alocação de Memória\n");
        printf("Comandos: init, alloc, freeid, freeaddr, show, stats, sair\n");
    }
    char linha[256];
    int continuar = 1;
    while (continuar) {
        if (interativo) {
            printf("> ");
            fflush(stdout);
        }
        if (fgets(linha, sizeof(linha), entrada) == NULL) {
            break;
        }
        //tira o \n do final (e o \r de arquivos feitos no windows)
        linha[strcspn(linha, "\r\n")] = '\0';
        //no roteiro mostra o comando antes de executar, igual a sessao do enunciado
        if (!interativo && !linha_ignorada(linha)) {
            printf("> %s\n", linha);
        }
        continuar = executar_comando(&mem, linha);
    }
    if (!interativo) {
        fclose(entrada);
    }
    encerrar(&mem);
    return 0;
}
