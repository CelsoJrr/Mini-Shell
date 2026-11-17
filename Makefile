# Makefile do mini-shell
#
#   make         compila o shell (gera ./mini-shell)
#   make run     compila e executa o shell
#   make teste   compila e roda os testes do executor
#   make teste_parser   compila e roda os testes de leitura e parser
#   make clean   apaga os binários e os arquivos .o
#
# Para adicionar um módulo novo (ex.: parser.c), inclua-o em SRCS e
# declare de quais .h ele depende em "Dependências de cabeçalhos".

CC       = gcc
CFLAGS   = -std=c11 -Wall -Wextra -g
# _POSIX_C_SOURCE libera as funções POSIX (fork, execvp, waitpid...) com -std=c11.
CPPFLAGS = -D_POSIX_C_SOURCE=200809L -Isrc

ALVO  = mini-shell
SRCS  = src/main.c src/input.c src/parser.c src/executor.c
OBJS  = $(SRCS:.c=.o)
TESTE = teste_executor
TESTE_PARSER = tests/teste_parser

.PHONY: all run teste teste_parser clean

all: $(ALVO)

# Liga todos os .o em um único executável.
$(ALVO): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

# Compila cada .c no seu .o correspondente.
src/%.o: src/%.c
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

# Dependências de cabeçalhos: se o .h mudar, o .o é recompilado.
src/main.o:     src/input.h src/parser.h src/executor.h
src/input.o:    src/input.h
src/parser.o:   src/parser.h
src/executor.o: src/executor.h

run: $(ALVO)
	./$(ALVO)

# Testes do executor: não dependem do parser nem do main.c.
$(TESTE): tests/teste_executor.c src/executor.o src/executor.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ tests/teste_executor.c src/executor.o

teste: $(TESTE)
	./$(TESTE)

# Testes da Parte B: não dependem do executor nem do main.c.
$(TESTE_PARSER): tests/teste_parser.c src/input.o src/parser.o src/input.h src/parser.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ tests/teste_parser.c src/input.o src/parser.o

teste_parser: $(TESTE_PARSER)
	./$(TESTE_PARSER)

clean:
	rm -f $(OBJS) $(ALVO) $(TESTE) $(TESTE_PARSER)
