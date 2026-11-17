#define _POSIX_C_SOURCE 200809L

#include <errno.h>  /* errno (usado pelo perror)                  */
#include <signal.h> /* signal, SIGINT, SIG_IGN                    */
#include <stdio.h>  /* perror                                     */
#include <string.h> /* strlen, strcmp                             */
#include <unistd.h> /* write, STDOUT_FILENO                       */

#include "executor.h"
#include "input.h"
#include "parser.h"

#define PROMPT "mini-shell> "

/* Escreve uma string na saída padrão usando write() (sem printf). */
static void escrever(const char *msg)
{
    ssize_t r = write(STDOUT_FILENO, msg, strlen(msg));
    (void)r; /* se o stdout falhou, não há onde avisar */
}

int main(void)
{
    char linha[TAM_LINHA];       /* linha digitada (o parser altera no lugar) */
    char *argv[MAX_ARGS + 1];    /* palavras do comando, terminado em NULL    */

    signal(SIGINT, SIG_IGN);

    while (1)
    {
        escrever(PROMPT);

        /* 1) Lê uma linha inteira da entrada padrão. */
        ssize_t n = ler_linha(linha, sizeof(linha));
        if (n == LER_EOF) 
        {
            escrever("\n");
            break;
        }
        if (n == LER_ERRO) 
        {
            perror("mini-shell: read");
            break;
        }

        /* 2) Quebra a linha em argv[]. 0 = linha vazia, -1 = erro (a
         *    mensagem já foi mostrada). Nos dois casos, nenhum processo
         *    é criado: só volta ao prompt. */
        int argc = parsear_linha(linha, argv);
        if (argc <= 0)
            continue;

        /* 3) Comando interno: roda no pai, antes de qualquer fork(). A
         *    comparação é feita em argv[0], então "   exit  " também sai. */
        if (strcmp(argv[0], "exit") == 0)
            break;

        /* 4) Comando externo: fork + execvp + wait (executor.c). O
         *    código de saída não é usado por enquanto (o executor já
         *    mostra as mensagens de erro). */
        executar_comando(argv);
    }

    return 0;
}
