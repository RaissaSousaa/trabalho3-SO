# Simulador de Alocação de Memória

Trabalho de Sistemas Operacionais: simulador de gerência de memória em C que aloca e libera blocos com First Fit, Best Fit, Worst Fit e Next Fit, mostra o mapa da memória e calcula a fragmentação externa.

A explicação das estruturas de dados e das decisões de implementação está em [`docs/DOCUMENTACAO.md`](docs/DOCUMENTACAO.md).

O projeto tem dois programas:

- `simulador`: a linha de comando (CLI), que roda em qualquer lugar, inclusive no Docker;
- `simulacao_visual`: a simulação visual passo a passo, feita com a biblioteca [raylib](https://www.raylib.com/). Veja a seção [Simulação visual](#simulação-visual-raylib).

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
| `defrag <init\|end\|opt>` | Compacta a memória e mostra blocos movidos e memória deslocada |
| `sair` | Fecha o simulador |

## Roteiros

Um roteiro é um arquivo de texto com um comando por linha, na mesma sintaxe da CLI. Linhas em branco e linhas que começam com `#` são ignoradas. Para rodar: `./simulador caminho/do/roteiro.cmd`. Cada comando aparece com `>` antes, igual à sessão do enunciado.

Roteiros prontos em `roteiros/`:

- `exemplo.cmd`: a sessão de exemplo do enunciado
- `algoritmos.cmd`: o mesmo cenário com First, Best e Worst Fit, para comparar
- `exemplo-nextfit.cmd`: o exemplo do Next Fit do enunciado
- `exemplo-defrag.cmd`: defrag opt e init, erro de alocação e coalescência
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

## Simulação visual (raylib)

A simulação visual lê um roteiro e mostra a memória passo a passo. Ela não roda no Docker (precisa abrir uma janela), então é compilada direto no computador.

### 1. Instalar o raylib

**Windows (MinGW):**

1. Baixe o arquivo `raylib-6.2_win64_mingw-w64.zip` em <https://github.com/raysan5/raylib/releases> (na lista "Assets").
2. Extraia e renomeie a pasta extraída para `raylib`.
3. Coloque essa pasta `raylib` dentro da pasta do projeto. Tem que ficar assim: `raylib/include/raylib.h` e `raylib/lib/libraylib.a`.

A pasta `raylib/` está no `.gitignore`, então ela não sobe para o GitHub e cada pessoa baixa a sua.

**Linux:** compile e instale a partir do código-fonte:

```
sudo apt install build-essential git libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl1-mesa-dev
git clone --depth 1 https://github.com/raysan5/raylib.git
cd raylib/src
make PLATFORM=PLATFORM_DESKTOP
sudo make install
```

### 2. Compilar e abrir

Na pasta do projeto:

```
mingw32-make interface        (Windows)
make interface                (Linux)
```

Para abrir no Windows, use `.\simulacao_visual.exe` no PowerShell ou `simulacao_visual.exe` no CMD. No Linux, `./simulacao_visual`. Também dá para usar `mingw32-make visual` (Windows) ou `make visual` (Linux).

### 3. Escolher o roteiro

Tem três jeitos:

- clicar num dos arquivos `.cmd` da pasta `roteiros/` na tela inicial;
- arrastar qualquer arquivo de roteiro para dentro da janela;
- passar o arquivo ao abrir: `.\simulacao_visual.exe roteiros\exemplo-nextfit.cmd`.

O botão **Trocar roteiro** volta para a tela inicial.

### O que aparece na tela

- **Passo atual** (por exemplo "Passo 5 de 7"), o comando e o que aconteceu. Quando o comando dá erro, a mensagem aparece em vermelho.
- **Dois mapas da memória:** "antes do passo" e "depois do passo", com escala de endereços. Cada bloco tem uma cor, e os buracos são cinza listrado.
- **O que mudou**, com contornos coloridos:
  - laranja: buracos examinados pelo alloc, com o número da ordem em que foram olhados;
  - verde: buraco escolhido e bloco novo;
  - vermelho: bloco liberado;
  - azul: buraco que ficou depois da liberação, já com a coalescência;
  - roxo: blocos movidos pelo defrag, na posição antiga e na nova.
- **Triângulo vermelho:** a posição do ponteiro do Next Fit.
- **Painéis de baixo:** as estatísticas do `stats`, a lista de blocos e os comandos do roteiro, com o passo atual destacado e os comandos com erro em vermelho.

### Controles

| Botão | Tecla | O que faz |
|---|---|---|
| Avançar | seta para a direita | Executa o próximo comando |
| Voltar | seta para a esquerda | Desfaz o último passo (volta ids e ponteiro do Next Fit também) |
| Reproduzir / Pausar | espaço | Avança sozinho, um passo a cada X segundos, e para no fim do roteiro |
| Reiniciar | R | Volta para antes do primeiro comando |

Os segundos de cada passo automático são digitados na caixa "Segundos por passo" e aceitam decimais com vírgula ou ponto (`0,5` ou `0.5`). Avançar, voltar ou reiniciar durante a reprodução pausa a reprodução.

### Se der erro ao compilar no Windows

Se aparecer erro de "undefined reference" ao linkar, o raylib baixado pode não combinar com a versão do seu gcc. Nesse caso, compile o raylib com o seu próprio gcc:

```
git clone --depth 1 https://github.com/raysan5/raylib.git raylib-fonte
cd raylib-fonte\src
mingw32-make PLATFORM=PLATFORM_DESKTOP
```

Depois copie o `raylib.h` para `raylib\include\` e o `libraylib.a` para `raylib\lib\` dentro do projeto, e rode `mingw32-make interface` de novo.

## Teste com Huge Pages

O `benchmark` roda a mesma carga do simulador duas vezes, uma com páginas normais de 4 KB (`malloc`) e outra com huge pages de 2 MB (`mmap` com `MAP_HUGETLB`), e mostra o tempo de cada uma. Ele é baseado no exemplo de huge pages da aula. Só funciona no Linux, então não roda no Docker nem no Windows. A explicação está na seção 9 de [`docs/DOCUMENTACAO.md`](docs/DOCUMENTACAO.md).

```
./scripts/habilitar_hugepages.sh   # reserva as huge pages (pede a senha do sudo)
make bench                         # compila e roda o teste
```

A saída tem este formato:

```
Memória simulada: 212 MB (54272 páginas de 4 KB)
Operações: 5000 (alloc, free e defrag sorteados com semente 42)

Escritas page 4KB: ...
Escritas page 2MB: ...

Tempo page 4KB: ... s
Tempo page 2MB: ... s
Ganho com Huge Pages: ...%
```

O número de escritas é igual nas duas linhas, o que mostra que as duas versões fizeram exatamente o mesmo trabalho.

- A reserva das huge pages se perde quando o computador reinicia, então é preciso rodar o script de novo.
- Se aparecer `Erro: não foi possível alocar o buffer com huge pages`, as huge pages não foram reservadas. Rode o script e confira se `HugePages_Free` é pelo menos 106 (212 MB / 2 MB).
- Se a melhora não aparecer, o teste pode estar rodando dentro de uma máquina virtual, onde as huge pages nem sempre chegam ao hardware. Também vale olhar `/sys/kernel/mm/transparent_hugepage/enabled`: se estiver em `[always]`, o `malloc` também recebe huge pages e as duas versões ficam iguais.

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
├── scripts/
│   └── habilitar_hugepages.sh reserva as huge pages para o teste
├── interface/                 simulação visual (raylib)
│   ├── interface.c            janela, telas e controles
│   ├── passos.c/.h            lê o roteiro, executa e anota o que mudou em cada passo
│   ├── tela.c/.h              desenho dos mapas, painéis e botões
│   └── fonte/                 fonte Liberation Sans (igual ao Arial) e a licença dela
└── src/
    ├── main.c                 CLI: lê os comandos e chama as funções
    ├── benchmark.c            teste de tempo com e sem huge pages
    ├── modelo/                structs
    │   ├── bloco.h
    │   ├── memoria.h
    │   └── estatisticas.h
    ├── algoritmos/            escolha do buraco (um arquivo por algoritmo)
    │   ├── first_fit.c/.h
    │   ├── best_fit.c/.h
    │   ├── worst_fit.c/.h
    │   └── next_fit.c/.h
    ├── operacoes/             o que muda a memória
    │   ├── inicializacao.c/.h init
    │   ├── alocacao.c/.h      alloc e erro sem espaço
    │   ├── liberacao.c/.h     freeid, freeaddr e coalescência
    │   └── defrag.c/.h        defrag init, end e opt
    ├── simulacao/
    │   └── historico.c/.h     cópias da memória para voltar passos
    └── exibicao/
        └── exibicao.c/.h      show e stats
```
