# Documentação de implementação

Este documento explica as estruturas de dados e as decisões tomadas no simulador. Por enquanto cobre a parte de alocação e liberação (Pessoa 1). As outras partes (Next Fit, defrag e simulação visual) devem acrescentar suas seções aqui.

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
| Ponteiro do Next Fit | Atualizado em toda alocação que dá certo, com qualquer algoritmo | O enunciado define o ponteiro como "logo após o último bloco alocado". **A pessoa do Next Fit deve confirmar** |
| Nenhum bloco ativo | `Blocos ativos: nenhum` | Não especificado |
| Outros erros | Mensagens próprias começando com `Erro:` (id inexistente, endereço inválido, tamanho inválido, memória não iniciada) | O enunciado só fixa o texto do erro sem espaço |
| Memória muito grande | O mapa continua com um caractere por byte | O enunciado não fala de escala |

## 5. Organização do código

| Arquivo | Conteúdo |
|---|---|
| `src/modelo/*.h` | Structs `Bloco`, `Memoria`, `Estatisticas` e enum `FitAlg` |
| `src/operacoes/inicializacao.c` | `init`, `encerrar` (libera o vetor), `checar_init` |
| `src/algoritmos/*.c` | `buscar_first_fit`, `buscar_best_fit`, `buscar_worst_fit` |
| `src/operacoes/alocacao.c` | `alloc`, `inserir_bloco` |
| `src/operacoes/liberacao.c` | `free_id`, `free_addr`, `liberar_bloco`, `coalescer`, `remover_bloco` |
| `src/exibicao/exibicao.c` | `calcular_estatisticas`, `montar_mapa`, `show`, `stats` |
| `src/main.c` | CLI básica: lê comandos do teclado ou de um roteiro e chama as funções |

Os nomes das funções principais (`init`, `alloc`, `free_id`, `free_addr`, `show`, `stats`) são os mesmos da tabela "Métodos a Implementar" do enunciado. A única diferença é que todas recebem um ponteiro para a `Memoria`, em vez de usar uma variável global.

## 6. Como as outras partes se encaixam

- **Next Fit**: criar `src/algoritmos/next_fit.c/.h` com `int buscar_next_fit(Memoria *mem, int tamanho)` usando `mem->ponteiro_next`, e trocar o `else` de "não implementado" no `alloc` por essa chamada. O Makefile já compila qualquer `.c` novo dentro de `src/`.
- **Defrag**: criar `src/operacoes/defrag.c/.h`. Pode reaproveitar `coalescer` e `remover_bloco`, e precisa zerar `mem->ponteiro_next` no final.
- **Simulação visual**: `calcular_estatisticas` e `montar_mapa` devolvem os dados sem imprimir. As funções de alocação e liberação devolvem o id ou se deu certo. Para o "Voltar", basta guardar uma cópia da `Memoria` a cada passo, copiando também o vetor `blocos`.
