/*
 * main.c - Loop principal do mini shell (responsabilidade da Pessoa A)
 *
 * Ciclo do shell:  prompt -> ler linha -> tratar "exit" -> (parser/executor)
 *
 * Por enquanto, leitura e execução ainda não existem (são das pessoas B e C).
 * Aqui há versões provisórias mínimas só para o loop poder ser testado.
 */

#include <string.h>   /* strcmp, strlen */
#include <unistd.h>   /* read, write, STDIN_FILENO, STDOUT_FILENO */

#define TAM_BUFFER 1024          /* tamanho máximo de uma linha digitada */
#define PROMPT "> "

/* Escreve uma string na saída padrão usando write() (sem printf). */
static void escrever(const char *msg)
{
    write(STDOUT_FILENO, msg, strlen(msg));
}

/*
 * Lê uma linha da entrada padrão usando read().
 * Retorna: número de bytes lidos (> 0), 0 em EOF (Ctrl+D), -1 em erro.
 * Remove o '\n' final e deixa o texto terminado em '\0'.
 * PROVISÓRIO: a Pessoa B vai substituir por input.c.
 */
static ssize_t ler_linha(char *buf, size_t tam)
{
    ssize_t n = read(STDIN_FILENO, buf, tam - 1);  /* -1 reserva espaço p/ '\0' */

    if (n <= 0)
        return n;                                   /* EOF ou erro */

    if (buf[n - 1] == '\n')
        n--;                                        /* tira o '\n' */
    buf[n] = '\0';
    return n;
}

int main(void)
{
    char linha[TAM_BUFFER];

    while (1) {
        escrever(PROMPT);                           /* 1. mostra o prompt */

        ssize_t n = ler_linha(linha, sizeof(linha)); /* 2. lê o comando */

        if (n == 0) {                               /* EOF (Ctrl+D) */
            escrever("\n");
            break;
        }
        if (n < 0) {                                /* erro de leitura */
            escrever("mini-shell: erro ao ler a entrada\n");
            break;
        }

        if (linha[0] == '\0')                       /* linha vazia: só repete */
            continue;

        if (strcmp(linha, "exit") == 0)             /* 3. built-in: sai do loop */
            break;

        /* 4. Aqui entrarão o parser (B) e o executor (C). */
        escrever("(execução ainda não implementada)\n");
    }

    return 0;
}
