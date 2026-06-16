// ============================================================================
//  Implementacao das operacoes da arvore de van Emde Boas.
//  Algoritmos no estilo do CLRS, adaptados para clusters em tabela de hash.
// ============================================================================

#include "veb.hpp"

// ---------------------------------------------------------------------------
//  Construcao / destruicao
// ---------------------------------------------------------------------------
VEB::VEB(int bits) {
    w        = bits;
    empty    = true;
    min      = 0;
    max      = 0;
    lowBits  = w >> 1;          // w / 2  (so' shift)
    highBits = w - lowBits;

    if (w > 1) {
        // Resumo eager (cadeia de profundidade constante: 32->16->8->4->2->1).
        summary  = new VEB(highBits);
        clusters = new HashTable<VEB*>();   // clusters criados sob demanda
    } else {
        summary  = nullptr;     // caso base: so' min/max
        clusters = nullptr;
    }
}

VEB::~VEB() {
    if (summary) delete summary;
    if (clusters) {
        for (auto& s : clusters->slots)
            if (s.used) delete s.val;        // libera os clusters-filhos
        delete clusters;
    }
}

// ---------------------------------------------------------------------------
//  Insercao interna (assume que x ainda NAO esta na estrutura)
// ---------------------------------------------------------------------------
static void insert_internal(VEB* V, uint32_t x) {
    if (V->empty) {                          // no' vazio: x vira o unico elemento
        V->min = V->max = x;
        V->empty = false;
        return;
    }
    if (x < V->min) {                        // x passa a ser o minimo;
        uint32_t t = V->min; V->min = x; x = t; // o antigo minimo desce aos clusters
    }
    if (V->w > 1) {
        uint32_t h = V->high(x), l = V->low(x);
        VEB** c = V->clusters->find(h);
        if (!c) {                            // cluster ainda nao existe
            VEB* child = new VEB(V->lowBits);
            V->clusters->insert(h, child);
            insert_internal(V->summary, h);  // marca cluster h como nao vazio
            insert_internal(child, l);
        } else {
            insert_internal(*c, l);
        }
    }
    if (x > V->max) V->max = x;
}

void veb_insert(VEB* V, uint32_t x) {
    if (!veb_member(V, x))                    // evita insercao duplicada
        insert_internal(V, x);
}

// ---------------------------------------------------------------------------
//  Pertinencia
// ---------------------------------------------------------------------------
bool veb_member(VEB* V, uint32_t x) {
    if (V->empty) return false;
    if (x == V->min || x == V->max) return true;
    if (V->w == 1) return false;
    VEB** c = V->clusters->find(V->high(x));
    if (!c) return false;
    return veb_member(*c, V->low(x));
}

// ---------------------------------------------------------------------------
//  Remocao
// ---------------------------------------------------------------------------
static void remove_internal(VEB* V, uint32_t x) {
    if (V->min == V->max) {                  // unico elemento -> no' fica vazio
        V->empty = true;
        return;
    }
    if (V->w == 1) {                         // caso base com dois elementos {0,1}
        V->min = V->max = (x == 0) ? 1u : 0u;
        return;
    }
    if (x == V->min) {                       // removendo o minimo: escolhe novo min
        uint32_t firstCluster = V->summary->min;
        VEB** c = V->clusters->find(firstCluster);
        x = V->index(firstCluster, (*c)->min);
        V->min = x;                          // novo minimo sai dos clusters
    }

    uint32_t h = V->high(x), l = V->low(x);
    VEB** c = V->clusters->find(h);
    remove_internal(*c, l);

    if ((*c)->empty) {                       // cluster ficou vazio
        delete *c;
        V->clusters->erase(h);
        remove_internal(V->summary, h);
        if (x == V->max) {                   // atualiza o maximo
            if (V->summary->empty) {
                V->max = V->min;
            } else {
                uint32_t sm = V->summary->max;
                VEB** cc = V->clusters->find(sm);
                V->max = V->index(sm, (*cc)->max);
            }
        }
    } else if (x == V->max) {                 // maximo estava neste cluster
        V->max = V->index(h, (*c)->max);
    }
}

void veb_remove(VEB* V, uint32_t x) {
    if (veb_member(V, x))                     // so' remove se existir
        remove_internal(V, x);
}

// ---------------------------------------------------------------------------
//  Sucessor: menor elemento estritamente maior que x (false => +INF)
// ---------------------------------------------------------------------------
bool veb_successor(VEB* V, uint32_t x, uint32_t& out) {
    if (V->empty) return false;
    if (V->w == 1) {
        if (x == 0 && V->max == 1) { out = 1; return true; }
        return false;
    }
    if (x < V->min) { out = V->min; return true; }

    uint32_t h = V->high(x), l = V->low(x);
    VEB** c = V->clusters->find(h);
    if (c && l < (*c)->max) {                 // sucessor esta no mesmo cluster
        uint32_t off;
        veb_successor(*c, l, off);
        out = V->index(h, off);
        return true;
    }
    // procura o proximo cluster nao vazio no resumo
    uint32_t succH;
    if (!veb_successor(V->summary, h, succH)) return false;
    VEB** cc = V->clusters->find(succH);
    out = V->index(succH, (*cc)->min);
    return true;
}

// ---------------------------------------------------------------------------
//  Predecessor: maior elemento estritamente menor que x (false => -INF)
// ---------------------------------------------------------------------------
bool veb_predecessor(VEB* V, uint32_t x, uint32_t& out) {
    if (V->empty) return false;
    if (V->w == 1) {
        if (x == 1 && V->min == 0) { out = 0; return true; }
        return false;
    }
    if (x > V->max) { out = V->max; return true; }

    uint32_t h = V->high(x), l = V->low(x);
    VEB** c = V->clusters->find(h);
    if (c && l > (*c)->min) {                 // predecessor esta no mesmo cluster
        uint32_t off;
        veb_predecessor(*c, l, off);
        out = V->index(h, off);
        return true;
    }
    // procura o cluster nao vazio anterior no resumo
    uint32_t predH;
    if (!veb_predecessor(V->summary, h, predH)) {
        if (x > V->min) { out = V->min; return true; } // cai no minimo (fora dos clusters)
        return false;
    }
    VEB** cc = V->clusters->find(predH);
    out = V->index(predH, (*cc)->max);
    return true;
}
