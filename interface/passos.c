#include <stdio.h>
#include <string.h>
#include "passos.h"
#include "../src/operacoes/inicializacao.h"
#include "../src/operacoes/alocacao.h"
#include "../src/operacoes/liberacao.h"
#include "../src/operacoes/defrag.h"
#include "../src/algoritmos/next_fit.h"
#include "../src/exibicao/exibicao.h"

//diz se a linha nao vira passo (vazia, comentario, show ou stats)
int linha_ignorada(char *linha) {
    char palavra[32];
    if (sscanf(linha, "%31s", palavra) != 1) {
        return 1;
    }
    if (palavra[0] == '#') {
        return 1;
    }
    return strcmp(palavra, "show") == 0 || strcmp(palavra, "stats") == 0;
}

//transforma o nome do algoritmo no enum (-1 se nao existir)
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

//retorna o endereco do bloco alocado com esse id (-1 se nao existir)
int inicio_do_id(Memoria *mem, int id) {
    for (int i = 0; i < mem->qtd_blocos; i++) {
        if (!mem->blocos[i].livre && mem->blocos[i].id == id) {
            return mem->blocos[i].inicio;
        }
    }
    return -1;
}

//chama a mesma busca que o alloc usa, so para saber qual buraco vai ser escolhido
int buscar_buraco(Memoria *mem, int tamanho, FitAlg alg) {
    if (alg == FIRST) {
        return buscar_first_fit(mem, tamanho);
    }
    if (alg == BEST) {
        return buscar_best_fit(mem, tamanho);
    }
    if (alg == WORST) {
        return buscar_worst_fit(mem, tamanho);
    }
    return buscar_next_fit(mem, tamanho);
}

//guarda um buraco que o alloc olhou
void adicionar_examinado(Passo *p, Bloco b) {
    if (p->qtd_examinados < MAX_EXAMINADOS) {
        p->examinados_inicio[p->qtd_examinados] = b.inicio;
        p->examinados_tamanho[p->qtd_examinados] = b.tamanho;
        p->qtd_examinados++;
    }
}

//marca os buracos que o algoritmo olhou ate chegar no escolhido
//escolhido e o endereco do buraco escolhido (-1 quando nenhum serviu, ai todos foram olhados)
void marcar_examinados(Memoria *antes, FitAlg alg, int escolhido, Passo *p) {
    p->qtd_examinados = 0;
    if (alg == NEXT) {
        //next fit: primeiro os buracos que terminam depois do ponteiro
        for (int i = 0; i < antes->qtd_blocos; i++) {
            Bloco b = antes->blocos[i];
            if (b.livre && b.inicio + b.tamanho > antes->ponteiro_next) {
                adicionar_examinado(p, b);
                if (b.inicio == escolhido) {
                    return;
                }
            }
        }
        //depois volta para o inicio da memoria
        for (int i = 0; i < antes->qtd_blocos; i++) {
            Bloco b = antes->blocos[i];
            if (b.livre && b.inicio + b.tamanho <= antes->ponteiro_next) {
                adicionar_examinado(p, b);
                if (b.inicio == escolhido) {
                    return;
                }
            }
        }
        return;
    }
    //first fit para no escolhido, best e worst precisam olhar todos os buracos
    for (int i = 0; i < antes->qtd_blocos; i++) {
        Bloco b = antes->blocos[i];
        if (b.livre) {
            adicionar_examinado(p, b);
            if (alg == FIRST && b.inicio == escolhido) {
                return;
            }
        }
    }
}

//marca o passo como erro com a mensagem dada
void dar_erro(Passo *p, char *mensagem) {
    p->erro = 1;
    snprintf(p->mensagem, sizeof(p->mensagem), "%s", mensagem);
}

void passo_init(Memoria *mem, char *linha, Passo *p) {
    int tamanho;
    p->tipo = TIPO_INIT;
    if (sscanf(linha, "%*s %d", &tamanho) != 1) {
        dar_erro(p, "Uso: init <tamanho>");
        return;
    }
    if (!init(mem, tamanho)) {
        p->erro = 1;
        snprintf(p->mensagem, sizeof(p->mensagem), "Erro: tamanho inválido para init (%d)", tamanho);
        return;
    }
    snprintf(p->mensagem, sizeof(p->mensagem), "Memória criada com %d bytes (um único buraco)", tamanho);
    snprintf(p->detalhe, sizeof(p->detalhe), "Ids voltam a começar em 1 e o ponteiro do Next Fit volta para @0");
}

void passo_alloc(Memoria *mem, Memoria *antes, char *linha, Passo *p) {
    int tamanho;
    char nome[32];
    int alg = -1;
    p->tipo = TIPO_ALLOC;
    if (sscanf(linha, "%*s %d %31s", &tamanho, nome) == 2) {
        alg = algoritmo_pelo_nome(nome);
    }
    if (alg == -1) {
        dar_erro(p, "Uso: alloc <tamanho> <first|best|worst|next>");
        return;
    }
    if (!antes->iniciada) {
        dar_erro(p, "Erro: memória não inicializada (use init primeiro)");
        return;
    }
    if (tamanho <= 0) {
        p->erro = 1;
        snprintf(p->mensagem, sizeof(p->mensagem), "Erro: tamanho inválido para alloc (%d)", tamanho);
        return;
    }
    //descobre o buraco escolhido e os que foram olhados antes dele
    int pos = buscar_buraco(antes, tamanho, alg);
    if (pos != -1) {
        p->buraco_inicio = antes->blocos[pos].inicio;
        p->buraco_tamanho = antes->blocos[pos].tamanho;
    }
    marcar_examinados(antes, alg, p->buraco_inicio, p);
    int id = alloc(mem, tamanho, alg);
    if (id == -1) {
        Estatisticas e = calcular_estatisticas(antes);
        p->erro = 1;
        snprintf(p->mensagem, sizeof(p->mensagem), "Erro: sem espaço contíguo para %d bytes (livre total: %d, maior buraco: %d)", tamanho, e.livre, e.maior_buraco);
        snprintf(p->detalhe, sizeof(p->detalhe), "%d buraco(s) examinado(s), nenhum comporta o pedido. A memória não mudou", p->qtd_examinados);
        return;
    }
    p->alvo_inicio = p->buraco_inicio;
    p->alvo_tamanho = tamanho;
    snprintf(p->mensagem, sizeof(p->mensagem), "Bloco id=%d alocado em @%d +%dB (%s fit)", id, p->alvo_inicio, tamanho, nome);
    snprintf(p->detalhe, sizeof(p->detalhe), "%d buraco(s) examinado(s). Escolhido: @%d +%dB. Sobra livre: %dB", p->qtd_examinados, p->buraco_inicio, p->buraco_tamanho, p->buraco_tamanho - tamanho);
}

//libera pelo id (por_id = 1) ou pelo endereco (por_id = 0)
void passo_free(Memoria *mem, Memoria *antes, char *linha, Passo *p, int por_id) {
    int numero;
    p->tipo = TIPO_FREE;
    if (sscanf(linha, "%*s %d", &numero) != 1) {
        if (por_id) {
            dar_erro(p, "Uso: freeid <id>");
        } else {
            dar_erro(p, "Uso: freeaddr <endereco>");
        }
        return;
    }
    //procura o bloco antes de liberar para saber onde ele estava
    int pos = -1;
    for (int i = 0; i < antes->qtd_blocos; i++) {
        Bloco b = antes->blocos[i];
        if (!b.livre && ((por_id && b.id == numero) || (!por_id && b.inicio == numero))) {
            pos = i;
        }
    }
    int ok;
    if (por_id) {
        ok = free_id(mem, numero);
    } else {
        ok = free_addr(mem, numero);
    }
    if (!ok) {
        p->erro = 1;
        if (!antes->iniciada) {
            dar_erro(p, "Erro: memória não inicializada (use init primeiro)");
        } else if (por_id) {
            snprintf(p->mensagem, sizeof(p->mensagem), "Erro: não existe bloco alocado com id %d", numero);
        } else {
            snprintf(p->mensagem, sizeof(p->mensagem), "Erro: o endereço %d não é o início de um bloco alocado", numero);
        }
        return;
    }
    Bloco liberado = antes->blocos[pos];
    p->alvo_inicio = liberado.inicio;
    p->alvo_tamanho = liberado.tamanho;
    snprintf(p->mensagem, sizeof(p->mensagem), "Bloco id=%d liberado (@%d +%dB)", liberado.id, liberado.inicio, liberado.tamanho);
    //procura o buraco onde o bloco liberado foi parar depois da coalescencia
    for (int i = 0; i < mem->qtd_blocos; i++) {
        Bloco b = mem->blocos[i];
        if (b.livre && b.inicio <= liberado.inicio && liberado.inicio < b.inicio + b.tamanho) {
            p->buraco_inicio = b.inicio;
            p->buraco_tamanho = b.tamanho;
        }
    }
    if (p->buraco_tamanho > liberado.tamanho) {
        snprintf(p->detalhe, sizeof(p->detalhe), "Coalescência: buracos vizinhos unidos em um só buraco @%d +%dB", p->buraco_inicio, p->buraco_tamanho);
    } else {
        snprintf(p->detalhe, sizeof(p->detalhe), "Sem coalescência: nenhum vizinho era buraco");
    }
}

void passo_defrag(Memoria *mem, Memoria *antes, char *linha, Passo *p) {
    char nome[32];
    DefragOption opcao;
    p->tipo = TIPO_DEFRAG;
    if (sscanf(linha, "%*s %31s", nome) != 1) {
        dar_erro(p, "Uso: defrag <init|end|opt>");
        return;
    }
    if (strcmp(nome, "init") == 0) {
        opcao = DEFRAG_INIT;
    } else if (strcmp(nome, "end") == 0) {
        opcao = DEFRAG_END;
    } else if (strcmp(nome, "opt") == 0) {
        opcao = DEFRAG_OPT;
    } else {
        dar_erro(p, "Uso: defrag <init|end|opt>");
        return;
    }
    if (!antes->iniciada) {
        dar_erro(p, "Erro: memória não inicializada (use init primeiro)");
        return;
    }
    ResultadoDefrag resultado = defrag(mem, opcao);
    snprintf(p->mensagem, sizeof(p->mensagem), "Defrag %s: %d bloco(s) movido(s), %d B deslocados", nome, resultado.blocos_movidos, resultado.memoria_deslocada);
    //monta a lista dos blocos que mudaram de lugar
    if (resultado.blocos_movidos == 0) {
        snprintf(p->detalhe, sizeof(p->detalhe), "Nenhum bloco precisou mudar de lugar");
        return;
    }
    snprintf(p->detalhe, sizeof(p->detalhe), "Movidos:");
    for (int i = 0; i < mem->qtd_blocos; i++) {
        Bloco b = mem->blocos[i];
        int inicio_antigo = inicio_do_id(antes, b.id);
        if (!b.livre && inicio_antigo != b.inicio) {
            char texto[40];
            snprintf(texto, sizeof(texto), "  id=%d @%d -> @%d", b.id, inicio_antigo, b.inicio);
            //so cabe uma linha, se passar do limite para de escrever
            if (strlen(p->detalhe) + strlen(texto) < 110) {
                strcat(p->detalhe, texto);
            }
        }
    }
}

//executa uma linha do roteiro e anota no passo o que aconteceu
void executar_passo(Memoria *mem, Memoria *antes, char *linha, Passo *p) {
    char comando[32];
    memset(p, 0, sizeof(Passo));
    p->alvo_inicio = -1;
    p->buraco_inicio = -1;
    snprintf(p->comando, sizeof(p->comando), "%s", linha);
    sscanf(linha, "%31s", comando);
    if (strcmp(comando, "init") == 0) {
        passo_init(mem, linha, p);
    } else if (strcmp(comando, "alloc") == 0) {
        passo_alloc(mem, antes, linha, p);
    } else if (strcmp(comando, "freeid") == 0) {
        passo_free(mem, antes, linha, p, 1);
    } else if (strcmp(comando, "freeaddr") == 0) {
        passo_free(mem, antes, linha, p, 0);
    } else if (strcmp(comando, "defrag") == 0) {
        passo_defrag(mem, antes, linha, p);
    } else {
        p->tipo = TIPO_OUTRO;
        p->erro = 1;
        snprintf(p->mensagem, sizeof(p->mensagem), "Comando desconhecido: %s", comando);
    }
}

//apaga o roteiro anterior e deixa a memoria zerada
void liberar_roteiro(Roteiro *r) {
    destruir_historico(&r->historico);
    encerrar(&r->mem);
    memset(&r->mem, 0, sizeof(Memoria));
    r->total = 0;
}

//le o roteiro e ja executa todos os comandos, guardando uma copia da memoria depois de cada um
//assim avancar, voltar e reiniciar so trocam qual copia aparece na tela
//retorna 1 se deu certo e 0 se nao conseguiu abrir o arquivo
int carregar_roteiro(Roteiro *r, const char *arquivo) {
    FILE *f = fopen(arquivo, "r");
    if (f == NULL) {
        return 0;
    }
    liberar_roteiro(r);
    snprintf(r->nome, sizeof(r->nome), "%s", arquivo);
    //passo 0: memoria vazia, antes do primeiro comando
    iniciar_historico(&r->historico, &r->mem);
    memset(&r->passos[0], 0, sizeof(Passo));
    r->passos[0].alvo_inicio = -1;
    r->passos[0].buraco_inicio = -1;
    snprintf(r->passos[0].mensagem, sizeof(r->passos[0].mensagem), "Estado inicial: nenhum comando executado ainda");
    snprintf(r->passos[0].detalhe, sizeof(r->passos[0].detalhe), "Clique em Avançar (ou seta para a direita) para executar o primeiro comando");
    char linha[256];
    while (r->total < MAX_PASSOS && fgets(linha, sizeof(linha), f) != NULL) {
        //tira o \n do final (e o \r de arquivos feitos no windows)
        linha[strcspn(linha, "\r\n")] = '\0';
        if (linha_ignorada(linha)) {
            continue;
        }
        r->total++;
        //o estado antes do comando e o ultimo que foi salvo no historico
        Memoria *antes = &r->historico.estados[r->historico.qtd_estados - 1];
        executar_passo(&r->mem, antes, linha, &r->passos[r->total]);
        salvar_estado(&r->historico, &r->mem);
    }
    fclose(f);
    //volta para o comeco do roteiro
    estado_inicial(&r->historico, &r->mem);
    return 1;
}

//memoria antes do passo que esta na tela (NULL no estado inicial)
Memoria *estado_antes(Roteiro *r) {
    if (r->historico.atual <= 0) {
        return NULL;
    }
    return &r->historico.estados[r->historico.atual - 1];
}
