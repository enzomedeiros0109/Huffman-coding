#ifndef HEAP_H
#define HEAP_H

#include "huffman.h"

/*
 * Fila de prioridade implementada como heap minimo binario, em vetor.
 * Para todo indice i:  pai(i) = (i-1)/2,  esq(i) = 2i+1,  dir(i) = 2i+2,
 * e a frequencia de um pai e sempre <= a dos filhos. Assim o no de menor
 * frequencia esta sempre em data[0].
 */
typedef struct
{
    Node **data;    /* vetor de ponteiros para nos da arvore */
    int size;       /* quantidade de elementos no heap       */
    int capacity;   /* tamanho alocado do vetor              */
} MinHeap;

MinHeap* heap_create(int capacity);
void     heap_destroy(MinHeap *heap);
int      heap_size(const MinHeap *heap);
void     heap_push(MinHeap *heap, Node *node);   /* O(log n)                  */
Node*    heap_pop(MinHeap *heap);                /* O(log n), remove o minimo */

#endif
