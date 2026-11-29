#include <stdio.h>
#include "tela.h"
#include "../src/exibicao/exibicao.h"

//cores dos blocos alocados (cada id pega uma, em sequencia)
Color cores_blocos[10] = {
    {135, 190, 255, 255},
    {255, 190, 120, 255},
    {160, 220, 150, 255},
    {240, 150, 200, 255},
    {250, 220, 110, 255},
    {190, 160, 240, 255},
    {120, 210, 210, 255},
    {230, 170, 140, 255},
    {200, 200, 120, 255},
    {170, 200, 230, 255}
};

Font fonte; //fonte usada em todos os textos da tela

//carrega a fonte Liberation Sans (igual ao Arial) que fica em interface/fonte
//se nao achar, tenta o Arial do Windows e por ultimo usa a fonte do raylib
void carregar_fonte(void) {
    //letras normais (32 a 126) e letras com acento e c cedilha (160 a 255)
    int letras[191];
    int n = 0;
    for (int c = 32; c <= 126; c++) {
        letras[n] = c;
        n++;
    }
    for (int c = 160; c <= 255; c++) {
        letras[n] = c;
        n++;
    }
    char caminho[600];
    snprintf(caminho, sizeof(caminho), "%sinterface/fonte/LiberationSans-Regular.ttf", GetApplicationDirectory());
    if (!FileExists(caminho)) {
        snprintf(caminho, sizeof(caminho), "interface/fonte/LiberationSans-Regular.ttf");
    }
    if (!FileExists(caminho)) {
        snprintf(caminho, sizeof(caminho), "C:/Windows/Fonts/arial.ttf");
    }
    if (FileExists(caminho)) {
        fonte = LoadFontEx(caminho, 32, letras, n);
        //deixa as letras suaves quando o texto e menor que 32
        SetTextureFilter(fonte.texture, TEXTURE_FILTER_BILINEAR);
    } else {
        fonte = GetFontDefault();
    }
}

void liberar_fonte(void) {
    UnloadFont(fonte);
}

//escreve um texto com a fonte carregada
void texto(const char *t, float x, float y, int tamanho, Color cor) {
    DrawTextEx(fonte, t, (Vector2){x, y}, tamanho, 0, cor);
}

//largura de um texto em pixels
int largura_texto(const char *t, int tamanho) {
    return MeasureTextEx(fonte, t, tamanho, 0).x;
}

//cor de um bloco pelo id
Color cor_do_bloco(int id) {
    return cores_blocos[(id - 1) % 10];
}

//desenha um botao e retorna 1 se ele foi clicado
//habilitado = 0 deixa o botao cinza e sem clique
int botao(Rectangle r, const char *rotulo, int habilitado) {
    int em_cima = CheckCollisionPointRec(GetMousePosition(), r);
    Color fundo = (Color){225, 225, 225, 255};
    Color cor_texto = BLACK;
    if (!habilitado) {
        fundo = (Color){240, 240, 240, 255};
        cor_texto = LIGHTGRAY;
    } else if (em_cima) {
        fundo = (Color){190, 210, 240, 255};
    }
    DrawRectangleRec(r, fundo);
    DrawRectangleLinesEx(r, 1, GRAY);
    int largura = largura_texto(rotulo, 20);
    texto(rotulo, r.x + (r.width - largura) / 2, r.y + (r.height - 20) / 2, 20, cor_texto);
    return habilitado && em_cima && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

//posicao x de um endereco dentro do mapa
float x_do_endereco(Memoria *mem, Rectangle area, int endereco) {
    return area.x + area.width * endereco / mem->tamanho;
}

//desenha um buraco: cinza claro com listras, para ficar bem diferente dos blocos
void desenhar_buraco(Rectangle r) {
    DrawRectangleRec(r, (Color){245, 245, 245, 255});
    //a tesoura impede que as listras saiam do retangulo
    BeginScissorMode(r.x, r.y, r.width + 1, r.height);
    for (int x = r.x - r.height; x < r.x + r.width; x += 10) {
        DrawLine(x, r.y + r.height, x + r.height, r.y, (Color){210, 210, 210, 255});
    }
    EndScissorMode();
}

//desenha a memoria inteira: blocos coloridos e buracos listrados
void desenhar_mapa(Memoria *mem, Rectangle area) {
    if (mem == NULL || !mem->iniciada) {
        DrawRectangleRec(area, (Color){245, 245, 245, 255});
        DrawRectangleLinesEx(area, 1, GRAY);
        texto("memória não inicializada", area.x + 10, area.y + area.height / 2 - 10, 20, GRAY);
        return;
    }
    for (int i = 0; i < mem->qtd_blocos; i++) {
        Bloco b = mem->blocos[i];
        float x1 = x_do_endereco(mem, area, b.inicio);
        float x2 = x_do_endereco(mem, area, b.inicio + b.tamanho);
        Rectangle r = {x1, area.y, x2 - x1, area.height};
        const char *nome;
        if (b.livre) {
            desenhar_buraco(r);
            nome = "livre";
        } else {
            DrawRectangleRec(r, cor_do_bloco(b.id));
            nome = TextFormat("id=%d", b.id);
        }
        DrawRectangleLinesEx(r, 1, DARKGRAY);
        //so escreve o texto se couber dentro do bloco
        if (largura_texto(nome, 18) + 8 < r.width) {
            texto(nome, r.x + 5, r.y + 6, 18, BLACK);
        }
        const char *posicao = TextFormat("@%d +%dB", b.inicio, b.tamanho);
        if (area.height >= 60 && largura_texto(posicao, 16) + 8 < r.width) {
            texto(posicao, r.x + 5, r.y + 30, 16, DARKGRAY);
        }
    }
}

//marca a posicao do ponteiro do next fit com um triangulo em cima do mapa
void desenhar_ponteiro(Memoria *mem, Rectangle area) {
    if (mem == NULL || !mem->iniciada) {
        return;
    }
    float x = x_do_endereco(mem, area, mem->ponteiro_next);
    DrawTriangle((Vector2){x - 7, area.y - 14}, (Vector2){x, area.y - 1}, (Vector2){x + 7, area.y - 14}, COR_PONTEIRO);
    DrawLineEx((Vector2){x, area.y}, (Vector2){x, area.y + area.height}, 2, COR_PONTEIRO);
    const char *rotulo = TextFormat("next @%d", mem->ponteiro_next);
    int largura = largura_texto(rotulo, 16);
    //perto do fim da memoria o texto vai para a esquerda do triangulo
    if (x + 10 + largura > area.x + area.width) {
        texto(rotulo, x - 10 - largura, area.y - 16, 16, COR_PONTEIRO);
    } else {
        texto(rotulo, x + 10, area.y - 16, 16, COR_PONTEIRO);
    }
}

//escreve um numero de endereco embaixo do mapa
void marcar_endereco(Memoria *mem, Rectangle area, int endereco) {
    float x = x_do_endereco(mem, area, endereco);
    float y = area.y + area.height;
    DrawLine(x, y, x, y + 6, DARKGRAY);
    const char *rotulo = TextFormat("%d", endereco);
    int largura = largura_texto(rotulo, 16);
    float x_texto = x - largura / 2;
    //nao deixa o numero sair da area
    if (x_texto + largura > area.x + area.width) {
        x_texto = area.x + area.width - largura;
    }
    if (x_texto < area.x) {
        x_texto = area.x;
    }
    texto(rotulo, x_texto, y + 8, 16, DARKGRAY);
}

//escala de enderecos embaixo do mapa (mais ou menos 8 marcas)
void desenhar_escala(Memoria *mem, Rectangle area) {
    if (mem == NULL || !mem->iniciada) {
        return;
    }
    int passo = mem->tamanho / 8;
    if (passo < 1) {
        passo = 1;
    }
    for (int e = 0; e < mem->tamanho; e += passo) {
        //pula a marca que ficaria em cima da ultima
        if (e > 0 && mem->tamanho - e < passo / 2) {
            continue;
        }
        marcar_endereco(mem, area, e);
    }
    marcar_endereco(mem, area, mem->tamanho);
}

//contorna o pedaco da memoria entre inicio e inicio + tamanho
void contornar(Memoria *mem, Rectangle area, int inicio, int tamanho, Color cor, float espessura) {
    float x1 = x_do_endereco(mem, area, inicio);
    float x2 = x_do_endereco(mem, area, inicio + tamanho);
    Rectangle r = {x1 - espessura, area.y - espessura, x2 - x1 + 2 * espessura, area.height + 2 * espessura};
    DrawRectangleLinesEx(r, espessura, cor);
}

//destaca o que mudou no passo atual
//no mapa de antes: buracos examinados, buraco escolhido, bloco liberado, posicao antiga dos movidos
//no mapa de agora: bloco novo, buraco depois da coalescencia, posicao nova dos movidos
void desenhar_marcas(Roteiro *r, Rectangle area_antes, Rectangle area_agora) {
    Passo *p = &r->passos[r->historico.atual];
    Memoria *antes = estado_antes(r);
    if (antes == NULL || !antes->iniciada) {
        return;
    }
    if (p->tipo == TIPO_ALLOC) {
        //buracos olhados pelo algoritmo, com o numero da ordem em que foram olhados
        for (int i = 0; i < p->qtd_examinados; i++) {
            contornar(antes, area_antes, p->examinados_inicio[i], p->examinados_tamanho[i], COR_EXAMINADO, 3);
            float x = x_do_endereco(antes, area_antes, p->examinados_inicio[i]);
            DrawRectangle(x + 2, area_antes.y + area_antes.height - 22, 20, 20, COR_EXAMINADO);
            texto(TextFormat("%d", i + 1), x + 6, area_antes.y + area_antes.height - 20, 18, WHITE);
        }
        if (p->buraco_inicio != -1) {
            contornar(antes, area_antes, p->buraco_inicio, p->buraco_tamanho, COR_ESCOLHIDO, 4);
        }
        if (p->alvo_inicio != -1 && !p->erro) {
            contornar(&r->mem, area_agora, p->alvo_inicio, p->alvo_tamanho, COR_ESCOLHIDO, 4);
        }
    }
    if (p->tipo == TIPO_FREE && !p->erro) {
        contornar(antes, area_antes, p->alvo_inicio, p->alvo_tamanho, COR_LIBERADO, 4);
        contornar(&r->mem, area_agora, p->buraco_inicio, p->buraco_tamanho, COR_COALESCENCIA, 4);
    }
    if (p->tipo == TIPO_DEFRAG && !p->erro) {
        for (int i = 0; i < r->mem.qtd_blocos; i++) {
            Bloco b = r->mem.blocos[i];
            int inicio_antigo = inicio_do_id(antes, b.id);
            if (!b.livre && inicio_antigo != b.inicio) {
                contornar(antes, area_antes, inicio_antigo, b.tamanho, COR_MOVIDO, 4);
                contornar(&r->mem, area_agora, b.inicio, b.tamanho, COR_MOVIDO, 4);
            }
        }
    }
}

//um item da legenda: quadradinho colorido e texto
//retorna onde o proximo item deve comecar
int item_legenda(int x, int y, Color cor, const char *rotulo) {
    DrawRectangleLinesEx((Rectangle){x, y, 16, 16}, 3, cor);
    texto(rotulo, x + 22, y, 16, DARKGRAY);
    return x + 22 + largura_texto(rotulo, 16) + 25;
}

//explica o que cada cor de contorno significa
void desenhar_legenda(int x, int y) {
    x = item_legenda(x, y, COR_EXAMINADO, "examinado (nº = ordem)");
    x = item_legenda(x, y, COR_ESCOLHIDO, "escolhido / bloco novo");
    x = item_legenda(x, y, COR_LIBERADO, "bloco liberado");
    x = item_legenda(x, y, COR_COALESCENCIA, "buraco após liberar");
    x = item_legenda(x, y, COR_MOVIDO, "bloco movido (defrag)");
    DrawTriangle((Vector2){x, y}, (Vector2){x + 7, y + 14}, (Vector2){x + 14, y}, COR_PONTEIRO);
    texto("ponteiro do Next Fit", x + 20, y, 16, DARKGRAY);
}

//painel com fundo branco e titulo
void desenhar_painel(Rectangle area, const char *titulo) {
    DrawRectangleRec(area, WHITE);
    DrawRectangleLinesEx(area, 1, LIGHTGRAY);
    texto(titulo, area.x + 10, area.y + 8, 20, BLACK);
}

//painel com as estatisticas do stats
void desenhar_estatisticas(Memoria *mem, Rectangle area) {
    desenhar_painel(area, "Estatísticas");
    int x = area.x + 10;
    int y = area.y + 40;
    if (!mem->iniciada) {
        texto("memória não inicializada", x, y, 18, GRAY);
        return;
    }
    Estatisticas e = calcular_estatisticas(mem);
    texto(TextFormat("Tamanho total: %d bytes", e.total), x, y, 18, DARKGRAY);
    texto(TextFormat("Ocupado: %d bytes", e.ocupado), x, y + 22, 18, DARKGRAY);
    texto(TextFormat("Livre: %d bytes", e.livre), x, y + 44, 18, DARKGRAY);
    texto(TextFormat("Buracos: %d", e.buracos), x, y + 66, 18, DARKGRAY);
    texto(TextFormat("Maior buraco livre: %d bytes", e.maior_buraco), x, y + 88, 18, DARKGRAY);
    texto(TextFormat("Uso efetivo: %.2f%%", e.uso), x, y + 110, 18, DARKGRAY);
    texto(TextFormat("Ponteiro Next Fit: @%d", mem->ponteiro_next), x, y + 140, 18, COR_PONTEIRO);
    texto(TextFormat("Próximo id: %d", mem->proximo_id), x, y + 162, 18, DARKGRAY);
}

//painel com a lista de blocos em ordem de endereco
void desenhar_blocos(Memoria *mem, Rectangle area) {
    desenhar_painel(area, "Blocos (em ordem de endereço)");
    int x = area.x + 10;
    int y = area.y + 40;
    if (!mem->iniciada) {
        texto("memória não inicializada", x, y, 18, GRAY);
        return;
    }
    int cabem = (area.height - 50) / 22;
    for (int i = 0; i < mem->qtd_blocos; i++) {
        //se nao couber todo mundo, avisa quantos ficaram de fora
        if (i == cabem - 1 && mem->qtd_blocos > cabem) {
            texto(TextFormat("... e mais %d blocos", mem->qtd_blocos - i), x, y, 18, GRAY);
            return;
        }
        Bloco b = mem->blocos[i];
        if (b.livre) {
            desenhar_buraco((Rectangle){x, y, 16, 16});
            DrawRectangleLines(x, y, 16, 16, DARKGRAY);
            texto(TextFormat("livre   @%d   +%dB", b.inicio, b.tamanho), x + 24, y, 18, GRAY);
        } else {
            DrawRectangle(x, y, 16, 16, cor_do_bloco(b.id));
            DrawRectangleLines(x, y, 16, 16, DARKGRAY);
            texto(TextFormat("id=%d   @%d   +%dB", b.id, b.inicio, b.tamanho), x + 24, y, 18, BLACK);
        }
        y += 22;
    }
}

//painel com os comandos do roteiro e o passo atual destacado
void desenhar_comandos(Roteiro *r, Rectangle area) {
    desenhar_painel(area, "Comandos do roteiro");
    int cabem = (area.height - 50) / 22;
    int atual = r->historico.atual;
    //escolhe o primeiro comando da lista para o atual ficar sempre visivel
    int primeiro = atual - cabem / 2;
    if (primeiro > r->total - cabem + 1) {
        primeiro = r->total - cabem + 1;
    }
    if (primeiro < 1) {
        primeiro = 1;
    }
    int y = area.y + 40;
    for (int i = primeiro; i <= r->total && i < primeiro + cabem; i++) {
        Color cor = GRAY;
        if (i <= atual) {
            cor = BLACK;
        }
        if (i <= atual && r->passos[i].erro) {
            cor = RED;
        }
        if (i == atual) {
            DrawRectangle(area.x + 4, y - 2, area.width - 8, 22, (Color){255, 240, 170, 255});
        }
        texto(TextFormat("%2d. %s", i, r->passos[i].comando), area.x + 10, y, 18, cor);
        y += 22;
    }
    if (r->total == 0) {
        texto("o roteiro não tem comandos", area.x + 10, y, 18, GRAY);
    }
}
