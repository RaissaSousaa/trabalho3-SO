# Documentação de implementação

Este documento explica as estruturas de dados e as decisões tomadas no simulador. As seções 1 a 5 cobrem a alocação e a liberação, a seção 6 cobre o Next Fit, o defrag e o histórico, a seção 7 cobre a simulação visual e a seção 9 cobre o teste com huge pages.

## 1. Ideia geral

A memória é representada como uma lista de blocos em ordem de endereço. Cada bloco é um pedaço contínuo da memória que está **alocado** (tem um dono, identificado pelo id) ou **livre** (um buraco). Os blocos cobrem a memória inteira, sem sobreposição e sem espaço sobrando entre eles:

```
endereço:  0          10    16                                        64
           [ id=1 +10 ][id=3][            buraco +48                   ]
```

Toda operação mexe só nessa lista:

- **alocar** = escolher um buraco, transformar o começo dele em bloco alocado e deixar a sobra como buraco;
- **liberar** = transformar um bloco alocado em buraco e juntar com os buracos vizinhos (coalescência).

## 2. Estruturas de dados

### `Bloco` (`src/modelo/bloco.h`)

É a estrutura de controle de cada bloco, como sugere o enunciado.

| Campo | Tipo | Significado |
|---|---|---|
| `id` | `int` | Identificador do bloco alocado. Vale 0 quando o bloco é um buraco (ids reais começam em 1) |
| `inicio` | `int` | Endereço do primeiro byte do bloco |
| `tamanho` | `int` | Quantidade de bytes do bloco |
| `livre` | `int` | 1 se é buraco, 0 se está alocado |

Não existe um campo "usado" separado: o enunciado diz que não há alinhamento nem fragmentação interna, então o usado é sempre igual ao tamanho.

### `Memoria` (`src/modelo/memoria.h`)

Guarda o estado inteiro da simulação.

| Campo | Tipo | Significado |
|---|---|---|
| `tamanho` | `int` | Tamanho total da memória em bytes |
| `blocos` | `Bloco *` | Vetor com os blocos, sempre em ordem crescente de endereço |
| `qtd_blocos` | `int` | Quantos blocos estão no vetor |
| `proximo_id` | `int` | Id que o próximo bloco alocado vai receber |
| `ponteiro_next` | `int` | Endereço logo após o último bloco alocado (usado pelo Next Fit) |
| `iniciada` | `int` | 1 depois que o `init` foi feito |

### `FitAlg` (`src/modelo/memoria.h`)

Enum com os algoritmos: `FIRST`, `BEST`, `WORST`, `NEXT`.

### `Estatisticas` (`src/modelo/estatisticas.h`)

Resultado do cálculo usado pelo `stats` e pela mensagem de erro do `alloc`: `total`, `ocupado`, `livre`, `buracos`, `maior_buraco` e `uso` (porcentagem).

### Por que um vetor de blocos

Foram consideradas três opções:

1. **Vetor de bytes** (cada posição guarda o id do dono): fácil de desenhar, mas para achar buracos é preciso percorrer byte por byte, e o tamanho de cada buraco precisa ser recalculado toda vez.
2. **Lista encadeada de blocos**: é a forma clássica dos livros, mas exige `malloc`/`free` a cada divisão ou junção e cuidado com ponteiros.
3. **Vetor de blocos em ordem de endereço** (escolhida): cada buraco já tem início e tamanho prontos, os algoritmos viram um simples `for`, e dividir ou juntar blocos é só deslocar os elementos do vetor.

O vetor é criado no `init` com espaço para `tamanho` blocos. Como todo bloco tem pelo menos 1 byte, nunca vai existir mais blocos do que bytes, então o vetor nunca enche e não precisa de `realloc`.

Outra vantagem: copiar o estado inteiro é fácil (copiar a struct e o vetor), o que ajuda a parte da simulação visual a implementar o botão "Voltar".

## 3. Operações

### `init(mem, tamanho)` (`operacoes/inicializacao.c`)

- Recusa tamanho menor ou igual a 0 (e nesse caso a memória atual não é apagada).
- Libera o vetor antigo, se existir, e cria um novo.
- Deixa um único bloco livre `@0 +tamanho`, `proximo_id = 1` e `ponteiro_next = 0`.

Chamar `init` de novo reinicia a simulação inteira, como pede o enunciado. Qualquer outro comando antes do primeiro `init` mostra `Erro: memória não inicializada (use init primeiro)` (função `checar_init`).

### `alloc(mem, tamanho, alg)` (`operacoes/alocacao.c`)

Passos:

1. Confere se a memória foi iniciada e se o tamanho é maior que 0.
2. Chama a função do algoritmo, que só devolve a **posição do buraco escolhido** no vetor (ou -1).
3. Se nenhum buraco serve, imprime o erro e não muda nada.
4. Se o buraco é maior que o pedido, a sobra vira um buraco novo inserido logo depois (`inserir_bloco`). Se o tamanho for exato, não cria buraco vazio.
5. O começo do buraco vira o bloco alocado com o id atual, e `proximo_id` aumenta.
6. `ponteiro_next` passa para o fim do bloco alocado.
7. Retorna o id do bloco (ou -1 em caso de erro).

Assim a parte comum (dividir o buraco, dar id, atualizar ponteiro) fica num lugar só, e cada algoritmo fica com uma função pequena em `src/algoritmos/`.

### Algoritmos (`src/algoritmos/`)

Todos percorrem o vetor do menor para o maior endereço e só olham blocos livres com `tamanho >= pedido`.

| Algoritmo | Escolhe | Empate |
|---|---|---|
| First Fit | O primeiro buraco que cabe | Não existe empate: o primeiro já é o de menor endereço |
| Best Fit | O menor buraco que cabe | Comparação com `<`, então o de menor endereço (o primeiro visto) fica |
| Worst Fit | O maior buraco | Comparação com `>`, então o de menor endereço fica |

### Erro de alocação sem espaço

Quando nenhum buraco comporta o pedido, a mensagem segue o enunciado:

```
Erro: sem espaço contíguo para 10 bytes (livre total: 12, maior buraco: 8)
```

Os números vêm de `calcular_estatisticas`. A memória não é alterada, o id não é consumido e o ponteiro do Next Fit não se move.

### `free_id(mem, id)` e `free_addr(mem, endereco)` (`operacoes/liberacao.c`)

- `free_id` procura um bloco **alocado** com aquele id.
- `free_addr` procura um bloco **alocado** que **comece** exatamente naquele endereço. Endereço no meio de um bloco, início de um buraco ou fora da memória é erro.
- Se não achar, imprime o erro e não muda nada. Liberar o mesmo id duas vezes também é erro.
- Se achar, chama `liberar_bloco`, que marca o bloco como livre (`livre = 1`, `id = 0`) e faz a coalescência.
- Liberar não move o ponteiro do Next Fit.

### Coalescência (`coalescer`)

Percorre o vetor e, sempre que dois blocos seguidos estão livres, o da esquerda soma o tamanho do da direita e o da direita é removido do vetor (`remover_bloco`). Como só pode haver buracos vizinhos ao redor do bloco que acabou de ser liberado, isso junta o buraco com o vizinho da esquerda, da direita ou os dois. Depois da coalescência nunca existem dois buracos lado a lado, então a quantidade de blocos livres é exatamente a quantidade de buracos. A função devolve quantas junções fez (pode servir para a simulação visual).

### `show(mem)` e `stats(mem)` (`exibicao/exibicao.c`)

- `montar_mapa` gera as duas linhas do mapa, um caractere por byte: `#`/`.` para uso e o dígito do id/`.` para os ids.
- `show` imprime o mapa entre linhas de traços (tamanho + 2 traços, por causa dos colchetes), a lista `Blocos ativos` em ordem de endereço e em seguida chama `stats`.
- `stats` imprime: tamanho total, ocupado, livre, buracos (quantidade de blocos livres), maior buraco livre e uso efetivo (`ocupado ÷ total`, com 2 casas).

## 4. Decisões onde o enunciado deixava margem

| Situação | Decisão | Motivo |
|---|---|---|
| O que o `show` imprime | Mapa + blocos ativos + estatísticas | No enunciado a sessão termina em `show` e a saída esperada inclui as estatísticas (tudo num mesmo quadro) |
| Linhas em branco no `show` | Duas linhas em branco entre o mapa e "Blocos ativos" | Igual ao quadro de saída esperada |
| Ids maiores que 9 no mapa | Aparece só o último dígito (id 12 vira `2`) | Cada byte tem um caractere só; a lista "Blocos ativos" mostra o id completo |
| Mensagens de sucesso | `init`, `alloc` e `free` não imprimem nada quando dão certo | Assim um roteiro gera exatamente a saída do exemplo do enunciado |
| Ponteiro do Next Fit | Atualizado em toda alocação que dá certo, com qualquer algoritmo | O enunciado define o ponteiro como "logo após o último bloco alocado". O exemplo do Next Fit do enunciado dá o mesmo resultado (`roteiros/exemplo-nextfit.cmd`) |
| Nenhum bloco ativo | `Blocos ativos: nenhum` | Não especificado |
| Outros erros | Mensagens próprias começando com `Erro:` (id inexistente, endereço inválido, tamanho inválido, memória não iniciada) | O enunciado só fixa o texto do erro sem espaço |
| Memória muito grande | O mapa continua com um caractere por byte | O enunciado não fala de escala |

## 5. Organização do código

| Arquivo | Conteúdo |
|---|---|
| `src/modelo/*.h` | Structs `Bloco`, `Memoria`, `Estatisticas` e enum `FitAlg` |
| `src/operacoes/inicializacao.c` | `init`, `encerrar` (libera o vetor), `checar_init` |
| `src/algoritmos/*.c` | `buscar_first_fit`, `buscar_best_fit`, `buscar_worst_fit`, `buscar_next_fit` |
| `src/operacoes/alocacao.c` | `alloc`, `inserir_bloco` |
| `src/operacoes/liberacao.c` | `free_id`, `free_addr`, `liberar_bloco`, `coalescer`, `remover_bloco` |
| `src/operacoes/defrag.c` | `defrag`, `mover_blocos`, `contar_alocados` |
| `src/simulacao/historico.c` | Cópias da memória para avançar, voltar e reiniciar |
| `src/exibicao/exibicao.c` | `calcular_estatisticas`, `montar_mapa`, `show`, `stats` |
| `src/main.c` | CLI básica: lê comandos do teclado ou de um roteiro e chama as funções |

Os nomes das funções principais (`init`, `alloc`, `free_id`, `free_addr`, `show`, `stats`) são os mesmos da tabela "Métodos a Implementar" do enunciado. A única diferença é que todas recebem um ponteiro para a `Memoria`, em vez de usar uma variável global.

## 6. Next Fit, defrag e histórico

### Next Fit (`src/algoritmos/next_fit.c`)

Usa o campo `ponteiro_next` da `Memoria`, que o `alloc` atualiza para o fim do último bloco alocado. O `init` e o `defrag` voltam o ponteiro para 0, e liberar ou falhar uma alocação não mexe nele. A busca é feita em duas voltas pelo vetor:

1. buracos que terminam depois do ponteiro (o buraco onde o ponteiro está é olhado inteiro);
2. se nenhum serviu, os buracos do início da memória até o ponteiro.

O primeiro buraco em que o pedido cabe é o escolhido, e o bloco fica no início dele, como nos outros algoritmos.

### Defrag (`src/operacoes/defrag.c`)

As três opções são o mesmo movimento: os **k primeiros blocos alocados** ficam colados no início da memória, os outros ficam colados no fim, e todo o espaço livre vira um único buraco entre os dois grupos. A ordem e os ids dos blocos não mudam.

| Opção | k usado |
|---|---|
| `init` | k = 0: todos os blocos colados no fim, espaço livre no início |
| `end` | k = quantidade de blocos: todos colados no início, espaço livre no fim |
| `opt` | Testa todos os k e usa o que move menos bytes. Em empate, usa o maior k |

A função `mover_blocos(mem, k, aplicar)` monta o novo vetor de blocos e conta os blocos movidos (um bloco conta como movido se o endereço inicial mudou) e a memória deslocada (soma dos tamanhos dos movidos). Com `aplicar = 0` ela só calcula, o que é usado pelo `opt` para comparar os k. O novo vetor é criado com `mem->tamanho` posições, igual ao `init`, para que um `alloc` depois do defrag tenha espaço para dividir buracos. No fim, o ponteiro do Next Fit volta para 0.

### Histórico (`src/simulacao/historico.c`)

Guarda um vetor de cópias da `Memoria`, usado pela simulação visual para avançar, voltar e reiniciar. Cada cópia tem o seu próprio vetor de blocos, porque só copiar a struct faria as duas cópias usarem o mesmo vetor. O vetor de cópias dobra de tamanho quando enche.

| Função | O que faz |
|---|---|
| `iniciar_historico` | Guarda o estado inicial (antes do primeiro comando) |
| `salvar_estado` | Guarda o estado depois de um comando. Se tinha voltado passos, descarta os que estavam na frente |
| `estado_anterior`, `estado_proximo`, `estado_inicial` | Trocam a memória atual por uma cópia guardada |
| `destruir_historico` | Libera todas as cópias |

## 7. Simulação visual (pasta `interface/`)

Feita em C com a biblioteca raylib, que cuida da janela, do desenho e do mouse e teclado. Fica fora de `src/` para que o `make` normal (e o Docker) continue compilando só a CLI, sem precisar do raylib.

### Ideia: executar o roteiro inteiro ao abrir

Quando um roteiro é aberto, `carregar_roteiro` (em `passos.c`) já executa todos os comandos, um atrás do outro, com as mesmas funções da CLI (`init`, `alloc`, `free_id`, `free_addr`, `defrag`). Depois de cada comando, uma cópia da memória é guardada no `Historico` da parte 2 (`salvar_estado`).

Com isso, os controles só escolhem qual cópia aparece na tela:

| Controle | Função usada |
|---|---|
| Avançar | `estado_proximo` |
| Voltar | `estado_anterior` |
| Reiniciar | `estado_inicial` (o estado 0 é a memória vazia, antes do primeiro comando) |

Como cada cópia é a struct `Memoria` inteira (vetor de blocos, `proximo_id` e `ponteiro_next`), voltar um passo restaura exatamente o estado anterior, como pede o enunciado.

Linhas vazias, linhas com `#` no começo, `show` e `stats` não viram passo. Um comando com erro (por exemplo um alloc sem espaço) vira um passo normal, só que a memória não muda e a mensagem de erro aparece em vermelho.

### Struct `Passo` (`interface/passos.h`)

Além da cópia da memória, cada passo guarda o que a tela precisa para mostrar o que mudou:

| Campo | Significado |
|---|---|
| `comando` | Linha do roteiro |
| `mensagem`, `detalhe` | Texto do que aconteceu (ou a mensagem de erro) |
| `erro` | 1 se o comando deu erro |
| `tipo` | `TIPO_INIT`, `TIPO_ALLOC`, `TIPO_FREE`, `TIPO_DEFRAG` ou `TIPO_OUTRO` |
| `alvo_inicio`, `alvo_tamanho` | Bloco alocado (alloc) ou bloco liberado (free) |
| `buraco_inicio`, `buraco_tamanho` | Buraco escolhido (alloc) ou buraco que sobrou depois da coalescência (free) |
| `examinados_inicio[]`, `examinados_tamanho[]`, `qtd_examinados` | Buracos que o alloc olhou, na ordem |

A struct `Roteiro` junta tudo: o vetor de passos, o histórico e a memória que aparece na tela.

### Buracos examinados

Para saber qual buraco o alloc vai escolher, `passos.c` chama a mesma função de busca (`buscar_first_fit`, `buscar_best_fit`, `buscar_worst_fit` ou `buscar_next_fit`) na memória de antes do comando. Depois, `marcar_examinados` refaz a ordem em que o algoritmo olha os buracos:

- **First Fit:** do menor endereço até o escolhido.
- **Best Fit e Worst Fit:** todos os buracos, porque precisam comparar todos.
- **Next Fit:** primeiro os buracos que terminam depois do ponteiro, depois volta para o início da memória, até o escolhido.
- **Sem espaço:** todos os buracos.

Esses buracos aparecem com contorno laranja e com o número da ordem no mapa "antes do passo", e o escolhido aparece em verde.

### Tela

- Os textos usam a fonte **Liberation Sans**, que tem o mesmo desenho do Arial e fica em `interface/fonte/`. Ela tem licença livre (SIL Open Font License), que permite distribuir junto com o projeto, e a licença está na mesma pasta. A fonte é carregada com as letras acentuadas e o ç. Se o arquivo não for encontrado, o programa usa o Arial do Windows e, por último, a fonte padrão do raylib. Todo texto passa pelas funções `texto` e `largura_texto` de `tela.c`, então para trocar a fonte basta mudar `carregar_fonte`.
- `tela.c` tem as funções de desenho: mapa (`desenhar_mapa`), escala de endereços, ponteiro do Next Fit, contornos do que mudou, legenda, painéis e um botão simples (`botao`), que desenha e devolve 1 quando é clicado.
- `interface.c` tem o `main`, as duas telas (escolher roteiro e simulação), os atalhos de teclado e a reprodução automática. A reprodução soma o tempo de cada quadro (`GetFrameTime`) e avança um passo quando passa do intervalo digitado.
- São dois mapas, "antes do passo" e "depois do passo", porque assim dá para ver na mesma tela o buraco escolhido (que existia antes), o bloco novo (que existe depois) e as posições antigas e novas dos blocos movidos pelo defrag.
- A escolha do roteiro é feita pela lista da pasta `roteiros/`, arrastando um arquivo para a janela ou passando o caminho na linha de comando. O raylib não tem janela de "abrir arquivo", e essas três formas não precisam de nenhuma biblioteca a mais.

## 8. Correções feitas na parte 2 junto com a interface

- `defrag.c` usava `checar_init` sem incluir `inicializacao.h`. No gcc 14 ou mais novo isso é erro de compilação, e o include foi adicionado.
- O `defrag opt` criava o vetor de blocos com espaço só para os blocos ocupados mais um, e um `alloc` feito depois dele escrevia fora do vetor. Agora todo defrag cria o vetor com `mem->tamanho` posições.
- `defrag.c`, `next_fit.c` e `historico.c` foram reescritos no mesmo padrão do resto do código (comentários `//`, sem linhas em branco dentro das funções). O `defrag.c` passou a usar uma única função (`mover_blocos`) para as três opções. A saída da CLI foi comparada com a versão anterior em 500 roteiros aleatórios e ficou idêntica.

## 9. Teste com Huge Pages (`src/benchmark.c`)

### Páginas, TLB e huge pages

- A memória de um processo é dividida em páginas, normalmente de 4 KB. Em todo acesso, o endereço virtual precisa ser traduzido para o endereço físico usando a tabela de páginas.
- A TLB é uma cache pequena dentro do processador que guarda as últimas traduções. Se a tradução está na TLB, o acesso é rápido. Se não está (TLB miss), o processador precisa consultar a tabela de páginas na memória antes de fazer o acesso.
- Com huge pages, cada página tem 2 MB. A mesma memória fica com 512 vezes menos páginas: os 212 MB do teste são 54272 páginas de 4 KB ou só 106 páginas de 2 MB. Com tão poucas páginas, as traduções cabem na TLB e os TLB misses quase somem.

### Como o teste funciona

- São dois buffers de 212 MB, iguais ao exemplo da aula: um com `malloc` (páginas de 4 KB) e outro com `mmap` e `MAP_HUGETLB` (páginas de 2 MB). Os dois recebem um `memset` antes da medição, então o primeiro toque nas páginas fica fora do tempo.
- A memória simulada é criada com `init(&mem, 54272)`. Cada unidade do simulador representa uma página de 4 KB do buffer, então um bloco que começa em `inicio` usa o buffer a partir de `inicio * 4096`. Assim o vetor de blocos fica pequeno e o simulador continua igual.
- A carga tem 5000 operações sorteadas com `srand(42)`. Uma em cada três é um `free` de um bloco alocado sorteado. As outras são `alloc` de 1 a 2048 unidades (até 8 MB) com First, Best, Worst ou Next Fit sorteado. Se o pedido não cabe em nenhum buraco mas cabe no espaço livre total, é feito um `defrag end` antes. Se não cabe nem no total, o pedido é ignorado.
- Depois de cada operação, o teste escreve um byte em cada página de todos os blocos alocados, com passo de 4096 como no laço do exemplo da aula. Cada escrita cai numa página de 4 KB diferente: com páginas normais quase toda escrita precisa de uma tradução que não está na TLB, e com huge pages as 106 traduções ficam na TLB.
- A semente é a mesma nas duas execuções, então as operações e as escritas são exatamente as mesmas. O total de escritas aparece na saída para mostrar isso.
- O tempo é medido com `clock_gettime(CLOCK_MONOTONIC)` em volta do laço das operações. As operações do simulador são iguais nas duas versões, então a diferença de tempo vem das escritas no buffer.
- O ganho é `(tempo 4 KB - tempo 2 MB) / tempo 4 KB`, em porcentagem.

### Onde roda

- Precisa de Linux, porque `MAP_HUGETLB` é do Linux e as huge pages precisam ser reservadas antes com `sudo sysctl -w vm.nr_hugepages=800` (o script `scripts/habilitar_hugepages.sh` faz isso e mostra o resultado de `/proc/meminfo`). Por isso o `benchmark` não entra no Docker nem no build do Windows, e o `make` padrão continua compilando só o simulador.
- Dentro de uma máquina virtual o ganho pode não aparecer, porque as páginas de 2 MB da máquina virtual podem continuar sendo páginas de 4 KB no computador de verdade. Num teste feito em máquina virtual, o próprio exemplo da aula ficou mais lento com huge pages. O teste deve ser rodado no mesmo tipo de máquina em que o exemplo da aula mostra a melhora.
