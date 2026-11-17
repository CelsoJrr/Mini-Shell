/*
 * input.c - Leitura de uma linha com read() (responsabilidade da Pessoa B)
 *
 * Lê um byte por vez para não consumir a próxima linha nem a entrada que
 * um comando filho poderá usar. Não mantém buffer interno entre chamadas.
 */

#include "input.h"

#include <errno.h>  /* errno, EINTR, EINVAL */
#include <stddef.h> /* NULL */
#include <unistd.h> /* read, write, STDIN_FILENO, STDERR_FILENO */

/* ------------------------------------------------------------------------- */
/* Função auxiliar de saída (somente write)                                   */
/* ------------------------------------------------------------------------- */

static void avisar_linha_longa(void)
{
    const char mensagem[] = "mini-shell: linha muito longa\n";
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
/* Função pública (parâmetros e retornos documentados em input.h)             */
/* ------------------------------------------------------------------------- */

ssize_t ler_linha(char *buf, size_t tam)
{
    size_t usados = 0;
    int longa = 0;

    if (buf == NULL || tam == 0)
    {
        errno = EINVAL;
        return LER_ERRO;
    }

    buf[0] = '\0';

    for (;;)
    {
        char caractere;
        ssize_t n = read(STDIN_FILENO, &caractere, 1);

        if (n < 0)
        {
            if (errno == EINTR)
                continue; /* O sinal não significa que a entrada acabou. */
            buf[0] = '\0';
            return LER_ERRO;
        }

        if (n == 0)
        {
            if (usados == 0 && !longa)
                return LER_EOF;
            break; /* Entrega também a última linha sem '\n'. */
        }

        if (caractere == '\n')
            break;

        if (usados < tam - 1)
        {
            buf[usados++] = caractere;
            buf[usados] = '\0';
        }
        else
        {
            /* Continua lendo sem escrever: a próxima chamada deve começar
             * na próxima linha, nunca no restante de um comando truncado. */
            longa = 1;
        }
    }

    if (longa)
    {
        buf[0] = '\0';
        avisar_linha_longa();
        return 0;
    }

    return (ssize_t)usados;
}
