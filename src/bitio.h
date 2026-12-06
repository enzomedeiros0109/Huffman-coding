#ifndef BITIO_H
#define BITIO_H

#include <stdio.h>

/*
 * Escrita e leitura de bits empacotados em bytes, comecando pelo bit MAIS
 * significativo de cada byte. Ao final da escrita, o ultimo byte incompleto
 * e completado com zeros.
 */

typedef struct
{
    FILE *file;
    unsigned char buffer;   /* bits acumulados ainda nao gravados */
    int count;              /* quantos bits ha no buffer (0..7)    */
} BitWriter;

typedef struct
{
    FILE *file;
    int byte;               /* byte atual lido do arquivo                */
    int remaining;          /* bits desse byte que ainda nao foram lidos */
} BitReader;

void bit_writer_init(BitWriter *writer, FILE *file);
void write_bit(BitWriter *writer, int bit);
void flush_bits(BitWriter *writer);        /* completa com zeros e grava */

void bit_reader_init(BitReader *reader, FILE *file);
int  read_bit(BitReader *reader);          /* 0, 1 ou -1 (fim do arquivo) */

#endif
