#ifndef HUFFMAN_H
#define HUFFMAN_H

#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>

#define OFFSET_INCREMENT 5

/* Quantidade de simbolos possiveis: o arquivo e lido byte a byte (0..255). */
#define NUM_SYMBOLS 256

/* No da arvore de Huffman. Folhas guardam o caractere 'c'; nos internos tem
 * sempre dois filhos. Convencao: esquerda = bit 0, direita = bit 1. */
typedef struct Node
{
    unsigned char c;
    uint64_t freq;          /* era int: uint64_t suporta arquivos grandes */
    struct Node *left;
    struct Node *right;
} Node;

Node* create_node(unsigned char c, uint64_t freq);

bool is_leaf(Node *node);

/* Constroi a arvore de Huffman a partir das frequencias usando o heap minimo.
 * Retorna NULL se nenhum caractere tem frequencia > 0 (arquivo vazio). */
Node* build_huffman_tree(const uint64_t freq[NUM_SYMBOLS]);

/* Pre-ordem: no interno -> caractere '0'; folha -> caractere '1' + o byte. */
void serialize_huffman_tree(Node *node, FILE *file);

/* Le a serializacao byte a byte, recursivamente.
 * Retorna NULL se o arquivo terminar antes ou o formato for invalido. */
Node* deserialize_huffman_tree(FILE *file);

void free_tree(Node *node);

void print_huffman_tree(Node *node);

void print_tree_util_(Node *node, int offset);

#endif
