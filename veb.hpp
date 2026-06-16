#ifndef VEB_HPP
#define VEB_HPP

// ============================================================================
//  Arvore de van Emde Boas (vEB) com espaco LINEAR no numero de elementos.
//  --------------------------------------------------------------------------
//  - Universo de palavra de 32 bits (U = 2^32).
//  - Cada no' guarda apenas os clusters NAO vazios, usando a tabela de
//    dispersao 5-universal (hash_table.hpp). Isso da' espaco linear, no lugar
//    do vetor de sqrt(U) ponteiros da vEB classica.
//  - O calculo de "numero de clusters" e "tamanho de cada cluster" usa apenas
//    deslocamentos (shift) e AND, como pedido.
//
//  Para um no' de w bits (universo 2^w):
//      lowBits     = w / 2                 -> deslocamento (w >> 1)
//      highBits    = w - lowBits
//      tamanho do cluster = 2^lowBits      = (1 << lowBits)
//      num. de clusters   = 2^highBits     = (1 << highBits)
//      high(x) = x >> lowBits
//      low(x)  = x &  ((1 << lowBits) - 1)
//      index(h,l) = (h << lowBits) | l
//
//  Como 32 = 32,16,8,4,2,1 (sempre par ate' a base), as metades sao iguais.
//  O caso base e' w == 1 (universo {0,1}), tratado so' com min/max.
// ============================================================================

#include <cstdint>
#include "hash_table.hpp"

struct VEB {
    int  w;            // numero de bits deste no' (universo = 2^w)
    bool empty;        // true se o no' nao contem nenhum elemento
    uint32_t min;      // menor elemento (NAO e' guardado nos clusters)
    uint32_t max;      // maior elemento (E' guardado nos clusters)

    int lowBits;       // bits da parte baixa  (= w/2)
    int highBits;      // bits da parte alta   (= w - w/2)

    HashTable<VEB*>* clusters; // clusters nao vazios (nullptr no caso base)
    VEB*             summary;  // resumo dos clusters nao vazios (nullptr na base)

    explicit VEB(int bits);
    ~VEB();

    // --- contas com shift e AND ---
    uint32_t high(uint32_t x)  const { return x >> lowBits; }
    uint32_t low(uint32_t x)   const { return x & ((1u << lowBits) - 1u); }
    uint32_t index(uint32_t h, uint32_t l) const { return (h << lowBits) | l; }
};

// Operacoes publicas sobre a estrutura (raiz = no' de 32 bits).
void veb_insert(VEB* V, uint32_t x);                    // INC
void veb_remove(VEB* V, uint32_t x);                    // REM
bool veb_member(VEB* V, uint32_t x);
bool veb_successor(VEB* V, uint32_t x, uint32_t& out);  // SUC (false => +INF)
bool veb_predecessor(VEB* V, uint32_t x, uint32_t& out);// PRE (false => -INF)

#endif // VEB_HPP
