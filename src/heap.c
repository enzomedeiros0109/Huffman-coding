#include <stdio.h>
#include <stdlib.h>

#include "heap.h"

static void swap(Node **a, Node **b)
{
    Node *tmp = *a;
    *a = *b;
    *b = tmp;
}

MinHeap* heap_create(int capacity)
{
    MinHeap *heap = (MinHeap*)malloc(sizeof(MinHeap));
    if(heap == NULL)
    {
        perror("Erro ao alocar memória para o heap.");
        exit(EXIT_FAILURE);
    }

    heap->data = (Node**)malloc(sizeof(Node*) * (size_t)capacity);
    if(heap->data == NULL)
    {
        perror("Erro ao alocar memória para o heap.");
        exit(EXIT_FAILURE);
    }

    heap->size = 0;
    heap->capacity = capacity;
    return heap;
}

void heap_destroy(MinHeap *heap)
{
    if(heap == NULL)
    {
        return;
    }
    free(heap->data);
    free(heap);
}

int heap_size(const MinHeap *heap)
{
    return heap->size;
}

/* Insere no fim do vetor e "sobe" o elemento enquanto ele tiver frequencia
 * menor que a do pai (sift-up). */
void heap_push(MinHeap *heap, Node *node)
{
    if(heap->size == heap->capacity)
    {
        fprintf(stderr, "Erro: heap cheio.\n");
        exit(EXIT_FAILURE);
    }

    int i = heap->size++;
    heap->data[i] = node;

    while(i > 0)
    {
        int parent = (i - 1) / 2;
        if(heap->data[i]->freq >= heap->data[parent]->freq)
        {
            break;
        }
        swap(&heap->data[i], &heap->data[parent]);
        i = parent;
    }
}

/* Remove a raiz (o minimo), coloca o ultimo elemento no lugar dela e o
 * "desce" trocando-o com o menor filho enquanto for necessario (sift-down). */
Node* heap_pop(MinHeap *heap)
{
    if(heap->size == 0)
    {
        return NULL;
    }

    Node *min = heap->data[0];
    heap->data[0] = heap->data[--heap->size];

    int i = 0;
    while(1)
    {
        int left = 2 * i + 1;
        int right = 2 * i + 2;
        int smallest = i;

        if(left < heap->size && heap->data[left]->freq < heap->data[smallest]->freq)
        {
            smallest = left;
        }
        if(right < heap->size && heap->data[right]->freq < heap->data[smallest]->freq)
        {
            smallest = right;
        }
        if(smallest == i)
        {
            break;
        }

        swap(&heap->data[i], &heap->data[smallest]);
        i = smallest;
    }

    return min;
}
