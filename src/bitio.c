#include "bitio.h"

void bit_writer_init(BitWriter *writer, FILE *file)
{
    writer->file = file;
    writer->buffer = 0;
    writer->count = 0;
}

/* Desloca o buffer uma posicao para a esquerda e coloca o novo bit na
 * posicao menos significativa. Apos 8 bits, o primeiro bit escrito esta no
 * bit mais significativo e o byte e gravado.
 * Exemplo: bits 1,0,1 -> buffer = 00000101; no flush -> 10100000. */
void write_bit(BitWriter *writer, int bit)
{
    writer->buffer = (unsigned char)((writer->buffer << 1) | (bit & 1));
    writer->count++;

    if(writer->count == 8)
    {
        fputc(writer->buffer, writer->file);
        writer->buffer = 0;
        writer->count = 0;
    }
}

/* Se sobraram de 1 a 7 bits, eles sao deslocados para o topo do byte; as
 * posicoes restantes ficam com 0 (preenchimento) e o byte e gravado. */
void flush_bits(BitWriter *writer)
{
    if(writer->count > 0)
    {
        writer->buffer = (unsigned char)(writer->buffer << (8 - writer->count));
        fputc(writer->buffer, writer->file);
        writer->buffer = 0;
        writer->count = 0;
    }
}

void bit_reader_init(BitReader *reader, FILE *file)
{
    reader->file = file;
    reader->byte = 0;
    reader->remaining = 0;
}

/* Le um novo byte quando o atual acaba e devolve seus bits do mais
 * significativo (bit 7) para o menos significativo (bit 0). */
int read_bit(BitReader *reader)
{
    if(reader->remaining == 0)
    {
        reader->byte = fgetc(reader->file);
        if(reader->byte == EOF)
        {
            return -1;
        }
        reader->remaining = 8;
    }

    reader->remaining--;
    return (reader->byte >> reader->remaining) & 1;
}
