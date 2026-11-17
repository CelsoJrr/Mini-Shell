/*
 * parser.c - Separação de comandos em palavras (responsabilidade da Pessoa B)
 *
 * Os argumentos usam a memória da linha original, sem alocação dinâmica.
 * Somente espaço e tabulação são separadores; aspas e operadores não têm
 * tratamento especial nesta etapa do projeto.
 */

#include "parser.h"

#include <errno.h>  /* errno, EINTR, EINVAL */
#include <stddef.h> /* NULL */
#include <unistd.h> /* write, STDERR_FILENO */

/* ------------------------------------------------------------------------- */
/* Funções auxiliares                                                        */
/* ------------------------------------------------------------------------- */

/* Apaga inclusive argumentos de uma chamada anterior, evitando execução
 * acidental de um comando parcial se o limite de palavras for ultrapassado. */
static void limpar_argumentos(char *argv[])
{
    for (int i = 0; i <= MAX_ARGS; i++)
        argv[i] = NULL;
}

static void avisar_argumentos_demais(void)
{
    const char mensagem[] = "mini-shell: argumentos demais (máx. 64)\n";
    size_t enviados = 0;

    while (enviados < sizeof(mensagem) - 1)
    {
        ssize_t n = write(STDERR_FILENO, mensagem + enviados,
                          sizeof(mensagem) - 1 - enviados);
        if (n < 0 && errno == EINTR)
            continue;
        if (n <= 0)
            break; /* Se o stderr falhar, não há outro lugar para avisar. */
        enviados += (size_t)n;
    }
}

/* ------------------------------------------------------------------------- */
/* Função pública (parâmetros e retornos documentados em parser.h)            */
/* ------------------------------------------------------------------------- */

int parsear_linha(char *linha, char *argv[])
{
    int argc = 0;

    if (argv == NULL)
    {
        errno = EINVAL;
        return -1;
    }

    limpar_argumentos(argv);
    if (linha == NULL)
    {
        errno = EINVAL;
        return -1;
    }

    while (*linha != '\0')
    {
        /* Converte todos os separadores, inclusive os das extremidades. */
        while (*linha == ' ' || *linha == '\t')
            *linha++ = '\0';

        if (*linha == '\0')
            break;

        if (argc == MAX_ARGS)
        {
            limpar_argumentos(argv);
            avisar_argumentos_demais();
            return -1;
        }

        argv[argc++] = linha;
        while (*linha != '\0' && *linha != ' ' && *linha != '\t')
            linha++;
    }

    argv[argc] = NULL;
    return argc;
}
