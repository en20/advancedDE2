#ifndef HASH_TABLE_HPP
#define HASH_TABLE_HPP

// ============================================================================
//  Tabela de dispersao com tempo de CONSULTA constante
//  --------------------------------------------------------------------------
//  Implementacao baseada nos trabalhos de:
//    - Thorup & Zhang, "Tabulation Based 5-Universal Hashing and Linear
//      Probing" (ALENEX 2010 / SIAM J. Comput. 2012; resultado de 2004).
//    - Siegel, "On Universal Classes of Extremely Random Constant-Time Hash
//      Functions" (SIAM J. Comput. 2004) -- motivacao teorica de por que
//      é possivel ter alta independencia com consulta em tempo constante.
//
//  Ideia central (5-independencia):
//    Pagh et al. provaram que o "linear probing" (enderecamento aberto com
//    sondagem linear) tem tempo de consulta ESPERADO CONSTANTE desde que a
//    funcao de hash seja 5-independente (5-universal). Aqui usamos exatamente
//    a construcao de hash 5-universal por TABULACAO de Thorup-Zhang para 2
//    caracteres:
//
//        h(x,y) = T0[x] XOR T1[y] XOR T2[(x + y) mod p]
//
//    onde a chave (de ate 16 bits) é partida em dois caracteres de 8 bits
//    (x = byte alto, y = byte baixo), p = 257 e' primo (p > 2^8) e T0, T1, T2
//    sao tabelas preenchidas com valores aleatorios. Como cada tabela é
//    totalmente aleatoria (logo 5-universal) e elas sao independentes, o
//    Teorema de Thorup-Zhang garante que h é 5-universal.
//
//    Consequencia: a busca (find) custa O(1) esperado. Inclusao/remocao NAO
//    precisam ser rapidas -- usamos "table doubling/halving" (redimensiona-
//    mento) para garantir espaco linear, o que ocasionalmente reconstroi a
//    tabela inteira, mas isso nao afeta o custo da consulta.
// ============================================================================

#include <cstdint>
#include <vector>
#include <random>

// ---------------------------------------------------------------------------
//  Funcao de hash 5-universal por tabulacao (Thorup-Zhang, c = 2 caracteres)
// ---------------------------------------------------------------------------
struct FiveUniversalHash {
    static const uint32_t P = 257;   // primo > 2^8 (alfabeto dos caracteres)
    uint32_t T0[256];                // tabela do caractere alto      (5-universal)
    uint32_t T1[256];                // tabela do caractere baixo     (5-universal)
    uint32_t T2[257];                // tabela do caractere derivado  (5-universal)

    // Preenche as tres tabelas com valores aleatorios. Cada entrada e'
    // independente e uniforme, portanto cada tabela e' (ate) infinitamente
    // independente -- em particular 5-universal, como exige o teorema.
    void init(uint64_t seed) {
        std::mt19937_64 rng(seed);
        for (int i = 0; i < 256; i++) { T0[i] = (uint32_t)rng(); T1[i] = (uint32_t)rng(); }
        for (int i = 0; i < 257; i++) { T2[i] = (uint32_t)rng(); }
    }

    // h(chave) = T0[alto] XOR T1[baixo] XOR T2[(alto + baixo) mod P]
    uint32_t hash(uint32_t key) const {
        uint32_t a = (key >> 8) & 0xFF;          // caractere alto  (8 bits)
        uint32_t b =  key       & 0xFF;          // caractere baixo (8 bits)
        return T0[a] ^ T1[b] ^ T2[(a + b) % P];  // caractere derivado em Z_P
    }
};

// Instancia global da funcao de hash (C++17 inline variable). Deve ser
// inicializada uma vez no inicio do programa com g_hash.init(semente).
inline FiveUniversalHash g_hash;

// ---------------------------------------------------------------------------
//  Tabela de dispersao generica: chave uint32_t -> valor V
//  Enderecamento aberto com sondagem linear + table doubling/halving.
//  A sondagem linear garante que o comprimento da maior lista é
//  O(log n / log log n) com alta probabilidade
//  Se a gente utlizasse uma lista encadeada em vez de sondagem linear
//  não poderíamos garantir o O(log n / log log n) com alta probabilidade  
// ---------------------------------------------------------------------------
template <typename V>
struct HashTable {
    struct Slot {
        uint32_t key;
        V        val;
        bool     used;
    };

    std::vector<Slot> slots;   // vetor de posicoes
    size_t            count;   // numero de elementos armazenados
    size_t            mask;    // capacidade - 1 (capacidade e' potencia de 2)

    static const size_t MIN_CAP = 2;

    HashTable() : count(0), mask(0) { resize_to(MIN_CAP); }

    // Reconstroi a tabela com nova capacidade (potencia de 2) reinserindo
    // todos os elementos. Usado pelo doubling/halving.
    void resize_to(size_t newcap) {
        std::vector<Slot> old = std::move(slots);
        slots.assign(newcap, Slot{0, V(), false});
        mask  = newcap - 1;
        count = 0;
        for (auto& s : old)
            if (s.used) raw_insert(s.key, s.val);
    }

    // Insercao "crua" (sem checar duplicata nem redimensionar).
    void raw_insert(uint32_t key, const V& val) {
        size_t i = g_hash.hash(key) & mask;     // posicao inicial
        while (slots[i].used) i = (i + 1) & mask; // sondagem linear
        slots[i] = Slot{key, val, true};
        count++;
    }

    // CONSULTA em tempo O(1) esperado: retorna ponteiro para o valor ou
    // nullptr se a chave nao existe.
    V* find(uint32_t key) {
        size_t i = g_hash.hash(key) & mask;
        while (slots[i].used) {
            if (slots[i].key == key) return &slots[i].val;
            i = (i + 1) & mask;
        }
        return nullptr;
    }

    // Insere (ou atualiza) uma chave. Pode ser lento por causa do doubling.
    void insert(uint32_t key, const V& val) {
        if (V* p = find(key)) { *p = val; return; }
        if ((count + 1) * 2 > slots.size())     // fator de carga > 1/2 -> dobra
            resize_to(slots.size() * 2);
        raw_insert(key, val);
    }

    // Remocao com "backward-shift deletion" (Algoritmo R de Knuth): mantem o
    // invariante da sondagem linear sem usar marcadores (tombstones), de modo
    // que a consulta continua O(1). Pode ser lento por causa do halving.
    void erase(uint32_t key) {
        size_t i = g_hash.hash(key) & mask;
        while (slots[i].used && slots[i].key != key) i = (i + 1) & mask;
        if (!slots[i].used) return;             // chave nao existe

        size_t j = i;
        while (true) {
            slots[i].used = false;              // abre o "buraco" em i
            while (true) {
                j = (j + 1) & mask;
                if (!slots[j].used) {           // achou posicao vazia: terminou
                    count--;
                    if (slots.size() > MIN_CAP && count * 8 < slots.size())
                        resize_to(slots.size() / 2);   // carga < 1/8 -> divide
                    return;
                }
                size_t k = g_hash.hash(slots[j].key) & mask; // posicao "natural"
                // k esta ciclicamente em (i, j]? Se sim, o elemento j esta bem
                // posicionado em relacao ao buraco e nao deve ser movido.
                bool in_range = (i <= j) ? (i < k && k <= j) : (i < k || k <= j);
                if (!in_range) break;           // pode mover j para o buraco i
            }
            slots[i] = slots[j];                // move e cria novo buraco em j
            i = j;
        }
    }
};

#endif // HASH_TABLE_HPP
