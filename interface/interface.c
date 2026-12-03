#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "raylib.h"
#include "passos.h"
#include "tela.h"

#define LARGURA 1280
#define ALTURA 760
#define TELA_ESCOLHER 0
#define TELA_SIMULACAO 1

Roteiro roteiro; //global porque e grande (guarda todos os passos)
FilePathList arquivos; //roteiros encontrados na pasta roteiros
int tela = TELA_ESCOLHER; //tela que esta aparecendo
int tocando = 0; //1 durante a reproducao automatica
float tempo = 0; //segundos desde o ultimo passo automatico
float intervalo = 1; //segundos entre um passo automatico e outro
char texto_intervalo[10] = "1"; //o que esta escrito na caixa do intervalo
int editando = 0; //1 quando a caixa do intervalo esta selecionada
char aviso[300] = ""; //erro ao abrir um roteiro

//procura os arquivos .cmd na pasta roteiros (primeiro ao lado do executavel)
void carregar_lista(void) {
    char pasta[600];
    snprintf(pasta, sizeof(pasta), "%sroteiros", GetApplicationDirectory());
    if (!DirectoryExists(pasta)) {
        snprintf(pasta, sizeof(pasta), "roteiros");
    }
    UnloadDirectoryFiles(arquivos);
    arquivos = LoadDirectoryFilesEx(pasta, ".cmd", false);
}

//abre um roteiro e vai para a tela da simulacao
void abrir_roteiro(const char *caminho) {
    if (carregar_roteiro(&roteiro, caminho)) {
        tela = TELA_SIMULACAO;
        tocando = 0;
        aviso[0] = '\0';
    } else {
        snprintf(aviso, sizeof(aviso), "Não foi possível abrir: %s", caminho);
    }
}

void avancar(void) {
    tocando = 0;
    estado_proximo(&roteiro.historico, &roteiro.mem);
}

void voltar(void) {
    tocando = 0;
    estado_anterior(&roteiro.historico, &roteiro.mem);
}

void reiniciar(void) {
    tocando = 0;
    estado_inicial(&roteiro.historico, &roteiro.mem);
}

//liga ou desliga a reproducao automatica (no fim do roteiro nao liga)
void reproduzir_ou_pausar(void) {
    if (tocando) {
        tocando = 0;
    } else if (roteiro.historico.atual < roteiro.total) {
        tocando = 1;
        tempo = 0;
    }
}

//converte o texto da caixa em segundos (aceita 0,5 ou 0.5)
//retorna 0 se o valor nao for valido
float ler_intervalo(char *escrito) {
    char copia[10];
    snprintf(copia, sizeof(copia), "%s", escrito);
    for (int i = 0; copia[i] != '\0'; i++) {
        if (copia[i] == ',') {
            copia[i] = '.';
        }
    }
    char *fim;
    float valor = strtof(copia, &fim);
    if (fim == copia || *fim != '\0' || valor <= 0) {
        return 0;
    }
    return valor;
}

//le o que foi digitado na caixa do intervalo
void digitar_intervalo(void) {
    int c = GetCharPressed();
    while (c > 0) {
        int n = strlen(texto_intervalo);
        if (((c >= '0' && c <= '9') || c == ',' || c == '.') && n < 8) {
            texto_intervalo[n] = c;
            texto_intervalo[n + 1] = '\0';
        }
        c = GetCharPressed();
    }
    int n = strlen(texto_intervalo);
    if (IsKeyPressed(KEY_BACKSPACE) && n > 0) {
        texto_intervalo[n - 1] = '\0';
    }
    if (IsKeyPressed(KEY_ENTER)) {
        editando = 0;
    }
    //so troca o intervalo se o valor for valido
    if (ler_intervalo(texto_intervalo) > 0) {
        intervalo = ler_intervalo(texto_intervalo);
    }
}

//teclado e reproducao automatica (roda antes de desenhar)
void atualizar_simulacao(void) {
    //atalhos ficam desligados enquanto digita o intervalo
    if (editando) {
        digitar_intervalo();
    } else {
        if (IsKeyPressed(KEY_RIGHT)) {
            avancar();
        }
        if (IsKeyPressed(KEY_LEFT)) {
            voltar();
        }
        if (IsKeyPressed(KEY_SPACE)) {
            reproduzir_ou_pausar();
        }
        if (IsKeyPressed(KEY_R)) {
            reiniciar();
        }
    }
    if (tocando) {
        tempo += GetFrameTime();
        if (tempo >= intervalo) {
            tempo = 0;
            estado_proximo(&roteiro.historico, &roteiro.mem);
        }
        //chegou no ultimo passo: para sozinho
        if (roteiro.historico.atual >= roteiro.total) {
            tocando = 0;
        }
    }
}

//tela inicial: lista dos roteiros para escolher
void tela_escolher(void) {
    texto("Simulador de Alocação de Memória", 40, 30, 32, BLACK);
    texto("Simulação visual passo a passo", 40, 70, 22, DARKGRAY);
    texto("Escolha um roteiro da pasta roteiros:", 40, 120, 20, BLACK);
    int y = 155;
    for (unsigned int i = 0; i < arquivos.count && i < 8; i++) {
        if (botao((Rectangle){40, y, 420, 40}, GetFileName(arquivos.paths[i]), 1)) {
            abrir_roteiro(arquivos.paths[i]);
        }
        y += 50;
    }
    if (arquivos.count == 0) {
        texto("Nenhum arquivo .cmd encontrado na pasta roteiros.", 40, y, 20, GRAY);
        y += 40;
    }
    y += 10;
    texto("Ou arraste qualquer arquivo de roteiro para dentro desta janela.", 40, y, 20, BLACK);
    texto("Formato: um comando por linha (init, alloc, freeid, freeaddr, defrag).", 40, y + 40, 18, DARKGRAY);
    texto("Linhas vazias, linhas com # no começo, show e stats são ignorados.", 40, y + 64, 18, DARKGRAY);
    if (botao((Rectangle){40, y + 110, 200, 40}, "Atualizar lista", 1)) {
        carregar_lista();
    }
    //se ja tinha um roteiro aberto, deixa voltar para ele
    if (roteiro.nome[0] != '\0' && botao((Rectangle){260, y + 110, 280, 40}, "Voltar para a simulação", 1)) {
        tela = TELA_SIMULACAO;
    }
    texto(aviso, 40, y + 170, 20, RED);
}

//tela principal: mapas, mensagens, paineis e controles
void tela_simulacao(void) {
    Passo *p = &roteiro.passos[roteiro.historico.atual];
    //topo: titulo, nome do roteiro e botao para trocar
    texto("Simulação passo a passo", 20, 12, 26, BLACK);
    const char *nome = TextFormat("Roteiro: %s", GetFileName(roteiro.nome));
    texto(nome, 1090 - largura_texto(nome, 20), 18, 20, DARKGRAY);
    if (botao((Rectangle){1105, 10, 160, 34}, "Trocar roteiro", 1)) {
        tocando = 0;
        carregar_lista();
        tela = TELA_ESCOLHER;
    }
    //passo atual, comando e o que aconteceu
    texto(TextFormat("Passo %d de %d", roteiro.historico.atual, roteiro.total), 20, 55, 24, BLACK);
    if (roteiro.historico.atual == 0) {
        texto("Comando: (nenhum)", 260, 55, 24, GRAY);
    } else {
        texto(TextFormat("Comando: %s", p->comando), 260, 55, 24, (Color){0, 70, 160, 255});
    }
    if (p->erro) {
        texto(p->mensagem, 20, 90, 20, RED);
    } else {
        texto(p->mensagem, 20, 90, 20, BLACK);
    }
    texto(p->detalhe, 20, 116, 18, DARKGRAY);
    desenhar_legenda(20, 148);
    //mapa antes do passo e mapa depois do passo
    Rectangle area_antes = {20, 214, 1240, 50};
    Rectangle area_agora = {20, 316, 1240, 80};
    texto("Antes do passo", 20, 176, 18, DARKGRAY);
    texto("Depois do passo (estado atual)", 20, 278, 18, BLACK);
    if (roteiro.historico.atual == 0) {
        desenhar_mapa(NULL, area_antes);
    } else {
        desenhar_mapa(estado_antes(&roteiro), area_antes);
        desenhar_ponteiro(estado_antes(&roteiro), area_antes);
    }
    desenhar_mapa(&roteiro.mem, area_agora);
    desenhar_ponteiro(&roteiro.mem, area_agora);
    desenhar_escala(&roteiro.mem, area_agora);
    desenhar_marcas(&roteiro, area_antes, area_agora);
    //paineis de baixo
    desenhar_estatisticas(&roteiro.mem, (Rectangle){20, 440, 300, 230});
    desenhar_blocos(&roteiro.mem, (Rectangle){335, 440, 440, 230});
    desenhar_comandos(&roteiro, (Rectangle){790, 440, 470, 230});
    //controles
    int atual = roteiro.historico.atual;
    if (botao((Rectangle){20, 690, 140, 44}, "Reiniciar", atual > 0)) {
        reiniciar();
    }
    if (botao((Rectangle){170, 690, 140, 44}, "Voltar", atual > 0)) {
        voltar();
    }
    if (botao((Rectangle){320, 690, 140, 44}, "Avançar", atual < roteiro.total)) {
        avancar();
    }
    if (tocando) {
        if (botao((Rectangle){470, 690, 150, 44}, "Pausar", 1)) {
            reproduzir_ou_pausar();
        }
    } else if (botao((Rectangle){470, 690, 150, 44}, "Reproduzir", atual < roteiro.total)) {
        reproduzir_ou_pausar();
    }
    //caixa para digitar os segundos de cada passo automatico
    texto("Segundos por passo:", 640, 702, 20, BLACK);
    Rectangle caixa = {650 + largura_texto("Segundos por passo:", 20), 690, 80, 44};
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        editando = CheckCollisionPointRec(GetMousePosition(), caixa);
    }
    DrawRectangleRec(caixa, WHITE);
    if (editando) {
        DrawRectangleLinesEx(caixa, 2, BLUE);
    } else {
        DrawRectangleLinesEx(caixa, 1, GRAY);
    }
    if (ler_intervalo(texto_intervalo) > 0) {
        texto(texto_intervalo, caixa.x + 10, caixa.y + 12, 20, BLACK);
    } else {
        texto(texto_intervalo, caixa.x + 10, caixa.y + 12, 20, RED);
        texto("valor inválido", caixa.x, 737, 16, RED);
    }
    texto("Setas: voltar / avançar", caixa.x + caixa.width + 20, 692, 16, GRAY);
    texto("Espaço: reproduzir   R: reiniciar", caixa.x + caixa.width + 20, 714, 16, GRAY);
}

int main(int argc, char *argv[]) {
    InitWindow(LARGURA, ALTURA, "Simulador de Alocação de Memória");
    SetTargetFPS(60);
    carregar_fonte();
    carregar_lista();
    //tambem da para passar o roteiro direto: simulacao_visual roteiros/exemplo.cmd
    if (argc >= 2) {
        abrir_roteiro(argv[1]);
    }
    while (!WindowShouldClose()) {
        //arquivo arrastado para dentro da janela
        if (IsFileDropped()) {
            FilePathList soltos = LoadDroppedFiles();
            if (soltos.count > 0) {
                abrir_roteiro(soltos.paths[0]);
            }
            UnloadDroppedFiles(soltos);
        }
        if (tela == TELA_SIMULACAO) {
            atualizar_simulacao();
        }
        BeginDrawing();
        ClearBackground((Color){250, 250, 250, 255});
        if (tela == TELA_ESCOLHER) {
            tela_escolher();
        } else {
            tela_simulacao();
        }
        EndDrawing();
    }
    UnloadDirectoryFiles(arquivos);
    liberar_roteiro(&roteiro);
    liberar_fonte();
    CloseWindow();
    return 0;
}
