# Simulador de Alocação de Memória

Trabalho de Sistemas Operacionais: simulador de gerência de memória em C que aloca e libera blocos com First Fit, Best Fit, Worst Fit e Next Fit, mostra o mapa da memória e calcula a fragmentação externa.

A explicação das estruturas de dados e das decisões de implementação está em [`docs/DOCUMENTACAO.md`](docs/DOCUMENTACAO.md).

## Situação das partes

| Parte | Conteúdo | Situação |
|---|---|---|
| Pessoa 1 | Estrutura dos blocos, `init`, First/Best/Worst Fit, erro sem espaço, `freeid`, `freeaddr`, coalescência, `show`, `stats` | Pronta |
| Outras | Next Fit, `defrag`, simulação visual passo a passo | Pendente |

Enquanto as outras partes não chegam, `alloc ... next` e `defrag` respondem "ainda não implementado".

## Como rodar com Docker (Linux e Windows)

Precisa do Docker instalado (no Windows, o Docker Desktop aberto). Os comandos são os mesmos no terminal do Linux, no PowerShell e no CMD. Rode tudo na pasta do projeto.

```
docker compose build
```

Modo interativo (digita os comandos um por um, `sair` para terminar):

```
docker compose run --rm simulador
```

Rodar um roteiro:

```
docker compose run --rm simulador ./simulador roteiros/exemplo.cmd
```

A pasta `roteiros/` é compartilhada com o container, então dá para criar roteiros novos nela e rodar sem fazer o build de novo. Se mudar algum `.c`, rode `docker compose build` outra vez.

Sem o compose também funciona:

```
docker build -t simulador-memoria .
docker run -it --rm simulador-memoria
docker run --rm simulador-memoria ./simulador roteiros/exemplo.cmd
```

## Como rodar sem Docker

Linux (precisa de `gcc` e `make`):

```
make            # compila o simulador
./simulador     # modo interativo
./simulador roteiros/exemplo.cmd
make exemplo    # roda o exemplo do enunciado
make clean      # apaga o executável
```

Windows com MinGW: os mesmos alvos funcionam com `mingw32-make` (gera `simulador.exe`). Se não tiver o MinGW instalado, use o Docker.

## Comandos

| Comando | O que faz |
|---|---|
| `init <tamanho>` | Cria a memória com um único buraco. Chamar de novo reinicia tudo (ids e ponteiro do Next Fit) |
| `alloc <tamanho> <first\|best\|worst\|next>` | Aloca um bloco com o algoritmo escolhido |
| `freeid <id>` | Libera o bloco pelo id |
| `freeaddr <endereço>` | Libera o bloco que começa nesse endereço |
| `show` | Mostra o mapa, os blocos ativos e as estatísticas |
| `stats` | Mostra só as estatísticas |
| `defrag <init\|end\|opt>` | Compacta a memória (outra parte do trabalho) |
| `sair` | Fecha o simulador |

## Roteiros

Um roteiro é um arquivo de texto com um comando por linha, na mesma sintaxe da CLI. Linhas em branco e linhas que começam com `#` são ignoradas. Para rodar: `./simulador caminho/do/roteiro.cmd`. Cada comando aparece com `>` antes, igual à sessão do enunciado.

Roteiros prontos em `roteiros/`:

- `exemplo.cmd`: a sessão de exemplo do enunciado
- `algoritmos.cmd`: o mesmo cenário com First, Best e Worst Fit, para comparar
- `erros-e-coalescencia.cmd`: erros de alocação e liberação e a união de buracos

## Exemplo

```
> init 64
> alloc 10 first
> alloc 8 first
> freeid 2
> alloc 6 best
> show
Mapa de Memória (64 bytes)
------------------------------------------------------------------
[################................................................]
[1111111111333333................................................]
------------------------------------------------------------------


Blocos ativos: [id=1] @0 +10B (usado=10B) | [id=3] @10 +6B (usado=6B)
== Estatísticas ==
Tamanho total: 64 bytes
Ocupado: 16 bytes | Livre: 48 bytes
Buracos (fragmentação externa): 1
Maior buraco livre: 48 bytes
Uso efetivo: 25.00%
```

## Estrutura do projeto

```
simulador-memoria/
├── Makefile
├── Dockerfile
├── docker-compose.yml
├── README.md
├── docs/
│   └── DOCUMENTACAO.md        decisões de implementação
├── roteiros/                  arquivos de comandos (.cmd)
└── src/
    ├── main.c                 CLI: lê os comandos e chama as funções
    ├── modelo/                structs
    │   ├── bloco.h
    │   ├── memoria.h
    │   └── estatisticas.h
    ├── algoritmos/            escolha do buraco (um arquivo por algoritmo)
    │   ├── first_fit.c/.h
    │   ├── best_fit.c/.h
    │   └── worst_fit.c/.h
    ├── operacoes/             o que muda a memória
    │   ├── inicializacao.c/.h init
    │   ├── alocacao.c/.h      alloc e erro sem espaço
    │   └── liberacao.c/.h     freeid, freeaddr e coalescência
    └── exibicao/
        └── exibicao.c/.h      show e stats
```
