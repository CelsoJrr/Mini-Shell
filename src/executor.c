/*
 * executor.c - Execução de comandos externos (responsabilidade da Pessoa C)
 *
 * Segue o mesmo esquema do "interpretador de comandos simplificado" da
 * Figura 1.19 do Tanenbaum (Sistemas Operacionais Modernos, seção 1.6.1):
 *
 *     PAI (mini-shell)                         FILHO
 *     ----------------                         -----
 *     pid = fork()  ------------------------>  nasce como cópia do pai
 *     waitpid(pid, &status, 0)                 volta Ctrl+C ao padrão (SIG_DFL)
 *                                              execvp(argv[0], argv)
 *       (fica bloqueado esperando)               -> sucesso: vira o programa
 *                                                   (ls, cat, echo...) e o
 *                                                   execvp NUNCA retorna
 *                                                -> falha: execvp retorna,
 *                                                   mostramos o erro e
 *                                                   saímos com _exit(127)
 *     <------------------ o filho termina ----
 *     analisa o status (WIFEXITED / WIFSIGNALED)
 *     volta para o loop principal (novo prompt)
 *
 * Toda a saída é feita com write() (sem printf). Isso também evita um
 * problema clássico: se usássemos printf, dados ainda no buffer do pai
 * seriam duplicados no filho pelo fork() e poderiam ser impressos duas vezes.
 */

/* Pede ao compilador as declarações POSIX (fork, execvp, waitpid...)
 * mesmo se o Makefile usar -std=c99 / -std=c11. Precisa vir antes dos #include. */
#define _POSIX_C_SOURCE 200809L

#include "executor.h"

#include <errno.h>     /* errno, ENOENT, EACCES, EINTR                       */
#include <signal.h>    /* signal, SIGINT, SIG_DFL                            */
#include <stdio.h>     /* perror                                             */
#include <string.h>    /* strlen, strerror                                   */
#include <sys/types.h> /* pid_t                                              */
#include <sys/wait.h>  /* waitpid, WIFEXITED, WEXITSTATUS, WIFSIGNALED, ...  */
#include <unistd.h>    /* fork, execvp, write, _exit, STDERR_FILENO          */

#define TAM_NUMERO 12 /* cabe qualquer int em decimal + '\0' */

/* ------------------------------------------------------------------------- */
/* Funções auxiliares de saída (só write(), nada de printf)                   */
/* ------------------------------------------------------------------------- */

/* Escreve uma string na saída de erro padrão (descritor 2) usando write(). */
static void escrever_erro(const char *msg)
{
    ssize_t r = write(STDERR_FILENO, msg, strlen(msg));
    (void)r; /* se nem o stderr funciona, não há onde avisar o erro */
}

/*
 * Converte um inteiro não negativo em texto decimal, sem usar sprintf.
 * Preenche 'buf' de trás para frente e devolve o ponteiro para o 1º dígito.
 * Ex.: 127 -> "127"
 */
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

/* ------------------------------------------------------------------------- */
/* Código do processo FILHO                                                   */
/* ------------------------------------------------------------------------- */

/*
 * Executada só no processo filho, logo após o fork().
 * Esta função NUNCA retorna: ou o execvp substitui o processo pelo comando,
 * ou o filho termina com _exit() informando o erro.
 */
static void executar_no_filho(char *argv[])
{
    /* O shell (pai) ignora Ctrl+C (SIGINT) para não ser encerrado junto com
     * o comando. Um sinal IGNORADO continua ignorado mesmo depois do execvp,
     * então o filho precisa voltar ao comportamento padrão; senão Ctrl+C não
     * conseguiria interromper comandos como "sleep 10". */
    signal(SIGINT, SIG_DFL);

    /* execvp procura argv[0] nos diretórios da variável PATH (por isso
     * "ls" funciona sem digitar "/bin/ls") e repassa argv ao novo programa. */
    execvp(argv[0], argv);

    /* Se chegou aqui, o execvp FALHOU. errno indica o motivo.
     *
     * Nos três casos abaixo o filho termina com _exit() (e não exit())
     * porque ele é uma cópia do pai: exit() rodaria rotinas de encerramento
     * e esvaziaria buffers de stdio que pertencem ao shell. */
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

/*
 * Bloqueia o shell até o filho 'pid' terminar e traduz o status de término.
 * 'nome' é só para as mensagens (ex.: "ls").
 */
static int aguardar_filho(pid_t pid, const char *nome)
{
    int status;
    char num[TAM_NUMERO];

    /* waitpid(pid, ...) espera exatamente o filho que acabamos de criar
     * (wait() esperaria qualquer filho). Se a espera for interrompida por
     * um sinal (EINTR), o filho ainda está rodando: basta esperar de novo. */
    while (waitpid(pid, &status, 0) < 0)
    {
        if (errno == EINTR)
            continue;
        perror("mini-shell: waitpid");
        return EXEC_ERRO_INTERNO;
    }

    /* Caso 1: o filho terminou normalmente, chamando exit(codigo). */
    if (WIFEXITED(status))
    {
        int codigo = WEXITSTATUS(status);

        /* Informa falhas. 126/127 são ignorados aqui porque o próprio filho
         * já explicou o problema (comando não encontrado / sem permissão). */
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

    /* fork() cria um novo processo, cópia do atual. Ele "retorna duas vezes":
     *   < 0  -> erro, nenhum filho foi criado (ex.: limite de processos)
     *   == 0 -> estamos no FILHO
     *   > 0  -> estamos no PAI, e o valor é o PID do filho */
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
