# Compactador de arquivos com codificação de Huffman

Compactador e descompactador de arquivos em C que usa a **codificação de Huffman**. O programa foi feito para a atividade da disciplina *T198/50 – Construção e Análise de Algoritmos* (Unifor), e o enunciado completo está em `reference_material.pdf`.

A codificação de Huffman é um algoritmo guloso de compressão sem perdas: caracteres mais frequentes recebem códigos binários curtos, e caracteres raros recebem códigos longos. Nenhum código é prefixo de outro, então a sequência de bits pode ser decodificada sem ambiguidade.

O código partiu de uma árvore de Huffman fornecida como base (`src/huffman.c`/`.h`). As estruturas abaixo foram implementadas sem bibliotecas prontas:

| Estrutura | Arquivo | Responsabilidade |
|---|---|---|
| Fila de prioridade (heap mínimo) | `src/heap.c` | Fornecer, a cada passo, os dois nós de menor frequência |
| Árvore de Huffman | `src/huffman.c` | Construção gulosa, serialização em pré-ordem e reconstrução recursiva |
| Tabela de códigos | `src/codes.c` | Associar cada caractere ao seu código binário |
| Empacotamento de bits | `src/bitio.c` | Gravar e ler os bits do código, 8 por byte |

## Requisitos

- `gcc`
- `make`

No Windows, use MinGW ou WSL. Com MinGW, o executável gerado se chama `huffman.exe`.

## Como rodar

Todos os comandos são executados na raiz do repositório (a pasta que contém o `Makefile`):

```sh
make                    # compila e gera o executável ./huffman
```

### Compactar e descompactar

```sh
./huffman -c <arquivo_original>   <arquivo_compactado>
./huffman -d <arquivo_compactado> <arquivo_restaurado>
```

Exemplo com o livro de teste do repositório:

```sh
./huffman -c file/book.txt book.huff
./huffman -d book.huff book_restaurado.txt

ls -l file/book.txt book.huff               # 768.771 -> 438.627 bytes (~57%)
```

### Verificar se o arquivo restaurado é idêntico ao original

```sh
cmp file/book.txt book_restaurado.txt && echo IDENTICOS
sha256sum file/book.txt book_restaurado.txt       # os dois hashes devem ser iguais
```

- **`cmp`** compara os dois arquivos byte a byte. Se forem idênticos, não imprime nada e termina com sucesso, e por isso o `echo IDENTICOS` roda. Se forem diferentes, mostra o primeiro byte e a linha onde diferem.
- **`sha256sum`** calcula uma "impressão digital" (hash) de cada arquivo. Hashes iguais significam arquivos idênticos.

### Testes automáticos

Qualquer uma das duas formas funciona:

```sh
make test               # compila (se preciso) e roda os testes
sh tests/run_tests.sh   # roda o script diretamente (o ./huffman já precisa estar compilado)
```

O script `tests/run_tests.sh` faz três tipos de teste:

- **Ida e volta:** compacta, descompacta e compara com `cmp`. Os arquivos testados são o `book.txt`, um arquivo vazio, um único caractere repetido, arquivos com `\n`, `0` e `1`, os 256 bytes possíveis e arquivos grandes, de 3 a 7,7 MB.
- **Arquivos de outros programas:** descompacta arquivos montados à mão no formato especificado.
- **Arquivos inválidos:** confere que arquivos corrompidos geram erro.

### Limpar

```sh
make clean              # remove bin/*.o, o executável e tests/out/
```

## Formato do arquivo compactado

| Parte | Conteúdo |
|---|---|
| Linha 1 | Quantidade de caracteres do arquivo original, em decimal, seguida de `\n` |
| Linha 2 | Árvore em pré-ordem, seguida de `\n`. Cada nó interno vira o caractere `0`; cada folha vira o caractere `1` seguido do caractere que ela armazena |
| Linha 3 em diante | Texto codificado, com os bits empacotados em bytes a partir do bit mais significativo; o último byte é completado com zeros |

Exemplo (`abracadabra`, visto com `od -c`):

```
1 1 \n   0 1 a 0 1 b 0 1 r 0 1 c 1 d \n   Y 317 X
linha 1  árvore                           23 bits em 3 bytes
```

Detalhes da implementação:

- **Leitura da árvore:** é feita recursivamente, byte a byte (`fgetc`). Não dá para usar `fgets`, porque o caractere de uma folha pode ser `\n`, `0` ou `1`.
- **Fim da decodificação:** a quantidade da linha 1 diz quando parar, então os bits de preenchimento do último byte são ignorados.
- **Arquivo vazio:** vira `0\n\n`.
- **Um único caractere distinto:** a árvore é uma só folha, e o caractere é repetido a quantidade de vezes indicada na linha 1.
- **Arquivos de qualquer tipo:** os arquivos são lidos em modo binário, então qualquer arquivo é restaurado byte a byte.

## Uso de IA

Este trabalho foi feito com auxílio do Claude Code. Os prompts e as respostas estão registrados em `PROMPTS_IA.md`, que deve ser convertido para PDF na entrega.

## Estrutura do diretório

```
huffman/
├── README.md                 # este arquivo
├── PROMPTS_IA.md             # registro dos prompts e respostas da IA
├── reference_material.pdf    # enunciado da atividade
├── Makefile                  # make | make test | make clean
├── .gitignore                # arquivos que o git não versiona
├── huffman                   # executável (gerado pelo make)
├── bin/                      # arquivos objeto .o (gerados pelo make)
├── file/
│   └── book.txt              # arquivo de texto usado nos testes
├── src/
│   ├── main.c                # interface -c/-d, compactação e descompactação
│   ├── huffman.c/.h          # árvore de Huffman: Node, construção, (de)serialização
│   ├── heap.c/.h             # fila de prioridade (heap mínimo)
│   ├── codes.c/.h            # tabela de códigos
│   ├── bitio.c/.h            # empacotamento de bits em bytes
│   └── hashmap.c/.h          # biblioteca da base (não utilizada)
└── tests/
    └── run_tests.sh          # testes automáticos (make test)
```
