#include <string.h>

#include "codes.h"

/* Busca em profundidade guardando em 'path' o caminho da raiz ate o no
 * atual. Ao chegar numa folha, esse caminho e o codigo do caractere.
 * Como so as folhas recebem codigo, nenhum codigo e prefixo de outro. */
static void walk(Node *node, unsigned char *path, int depth, CodeTable *table)
{
    if(is_leaf(node))
    {
        Code *code = &table->codes[node->c];
        memcpy(code->bits, path, (size_t)depth);
        code->length = depth;
        return;
    }

    path[depth] = 0;                        /* esquerda = bit 0 */
    walk(node->left, path, depth + 1, table);

    path[depth] = 1;                        /* direita  = bit 1 */
    walk(node->right, path, depth + 1, table);
}

void build_code_table(Node *root, CodeTable *table)
{
    memset(table, 0, sizeof(CodeTable));

    if(root == NULL)
    {
        return;
    }

    if(is_leaf(root))
    {
        /* Arvore com uma unica folha: o caminho ate ela tem tamanho 0, entao
         * atribuimos o codigo "0" (1 bit por ocorrencia do caractere). */
        table->codes[root->c].bits[0] = 0;
        table->codes[root->c].length = 1;
        return;
    }

    unsigned char path[MAX_CODE_LEN];
    walk(root, path, 0, table);
}
