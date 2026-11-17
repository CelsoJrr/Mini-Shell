#define _POSIX_C_SOURCE 200809L

#include "executor.h"

#include <errno.h>     /* errno, ENOENT, EACCES, EINTR                       */
#include <signal.h>    /* signal, SIGINT, SIG_DFL                            */
#include <stdio.h>     /* perror                                             */
#include <string.h>    /* strlen, strerror                                   */
#include <sys/types.h> /* pid_t                                              */
#include <sys/wait.h>  /* wait, WIFEXITED, WEXITSTATUS, WIFSIGNALED, ...     */
#include <unistd.h>    /* fork, execvp, write, _exit, STDERR_FILENO          */

#define TAM_NUMERO 12 /* cabe qualquer int em decimal + '\0' */


/* Escreve uma string na saída de erro padrão (descritor 2) usando write(). */
static void escrever_erro(const char *msg)
{
    ssize_t r = write(STDERR_FILENO, msg, strlen(msg));
    (void)r; /* se nem o stderr funciona, não há onde avisar o erro */
}


static const char *inteiro_para_texto(int n, char buf[TAM_NUMERO])
{
    char *p = buf + TAM_NUMERO - 1;
    *p = '\0';

    if (n == 0)
        *--p = '0';

    while (n > 0)
    {
        *--p = (char)('0' + n % 10); /* último dígito */
        n /= 10;                     /* descarta o último dígito */
    }
    return p;
}


static void executar_no_filho(char *argv[])
{
    signal(SIGINT, SIG_DFL);
    execvp(argv[0], argv);
    int erro = errno;

    escrever_erro("mini-shell: ");

    if (erro == ENOENT)
    {
        /* O arquivo não existe em nenhum diretório do PATH. */
        escrever_erro("comando '");
        escrever_erro(argv[0]);
        escrever_erro("' não encontrado\n");
        _exit(EXEC_NAO_ENCONTRADO);
    }

    if (erro == EACCES)
    {
        /* Existe, mas não é executável (ex.: um diretório ou arquivo sem +x). */
        escrever_erro("permissão negada para executar '");
        escrever_erro(argv[0]);
        escrever_erro("'\n");
        _exit(EXEC_SEM_PERMISSAO);
    }

    /* Qualquer outro erro: usa a descrição padrão do sistema (strerror). */
    escrever_erro("não foi possível executar '");
    escrever_erro(argv[0]);
    escrever_erro("': ");
    escrever_erro(strerror(erro));
    escrever_erro("\n");
    _exit(EXEC_SEM_PERMISSAO); /* 126 = "não foi possível executar" */
}

/* ------------------------------------------------------------------------- */
/* Código do processo PAI                                                     */
/* ------------------------------------------------------------------------- */

static int aguardar_filho(pid_t pid, const char *nome)
{
    int status;
    char num[TAM_NUMERO];
    pid_t terminou;
    while ((terminou = wait(&status)) != pid)
    {
        if (terminou > 0)
            continue; /* outro filho terminou: não é o nosso, espera de novo */
        if (errno == EINTR)
            continue;
        perror("mini-shell: wait");
        return EXEC_ERRO_INTERNO;
    }

    /* Caso 1: o filho terminou normalmente, chamando exit(codigo). */
    if (WIFEXITED(status))
    {
        int codigo = WEXITSTATUS(status);
        if (codigo != 0 && codigo != EXEC_SEM_PERMISSAO && codigo != EXEC_NAO_ENCONTRADO)
        {
            escrever_erro("mini-shell: '");
            escrever_erro(nome);
            escrever_erro("' terminou com código de saída ");
            escrever_erro(inteiro_para_texto(codigo, num));
            escrever_erro("\n");
        }
        return codigo;
    }

    /* Caso 2: o filho foi morto por um sinal (ex.: kill, falha de segmentação). */
    if (WIFSIGNALED(status))
    {
        int sinal = WTERMSIG(status);

        escrever_erro("mini-shell: '");
        escrever_erro(nome);
        escrever_erro("' foi encerrado pelo sinal ");
        escrever_erro(inteiro_para_texto(sinal, num));
        escrever_erro("\n");
        return 128 + sinal; /* mesma convenção do bash */
    }

    return EXEC_ERRO_INTERNO; /* não deveria acontecer sem WUNTRACED */
}

/* ------------------------------------------------------------------------- */
/* Função pública (declarada em executor.h)                                   */
/* ------------------------------------------------------------------------- */

int executar_comando(char *argv[])
{
    /* Linha vazia ou só com espaços: nada a fazer (e nenhum processo criado). */
    if (argv == NULL || argv[0] == NULL)
        return 0;
    pid_t pid = fork();

    if (pid < 0)
    {
        perror("mini-shell: fork");
        return EXEC_ERRO_INTERNO;
    }

    if (pid == 0)
    {
        executar_no_filho(argv); /* nunca retorna */
    }

    return aguardar_filho(pid, argv[0]);
}
