# Compilador e flags
CC = gcc
CFLAGS = -Wall -Wextra -O2 -I$(SRC_DIR)

# Diretórios
SRC_DIR = src
BIN_DIR = bin

# Nome do executável final (na raiz, para rodar como ./huffman)
TARGET = huffman

# Lista de arquivos fonte e objetos
SRC = $(wildcard $(SRC_DIR)/*.c)
OBJ = $(patsubst $(SRC_DIR)/%.c, $(BIN_DIR)/%.o, $(SRC))

# Regra padrão
all: $(TARGET)

# Regra para gerar o executável
$(TARGET): $(OBJ)
	@echo "🔧 Ligando objetos..."
	$(CC) $(CFLAGS) -o $@ $^

# Regra para compilar arquivos .c em .o
$(BIN_DIR)/%.o: $(SRC_DIR)/%.c | $(BIN_DIR)
	@echo "🧱 Compilando $<..."
	$(CC) $(CFLAGS) -c $< -o $@

# Cria o diretório bin/ se não existir
$(BIN_DIR):
	mkdir -p $(BIN_DIR)

# Testes automáticos
test: $(TARGET)
	sh tests/run_tests.sh

# Limpeza dos binários
clean:
	@echo "🧹 Limpando arquivos compilados..."
	rm -rf $(BIN_DIR)/*.o $(TARGET) tests/out

# Limpeza completa
fclean: clean
	rm -rf $(BIN_DIR)

# Reconstrói tudo do zero
re: fclean all

.PHONY: all test clean fclean re
