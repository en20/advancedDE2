# Árvore de van Emde Boas com Tabela de Dispersão 5-universal

Trabalho de Estruturas de Dados Avançadas.

**Equipe (graduação, 2 membros):** Enzo Lozano e Davi Farias.

Implementação de uma árvore de **van Emde Boas (vEB)** com **espaço linear** no
número de elementos, usando uma **tabela de dispersão com tempo de consulta
constante** para guardar apenas os *clusters* não vazios.

---

## Linguagem e versão

- **C++17** (compilado com `g++` / MinGW-w64 GCC 16.1, mas qualquer GCC/Clang
  com suporte a C++17 funciona).
- Sem dependências externas (apenas a biblioteca padrão).

---

## Como compilar e executar

O programa recebe um arquivo de texto (`.txt`) como argumento, com uma operação
por linha, e imprime os resultados no terminal.

```sh
make build                  # compila e gera programa.exe
make run                    # executa com o arquivo padrão (entrada.txt)
make run INPUT=arquivo.txt  # executa com outro arquivo de entrada
make clean                  # remove o executável
```

Sem o `make`, basta:

```sh
g++ -O2 -std=c++17 -Wall main.cpp veb.cpp -o programa.exe
./programa.exe entrada.txt
```

Para comparar com uma saída esperada (como sugerido no enunciado):

```sh
./programa.exe entrada.txt > saida.txt
diff saida.txt saida_esperada.txt   # no Windows/cmd use: fc saida.txt saida_esperada.txt
```

---

## Operações de entrada

| Linha       | Ação                                                            | Saída                          |
|-------------|-----------------------------------------------------------------|--------------------------------|
| `INC x`     | Inclui o inteiro `x`                                            | (nada)                         |
| `REM x`     | Remove `x`, se existir                                         | (nada)                         |
| `SUC x`     | Sucessor: menor valor **estritamente maior** que `x`           | `SUC x <res>` ou `SUC x +INF`  |
| `PRE x`     | Predecessor: maior valor **estritamente menor** que `x`        | `PRE x <res>` ou `PRE x -INF`  |
| `IMP`       | Imprime o mínimo e os valores dos clusters não vazios          | `IMP` + linha `Min: ...`       |

Exemplo (`entrada.txt`):

```
INC 655364
INC 65535
SUC 100000
IMP
```

Saída:

```
SUC 100000 655364
IMP
Min: 65535, C[10]: 4
```

Na operação `IMP`, o mínimo global **não** aparece em nenhum cluster (é uma
propriedade da vEB: o mínimo é guardado à parte). Cada `C[i]` lista, em ordem
crescente, as partes baixas (`low`) dos elementos que estão no cluster `i`.

---

## Arquivos, estruturas e funções

### `hash_table.hpp` — Tabela de dispersão 5-universal

Base teórica: **Thorup & Zhang, "Tabulation Based 5-Universal Hashing and Linear
Probing"** (ALENEX 2010 / SIAM J. Comput. 2012; resultados de 2004) e **Siegel,
"On Universal Classes of Extremely Random Constant-Time Hash Functions"** (SIAM
J. Comput. 2004).

- **`struct FiveUniversalHash`** — função de hash **5-universal por tabulação**.
  A chave (até 16 bits) é partida em dois caracteres de 8 bits, `a` (byte alto)
  e `b` (byte baixo), e a função é

  ```
  h(a, b) = T0[a] XOR T1[b] XOR T2[(a + b) mod 257]
  ```

  onde `T0`, `T1`, `T2` são tabelas preenchidas com valores aleatórios e `257`
  é primo (`> 2^8`). Pelo teorema de Thorup-Zhang, como cada tabela é totalmente
  aleatória (logo 5-universal) e independente das outras, `h` é **5-universal**.
  - `init(seed)` — preenche as três tabelas.
  - `hash(key)` — calcula o hash.

- **`template <typename V> struct HashTable`** — tabela genérica `uint32_t -> V`,
  com **endereçamento aberto + sondagem linear** e **table doubling/halving**
  (garante espaço linear). Pela 5-independência da função de hash, a **consulta
  é O(1) esperado** (resultado de Pagh et al. usado por Thorup-Zhang); inclusão
  e remoção podem ser lentas (reconstroem a tabela), o que não importa pois o
  que se exige é consulta rápida.
  - `find(key)` — **consulta em tempo constante esperado**.
  - `insert(key, val)` — insere/atualiza; dobra a capacidade se a carga > 1/2.
  - `erase(key)` — remoção com *backward-shift deletion* (Algoritmo R de Knuth),
    sem *tombstones*; divide a capacidade se a carga < 1/8.
  - `raw_insert`, `resize_to` — auxiliares internos.

### `veb.hpp` / `veb.cpp` — Árvore de van Emde Boas

- **`struct VEB`** — um nó da árvore. Campos principais:
  - `w` — número de bits do universo deste nó (universo = `2^w`; a raiz usa
    `w = 32`).
  - `empty`, `min`, `max` — vazio? menor e maior elemento. O `min` **não** é
    guardado nos clusters.
  - `lowBits`, `highBits` — `w/2` e `w - w/2`. O número de clusters e o tamanho
    de cada cluster são calculados **apenas com shift e AND**:
    - tamanho do cluster = `1 << lowBits`
    - número de clusters = `1 << highBits`
    - `high(x) = x >> lowBits`, `low(x) = x & ((1 << lowBits) - 1)`,
      `index(h, l) = (h << lowBits) | l`
  - `clusters` — `HashTable<VEB*>` com os clusters **não vazios** (espaço linear).
  - `summary` — vEB de resumo (quais clusters estão não vazios).

- **Funções de operação** (em `veb.cpp`):
  - `veb_insert(V, x)` — inclusão (INC).
  - `veb_remove(V, x)` — remoção (REM).
  - `veb_member(V, x)` — teste de pertinência (usado por INC/REM).
  - `veb_successor(V, x, out)` — sucessor (SUC); retorna `false` se for `+INF`.
  - `veb_predecessor(V, x, out)` — predecessor (PRE); retorna `false` se `-INF`.
  - Auxiliares estáticas `insert_internal` e `remove_internal` implementam a
    recursão no estilo do CLRS.

### `main.cpp` — Programa principal

- Lê o arquivo passado como argumento, interpreta cada linha (`INC`, `REM`,
  `SUC`, `PRE`, `IMP`) e aplica a operação sobre uma `VEB` de 32 bits.
- **`imprimir(root)`** — implementa a operação `IMP`: imprime `Min:` seguido,
  para cada cluster não vazio do primeiro nível (em ordem crescente), de
  `C[i]: ...` com os valores `low` daquele cluster em ordem crescente.

### Demais arquivos

- `Makefile` — alvos `build`, `run` e `clean`.
- `entrada.txt` — entrada de exemplo (a do enunciado).
- `saida_esperada.txt` — saída esperada para `entrada.txt`.

---

## Referências

- M. Thorup, Y. Zhang. *Tabulation Based 5-Universal Hashing and Linear Probing*.
  ALENEX 2010; versão de periódico em *SIAM J. Comput.* 41(2), 2012
  (resultados originais de 2004).
- A. Siegel. *On Universal Classes of Extremely Random Constant-Time Hash
  Functions*. *SIAM J. Comput.* 33(3), 2004.
- T. H. Cormen, C. E. Leiserson, R. L. Rivest, C. Stein. *Introduction to
  Algorithms* (CLRS), capítulo de van Emde Boas Trees.
