/*
 * Compactador/descompactador de arquivos usando codificacao de Huffman.
 *
 * Uso:
 *   ./huffman -c <arquivo_original>   <arquivo_compactado>
 *   ./huffman -d <arquivo_compactado> <arquivo_restaurado>
 *
 * Formato do arquivo compactado:
 *   linha 1: quantidade de caracteres do original, em decimal, + '\n'
 *   linha 2: arvore em pre-ordem ('0' = no interno, '1'+caractere = folha) + '\n'
 *   resto  : texto codificado, bits empacotados em bytes (bit mais
 *            significativo primeiro), ultimo byte completado com zeros.
 *
 * Os arquivos sao abertos em modo binario ("rb"/"wb"): cada byte e um
 * caractere, e no Windows nao ha conversao de '\n' para "\r\n".
 */
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bitio.h"
#include "codes.h"
#include "huffman.h"

static int compress_file(const char *input_path, const char *output_path)
{
    FILE *input = fopen(input_path, "rb");
    if(input == NULL)
    {
        perror(input_path);
        return 0;
    }

    /* 1a passada: conta a frequencia de cada caractere. O(n). */
    uint64_t freq[NUM_SYMBOLS] = {0};
    uint64_t total = 0;
    int c;
    while((c = fgetc(input)) != EOF)
    {
        freq[c]++;
        total++;
    }

    FILE *output = fopen(output_path, "wb");
    if(output == NULL)
    {
        perror(output_path);
        fclose(input);
        return 0;
    }

    /* Linha 1: quantidade de caracteres do arquivo original. */
    fprintf(output, "%" PRIu64 "\n", total);

    /* Arquivo vazio: arvore vazia (segunda linha so com '\n') e sem dados. */
    if(total == 0)
    {
        fputc('\n', output);
        fclose(input);
        return fclose(output) == 0;
    }

    /* Arvore de Huffman (montada com o heap minimo) e tabela de codigos. */
    Node *root = build_huffman_tree(freq);
    CodeTable table;
    build_code_table(root, &table);

    /* Linha 2: arvore serializada em pre-ordem. */
    serialize_huffman_tree(root, output);
    fputc('\n', output);

    /* 2a passada: troca cada caractere pelo seu codigo, empacotando os bits. */
    rewind(input);
    BitWriter writer;
    bit_writer_init(&writer, output);
    while((c = fgetc(input)) != EOF)
    {
        Code *code = &table.codes[c];
        for(int i = 0; i < code->length; i++)
        {
            write_bit(&writer, code->bits[i]);
        }
    }
    flush_bits(&writer);

    int ok = !ferror(input) && !ferror(output);
    free_tree(root);
    fclose(input);
    if(fclose(output) != 0)
    {
        ok = 0;
    }
    if(!ok)
    {
        fprintf(stderr, "Erro de leitura/escrita ao compactar.\n");
    }
    return ok;
}

/* Le a primeira linha: digitos decimais seguidos de '\n'.
 * Um '\r' antes do '\n' e tolerado (arquivo gerado no Windows). */
static int read_count(FILE *file, uint64_t *count)
{
    uint64_t value = 0;
    int digits = 0;
    int c;

    while((c = fgetc(file)) != EOF && c >= '0' && c <= '9')
    {
        unsigned digit = (unsigned)(c - '0');
        if(value > (UINT64_MAX - digit) / 10)
        {
            return 0;                   /* numero grande demais */
        }
        value = value * 10 + digit;
        digits++;
    }

    if(c == '\r')
    {
        c = fgetc(file);
    }
    if(digits == 0 || c != '\n')
    {
        return 0;
    }

    *count = value;
    return 1;
}

static int decompress_file(const char *input_path, const char *output_path)
{
    FILE *input = fopen(input_path, "rb");
    if(input == NULL)
    {
        perror(input_path);
        return 0;
    }

    /* Linha 1: quantos caracteres devem ser restaurados. */
    uint64_t count;
    if(!read_count(input, &count))
    {
        fprintf(stderr, "Erro: %s: primeira linha invalida.\n", input_path);
        fclose(input);
        return 0;
    }

    FILE *output = fopen(output_path, "wb");
    if(output == NULL)
    {
        perror(output_path);
        fclose(input);
        return 0;
    }

    /* Original vazio: nada mais a ler, o restaurado fica vazio. */
    if(count == 0)
    {
        fclose(input);
        return fclose(output) == 0;
    }

    /* Linha 2: reconstroi a arvore recursivamente, byte a byte. */
    Node *root = deserialize_huffman_tree(input);
    if(root == NULL)
    {
        fprintf(stderr, "Erro: %s: arvore invalida.\n", input_path);
        fclose(input);
        fclose(output);
        return 0;
    }

    /* A arvore e seguida de '\n' (o '\r' de um "\r\n" e tolerado). */
    int c = fgetc(input);
    if(c == '\r')
    {
        c = fgetc(input);
    }
    if(c != '\n')
    {
        fprintf(stderr, "Erro: %s: falta '\\n' apos a arvore.\n", input_path);
        free_tree(root);
        fclose(input);
        fclose(output);
        return 0;
    }

    int ok = 1;
    if(is_leaf(root))
    {
        /* Um unico caractere distinto: a arvore diz qual e o caractere e a
         * linha 1 diz quantas vezes ele aparece. Os bits seguintes (um por
         * caractere, ou nenhum) nao carregam informacao e sao ignorados. */
        for(uint64_t i = 0; i < count; i++)
        {
            fputc(root->c, output);
        }
    }
    else
    {
        /* Cada bit escolhe um filho (0 = esquerda, 1 = direita). Ao chegar
         * numa folha, escreve o caractere e volta para a raiz. Como o codigo
         * e livre de prefixo, a primeira folha alcancada e a correta.
         * O laco para depois de 'count' caracteres, ignorando os bits de
         * preenchimento do ultimo byte. */
        BitReader reader;
        bit_reader_init(&reader, input);
        Node *current = root;
        uint64_t written = 0;

        while(written < count)
        {
            int bit = read_bit(&reader);
            if(bit < 0)
            {
                fprintf(stderr, "Erro: %s: dados terminaram antes do esperado "
                        "(%" PRIu64 " de %" PRIu64 " caracteres).\n",
                        input_path, written, count);
                ok = 0;
                break;
            }

            current = bit ? current->right : current->left;

            if(is_leaf(current))
            {
                fputc(current->c, output);
                written++;
                current = root;
            }
        }
    }

    if(ferror(input) || ferror(output))
    {
        ok = 0;
    }
    free_tree(root);
    fclose(input);
    if(fclose(output) != 0)
    {
        ok = 0;
    }
    return ok;
}

static void usage(const char *program)
{
    fprintf(stderr,
            "Uso:\n"
            "  %s -c <arquivo_original> <arquivo_compactado>\n"
            "  %s -d <arquivo_compactado> <arquivo_restaurado>\n",
            program, program);
}

int main(int argc, char *argv[])
{
    if(argc != 4)
    {
        usage(argv[0]);
        return EXIT_FAILURE;
    }

    int ok;
    if(strcmp(argv[1], "-c") == 0)
    {
        ok = compress_file(argv[2], argv[3]);
    }
    else if(strcmp(argv[1], "-d") == 0)
    {
        ok = decompress_file(argv[2], argv[3]);
    }
    else
    {
        usage(argv[0]);
        return EXIT_FAILURE;
    }

    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
