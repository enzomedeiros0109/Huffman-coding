#ifndef CODES_H
#define CODES_H

#include "huffman.h"

/* Com ate 256 folhas, o codigo mais longo possivel tem 255 bits. */
#define MAX_CODE_LEN 256

/* Codigo binario de um caractere: bits[i] vale 0 ou 1. */
typedef struct
{
    unsigned char bits[MAX_CODE_LEN];
    int length;                 /* 0 = caractere nao aparece no arquivo */
} Code;

/* Tabela de codigos: indexada diretamente pelo proprio byte (0..255). */
typedef struct
{
    Code codes[NUM_SYMBOLS];
} CodeTable;

/* Percorre a arvore e preenche a tabela. Se a raiz for uma folha (um unico
 * caractere distinto), ele recebe o codigo "0", de 1 bit. */
void build_code_table(Node *root, CodeTable *table);

#endif
