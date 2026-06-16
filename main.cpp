// ============================================================================
//  Programa principal: le um arquivo de operacoes (uma por linha) e aplica
//  sobre uma arvore de van Emde Boas de 32 bits, imprimindo os resultados.
//
//  Operacoes aceitas (conforme o enunciado):
//      INC x   inclui x          (nada e' impresso)
//      REM x   remove x          (nada e' impresso)
//      SUC x   sucessor de x     (imprime "SUC x <res>" ou "SUC x +INF")
//      PRE x   predecessor de x  (imprime "PRE x <res>" ou "PRE x -INF")
//      IMP     imprime o minimo e os valores dos clusters nao vazios
//
//  Uso:  ./programa.exe entrada.txt
// ============================================================================

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <fstream>
#include <sstream>

#include "veb.hpp"

// Imprime a "visao do primeiro nivel" da estrutura (operacao IMP):
//   Min: <min>, C[i]: v1, v2, ..., C[j]: ...
// onde os valores de cada cluster sao as partes baixas (low) em ordem
// crescente. O minimo global NAO aparece em nenhum cluster (propriedade vEB).
static void imprimir(VEB* root) {
    printf("IMP\n");
    if (root->empty) {                 // estrutura vazia
        printf("Min:\n");
        return;
    }

    std::string line = "Min: " + std::to_string(root->min);

    if (root->summary && !root->summary->empty) {
        uint32_t h = root->summary->min;       // primeiro cluster nao vazio
        while (true) {
            VEB** c = root->clusters->find(h);
            VEB*  child = *c;

            uint32_t v = child->min;           // valores (low) em ordem crescente
            line += ", C[" + std::to_string(h) + "]: " + std::to_string(v);
            uint32_t nv;
            while (veb_successor(child, v, nv)) {
                line += ", " + std::to_string(nv);
                v = nv;
            }

            uint32_t nh;                        // proximo cluster nao vazio
            if (!veb_successor(root->summary, h, nh)) break;
            h = nh;
        }
    }
    printf("%s\n", line.c_str());
}

int main(int argc, char** argv) {
    if (argc < 2) {
        fprintf(stderr, "Uso: %s <arquivo_de_entrada.txt>\n", argv[0]);
        return 1;
    }

    std::ifstream in(argv[1]);
    if (!in) {
        fprintf(stderr, "Erro: nao foi possivel abrir o arquivo '%s'\n", argv[1]);
        return 1;
    }

    // Inicializa a funcao de hash 5-universal (semente fixa => saida
    // reproduzivel; troque por std::random_device para aleatoriedade real).
    g_hash.init(0x9E3779B97F4A7C15ULL);

    VEB* root = new VEB(32);            // universo de 32 bits

    std::string linha;
    while (std::getline(in, linha)) {
        std::istringstream ss(linha);
        std::string op;
        if (!(ss >> op)) continue;      // linha em branco

        if (op == "INC") {
            unsigned long x; ss >> x;
            veb_insert(root, (uint32_t)x);
        } else if (op == "REM") {
            unsigned long x; ss >> x;
            veb_remove(root, (uint32_t)x);
        } else if (op == "SUC") {
            unsigned long x; ss >> x;
            uint32_t r;
            if (veb_successor(root, (uint32_t)x, r))
                printf("SUC %lu %u\n", x, r);
            else
                printf("SUC %lu +INF\n", x);
        } else if (op == "PRE") {
            unsigned long x; ss >> x;
            uint32_t r;
            if (veb_predecessor(root, (uint32_t)x, r))
                printf("PRE %lu %u\n", x, r);
            else
                printf("PRE %lu -INF\n", x);
        } else if (op == "IMP") {
            imprimir(root);
        }
        // qualquer outra coisa e' ignorada
    }

    delete root;
    return 0;
}
