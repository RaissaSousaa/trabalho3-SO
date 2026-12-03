#ifndef TELA_H
#define TELA_H
#include "raylib.h"
#include "passos.h"
//cores das marcacoes
#define COR_EXAMINADO ORANGE
#define COR_ESCOLHIDO (Color){0, 150, 60, 255}
#define COR_LIBERADO RED
#define COR_COALESCENCIA BLUE
#define COR_MOVIDO PURPLE
#define COR_PONTEIRO (Color){200, 0, 0, 255}
void carregar_fonte(void);
void liberar_fonte(void);
void texto(const char *t, float x, float y, int tamanho, Color cor);
int largura_texto(const char *t, int tamanho);
int botao(Rectangle r, const char *rotulo, int habilitado);
void desenhar_mapa(Memoria *mem, Rectangle area);
void desenhar_ponteiro(Memoria *mem, Rectangle area);
void desenhar_escala(Memoria *mem, Rectangle area);
void desenhar_marcas(Roteiro *r, Rectangle area_antes, Rectangle area_agora);
void desenhar_legenda(int x, int y);
void desenhar_estatisticas(Memoria *mem, Rectangle area);
void desenhar_blocos(Memoria *mem, Rectangle area);
void desenhar_comandos(Roteiro *r, Rectangle area);
#endif
