/*
 * teste_executor.c - Testes automáticos do executor (Pessoa C)
 *
 * Não depende do parser: monta os vetores argv[] "na mão", exatamente no
 * formato que o parser vai produzir, e confere o código que
 * executar_comando() devolve.
 *
 * Compilar e rodar (Linux ou WSL), a partir da RAIZ do repositório:
 *
 *   gcc -Wall -Wextra -g -Isrc src/executor.c tests/teste_executor.c -o teste_executor
 *   ./teste_executor
 *
 * Ao final é mostrado o resumo; o programa sai com 0 se tudo passou.
 */

#define _POSIX_C_SOURCE 200809L

#include <signal.h>
#include <string.h>
#include <unistd.h>

#include "executor.h"

static int total = 0;
static int falhas = 0;

static void escrever(const char *msg)
{
    ssize_t r = write(STDOUT_FILENO, msg, strlen(msg));
    (void)r;
}

static void escrever_numero(int n)
{
    char buf[12];
    char *p = buf + sizeof(buf) - 1;
    int negativo = n < 0;

    *p = '\0';
    if (negativo)
        n = -n;
    do
    {
        *--p = (char)('0' + n % 10);
        n /= 10;
    } while (n > 0);
    if (negativo)
        *--p = '-';
    escrever(p);
}

/* Executa argv e compara o retorno com o esperado. */
static void testar(const char *descricao, char *argv[], int esperado)
{
    escrever("\n=== ");
    escrever(descricao);
    escrever(" ===\n");

    int obtido = executar_comando(argv);

    total++;
    if (obtido == esperado)
    {
        escrever("[OK] retorno = ");
        escrever_numero(obtido);
        escrever("\n");
    }
    else
    {
        falhas++;
        escrever("[FALHOU] esperado ");
        escrever_numero(esperado);
        escrever(", obtido ");
        escrever_numero(obtido);
        escrever("\n");
    }
}

int main(void)
{
    /* --- Os 3 comandos exigidos pelo enunciado, com argumentos --- */
    char *echo[] = {"echo", "Ola", "mundo", NULL};
    char *ls[] = {"ls", "-l", "src", NULL};
    char *cat[] = {"cat", "-n", "src/executor.h", NULL};

    /* --- Casos de erro --- */
    char *inexistente[] = {"comando_que_nao_existe", NULL};
    char *diretorio[] = {"/etc", NULL};                  /* existe, mas não é executável */
    char *falha[] = {"sh", "-c", "exit 3", NULL};        /* termina com código 3 */
    char *sinal[] = {"sh", "-c", "kill -TERM $$", NULL}; /* morre por SIGTERM (15) */
    char *vazio[] = {NULL};                              /* linha vazia */
    char *ctrl_c[] = {"sh", "-c", "kill -INT $$", NULL}; /* simula Ctrl+C (SIGINT = 2) */

    testar("echo Ola mundo", echo, 0);
    testar("ls -l src", ls, 0);
    testar("cat -n src/executor.h", cat, 0);
    testar("comando inexistente", inexistente, EXEC_NAO_ENCONTRADO);
    testar("diretorio como comando", diretorio, EXEC_SEM_PERMISSAO);
    testar("comando que falha (exit 3)", falha, 3);
    testar("comando morto por sinal", sinal, 128 + 15);
    testar("argv vazio (linha em branco)", vazio, 0);
    testar("argv NULL", NULL, 0);

    /* Simula o shell, que ignora Ctrl+C (ver main.c). O filho precisa voltar
     * a aceitar SIGINT: se não voltasse, o "kill -INT" seria ignorado e o
     * retorno seria 0 em vez de 128 + 2. Fica por último porque muda o
     * estado deste processo de teste. */
    signal(SIGINT, SIG_IGN);
    testar("Ctrl+C com o pai ignorando SIGINT", ctrl_c, 128 + 2);

    escrever("\n----------------------------------------\n");
    escrever_numero(total - falhas);
    escrever(" de ");
    escrever_numero(total);
    escrever(" testes passaram.\n");

    return falhas == 0 ? 0 : 1;
}
