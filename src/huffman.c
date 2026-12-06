#include <stdio.h>
#include <stdlib.h>

#include "huffman.h"
#include "heap.h"

/* Uma arvore valida tem no maximo 256 folhas, logo profundidade maxima 255.
 * O limite impede que um arquivo corrompido (ex.: milhares de '0' seguidos)
 * estoure a pilha na recursao da desserializacao. */
#define MAX_TREE_DEPTH 256

Node* create_node(unsigned char c, uint64_t freq)
{
    Node *new_node = (Node*)malloc(sizeof(Node));

    if(new_node == NULL)
    {
        perror("Erro ao alocar memória para o nó.");
        exit(EXIT_FAILURE);
    }

    new_node->c = c;
    new_node->freq = freq;
    new_node->left = NULL;
    new_node->right = NULL;

    return new_node;
}

bool is_leaf(Node *node)
{
    return (node->left == NULL && node->right == NULL);
}

/*
 * Algoritmo guloso de Huffman:
 *   1. cria uma folha para cada caractere com frequencia > 0 e a insere no heap;
 *   2. enquanto houver mais de um no no heap, retira os DOIS de menor
 *      frequencia, cria um no interno com eles como filhos (frequencia = soma)
 *      e insere esse novo no de volta no heap;
 *   3. o no que sobrar e a raiz.
 * Com k caracteres distintos sao feitas k-1 unioes, cada uma O(log k).
 */
Node* build_huffman_tree(const uint64_t freq[NUM_SYMBOLS])
{
    MinHeap *heap = heap_create(NUM_SYMBOLS);

    for(int c = 0; c < NUM_SYMBOLS; c++)
    {
        if(freq[c] > 0)
        {
            heap_push(heap, create_node((unsigned char)c, freq[c]));
        }
    }

    if(heap_size(heap) == 0)            /* arquivo vazio: nao ha arvore */
    {
        heap_destroy(heap);
        return NULL;
    }

    while(heap_size(heap) > 1)
    {
        Node *a = heap_pop(heap);       /* menor frequencia         */
        Node *b = heap_pop(heap);       /* segunda menor frequencia */

        Node *parent = create_node(0, a->freq + b->freq);
        parent->left = a;
        parent->right = b;
        heap_push(heap, parent);
    }

    /* Com um unico caractere distinto, a raiz e a propria folha. */
    Node *root = heap_pop(heap);
    heap_destroy(heap);
    return root;
}

void serialize_huffman_tree(Node *node, FILE *file)
{
    if(node == NULL)
    {
        return;
    }

    /* O formato exige os CARACTERES '0' e '1' como marcas (e nao os bytes
     * 0 e 1). O caractere da folha e gravado logo depois, como um byte
     * qualquer - pode ser '\n', '0', '1', etc. */
    if(is_leaf(node))
    {
        fputc('1', file);
        fputc(node->c, file);
    }
    else
    {
        fputc('0', file);
        serialize_huffman_tree(node->left, file);
        serialize_huffman_tree(node->right, file);
    }
}

/* Le um no e, recursivamente, toda a sua subarvore. A leitura e feita com
 * fgetc, um byte por vez: depois de '1' vem sempre exatamente 1 byte (o
 * caractere), e depois de '0' vem sempre duas subarvores. Por isso nao se
 * pode ler a "linha" com fgets: um '\n' que seja caractere de folha seria
 * confundido com o fim da linha. */
static Node* deserialize_node(FILE *file, int depth)
{
    if(depth > MAX_TREE_DEPTH)
    {
        return NULL;
    }

    int mark = fgetc(file);

    if(mark == '1')
    {
        int read_char = fgetc(file);
        if(read_char == EOF)
        {
            return NULL;
        }
        return create_node((unsigned char)read_char, 0);
    }
    else if(mark == '0')
    {
        Node *left = deserialize_node(file, depth + 1);
        if(left == NULL)
        {
            return NULL;
        }

        Node *right = deserialize_node(file, depth + 1);
        if(right == NULL)
        {
            free_tree(left);
            return NULL;
        }

        Node *new_node = create_node(0, 0);
        new_node->left = left;
        new_node->right = right;
        return new_node;
    }

    return NULL;                        /* EOF ou marca invalida */
}

Node* deserialize_huffman_tree(FILE *file)
{
    return deserialize_node(file, 0);
}

void free_tree(Node *node)
{
    if(node == NULL)
    {
        return;
    }

    free_tree(node->left);
    free_tree(node->right);
    free(node);
}

void print_huffman_tree(Node *node)
{
    if(node == NULL)
    {
        return;
    }

    printf("--- Árvore de Hufmman ---\n");
    print_tree_util_(node, 0);
    printf("\n-------------------------\n");
}

void print_tree_util_(Node *node, int offset)
{
    if(node == NULL)
    {
        return;
    }

    offset += OFFSET_INCREMENT;

    print_tree_util_(node->right, offset);

    printf("\n");
    for (int i = OFFSET_INCREMENT; i< offset; i++)
    {
        printf("  ");
    }

    if(is_leaf(node))
    {
        printf("'%c' (f:%llu)", node->c, (unsigned long long)node->freq);
    }
    else if (node->c == ' ')
    {
        printf("' ' (f:%llu)\n", (unsigned long long)node->freq);
    }
    else
    {
        printf(" * (f:%llu)\n", (unsigned long long)node->freq);
    }

    print_tree_util_(node->left, offset);
}
