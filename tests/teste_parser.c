/*
 * teste_parser.c - Testes da leitura e do parser (responsabilidade da Pessoa B)
 *
 * Não depende do main.c nem do executor. Os testes do parser usam arrays
 * modificáveis; os de leitura ligam um pipe à entrada padrão com dup2().
 * Cada chamada deve consumir somente uma linha, mesmo com dados já no pipe.
 *
 * Compilar e executar no Linux ou WSL: make teste_parser
 * Retorno: 0 se todos os testes passarem; 1 se houver alguma falha.
 */

#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <string.h>
#include <unistd.h>

#include "input.h"
#include "parser.h"

static int total = 0;
static int falhas = 0;

/* Repete escritas curtas ou interrompidas; também serve para montar os pipes. */
static int escrever_tudo(int fd, const char *texto, size_t tamanho)
{
    size_t enviados = 0;

    while (enviados < tamanho)
    {
        ssize_t n = write(fd, texto + enviados, tamanho - enviados);
        if (n < 0 && errno == EINTR)
            continue;
        if (n <= 0)
            return -1;
        enviados += (size_t)n;
    }
    return 0;
}

static void escrever(const char *texto)
{
    (void)escrever_tudo(STDOUT_FILENO, texto, strlen(texto));
}

static void escrever_numero(int numero)
{
    char buf[12];
    char *p = buf + sizeof(buf) - 1;

    *p = '\0';
    do
    {
        *--p = (char)('0' + numero % 10);
        numero /= 10;
    } while (numero > 0);
    escrever(p);
}

static void registrar(const char *descricao, int passou)
{
    total++;
    escrever("\n=== ");
    escrever(descricao);
    escrever(" ===\n");
    if (passou)
        escrever("[OK]\n");
    else
    {
        falhas++;
        escrever("[FALHOU]\n");
    }
}

/* Restaura inclusive o caso em que a entrada original estava fechada. */
static int restaurar_entrada(int salvo)
{
    if (salvo < 0)
        return close(STDIN_FILENO);

    int resultado = dup2(salvo, STDIN_FILENO);
    close(salvo);
    return resultado < 0 ? -1 : 0;
}

/* Os dados dos testes cabem no pipe; não é necessário criar um processo. */
static int preparar_entrada(const char *dados, int *salvo)
{
    int canal[2];

    *salvo = dup(STDIN_FILENO);
    if (*salvo < 0 && errno != EBADF)
        return -1;

    if (pipe(canal) < 0)
    {
        if (*salvo >= 0)
            close(*salvo);
        return -1;
    }

    int resultado = escrever_tudo(canal[1], dados, strlen(dados));
    close(canal[1]); /* Depois dos dados, a leitura encontra EOF. */
    if (resultado == 0 && canal[0] != STDIN_FILENO)
        resultado = dup2(canal[0], STDIN_FILENO) < 0 ? -1 : 0;
    if (canal[0] != STDIN_FILENO || resultado < 0)
        close(canal[0]);
    if (resultado < 0 && *salvo >= 0)
        close(*salvo);
    return resultado;
}

/* Captura somente diagnósticos pequenos para conferir o texto exigido. */
static int capturar_erros(int *leitura, int *salvo)
{
    int canal[2];

    *salvo = dup(STDERR_FILENO);
    if (*salvo < 0)
        return -1;
    if (pipe(canal) < 0)
    {
        close(*salvo);
        return -1;
    }
    if (dup2(canal[1], STDERR_FILENO) < 0)
    {
        close(canal[0]);
        close(canal[1]);
        close(*salvo);
        return -1;
    }
    close(canal[1]);
    *leitura = canal[0];
    return 0;
}

static int conferir_erros(int leitura, int salvo, const char *esperado)
{
    char mensagem[256];
    size_t usados = 0;
    int passou = dup2(salvo, STDERR_FILENO) >= 0;

    close(salvo); /* Fecha o escritor do pipe antes de procurar o EOF. */
    if (!passou)
    {
        close(leitura);
        return 0;
    }
    while (usados < sizeof(mensagem) - 1)
    {
        ssize_t n = read(leitura, mensagem + usados,
                         sizeof(mensagem) - 1 - usados);
        if (n < 0 && errno == EINTR)
            continue;
        if (n < 0)
            passou = 0;
        if (n <= 0)
            break;
        usados += (size_t)n;
    }
    close(leitura);
    mensagem[usados] = '\0';
    return passou && strcmp(mensagem, esperado) == 0;
}

/* Todo caso válido confere argc, conteúdo e o NULL exigido pelo execvp(). */
static void testar_parser(const char *descricao, char *linha,
                          const char *esperados[], int quantidade)
{
    char *argv[MAX_ARGS + 1];
    for (int i = 0; i <= MAX_ARGS; i++)
        argv[i] = linha;

    int obtido = parsear_linha(linha, argv);
    int passou = obtido == quantidade;
    if (passou)
    {
        passou = argv[obtido] == NULL;
        for (int i = 0; i < obtido; i++)
            if (argv[i] == NULL || strcmp(argv[i], esperados[i]) != 0)
                passou = 0;
    }
    registrar(descricao, passou);
}

static void testar_limite_argumentos(void)
{
    char linha[2 * (MAX_ARGS + 1)];
    const char *esperados[MAX_ARGS];
    char *argv[MAX_ARGS + 1];
    int leitura, salvo;

    for (int i = 0; i < MAX_ARGS; i++)
    {
        linha[2 * i] = 'x';
        linha[2 * i + 1] = ' ';
        esperados[i] = "x";
    }
    linha[2 * MAX_ARGS] = '\0';
    testar_parser("exatamente 64 argumentos", linha, esperados, MAX_ARGS);

    /* Reconstrói a linha: o teste anterior alterou seus separadores. */
    for (int i = 0; i <= MAX_ARGS; i++)
    {
        linha[2 * i] = 'x';
        linha[2 * i + 1] = i == MAX_ARGS ? '\0' : ' ';
        argv[i] = linha;
    }
    if (capturar_erros(&leitura, &salvo) < 0)
    {
        registrar("65 argumentos invalidam todo o vetor", 0);
        return;
    }
    int passou = parsear_linha(linha, argv) == -1;
    for (int i = 0; i <= MAX_ARGS; i++)
        if (argv[i] != NULL)
            passou = 0;
    int mensagem_correta = conferir_erros(leitura, salvo,
        "mini-shell: argumentos demais (máx. 64)\n");
    registrar("65 argumentos invalidam todo o vetor e emitem diagnóstico",
              passou && mensagem_correta);
}

struct leitura_esperada
{
    ssize_t retorno;
    const char *texto;
};

/* Sentinelas antes e depois do buffer detectam escritas fora do tamanho. */
static void testar_entrada(const char *descricao, const char *dados, size_t tam,
                           const struct leitura_esperada esperados[],
                           size_t quantidade, const char *diagnostico)
{
    char memoria[TAM_LINHA + 2];
    int salvo_entrada, leitura_erros, salvo_erros;

    if (preparar_entrada(dados, &salvo_entrada) < 0)
    {
        registrar(descricao, 0);
        return;
    }
    if (capturar_erros(&leitura_erros, &salvo_erros) < 0)
    {
        (void)restaurar_entrada(salvo_entrada);
        registrar(descricao, 0);
        return;
    }

    int passou = 1;
    for (size_t i = 0; i < quantidade; i++)
    {
        memset(memoria, 'Z', sizeof(memoria));
        ssize_t obtido = ler_linha(memoria + 1, tam);
        if (obtido != esperados[i].retorno || memoria[0] != 'Z' ||
            memoria[tam + 1] != 'Z')
            passou = 0;
        /* Limita a busca pelo terminador antes de comparar strings. */
        if (memchr(memoria + 1, '\0', tam) == NULL ||
            strcmp(memoria + 1, esperados[i].texto) != 0)
            passou = 0;
    }
    int mensagem_correta = conferir_erros(leitura_erros, salvo_erros, diagnostico);
    if (restaurar_entrada(salvo_entrada) < 0)
        passou = 0;
    registrar(descricao, passou && mensagem_correta);
}

static void testar_erros_entrada(void)
{
    char buf[] = "xyz";
    errno = 0;
    ssize_t obtido = ler_linha(NULL, sizeof(buf));
    registrar("buffer nulo retorna LER_ERRO/EINVAL",
              obtido == LER_ERRO && errno == EINVAL);

    errno = 0;
    obtido = ler_linha(buf, 0);
    registrar("tamanho zero retorna EINVAL sem tocar no buffer",
              obtido == LER_ERRO && errno == EINVAL && strcmp(buf, "xyz") == 0);

    int salvo = dup(STDIN_FILENO);
    if (salvo < 0 && errno != EBADF)
    {
        registrar("erro real de read retorna LER_ERRO/EBADF", 0);
        return;
    }
    close(STDIN_FILENO);
    errno = 0;
    obtido = ler_linha(buf, sizeof(buf));
    int passou = obtido == LER_ERRO && errno == EBADF && buf[0] == '\0';
    if (salvo >= 0 && restaurar_entrada(salvo) < 0)
        passou = 0;
    registrar("erro real de read retorna LER_ERRO/EBADF e esvazia o buffer",
              passou);
}

static void testar_leitura(void)
{
    const struct leitura_esperada eof[] = {{LER_EOF, ""}};
    const struct leitura_esperada simples[] = {{5, "ls -l"}, {LER_EOF, ""}};
    const struct leitura_esperada linhas[] = {
        {2, "ls"}, {0, ""}, {11, "cat\tarquivo"}, {3, "fim"}, {LER_EOF, ""}
    };
    const struct leitura_esperada sem_nova_linha[] = {
        {8, "echo fim"}, {LER_EOF, ""}
    };
    const struct leitura_esperada limite_curto[] = {{3, "abc"}, {LER_EOF, ""}};
    const struct leitura_esperada longa[] = {{0, ""}, {2, "ls"}, {LER_EOF, ""}};
    const struct leitura_esperada longa_eof[] = {{0, ""}, {LER_EOF, ""}};
    const struct leitura_esperada minimo[] = {
        {0, ""}, {0, ""}, {0, ""}, {LER_EOF, ""}
    };
    const char *aviso = "mini-shell: linha muito longa\n";

    testar_entrada("EOF sem caracteres", "", TAM_LINHA, eof, 1, "");
    testar_entrada("remove somente a nova linha final", "ls -l\n", TAM_LINHA,
                   simples, 2, "");
    testar_entrada("linhas consecutivas, linha vazia e EOF após texto",
                   "ls\n\ncat\tarquivo\nfim", TAM_LINHA, linhas, 5, "");
    testar_entrada("EOF depois de texto devolve o texto antes do EOF",
                   "echo fim", TAM_LINHA, sem_nova_linha, 2, "");
    testar_entrada("buffer de 4 bytes aceita 3 caracteres e nova linha",
                   "abc\n", 4, limite_curto, 2, "");
    testar_entrada("buffer cheio exatamente no EOF", "abc", 4,
                   limite_curto, 2, "");
    testar_entrada("descarta linha longa sem consumir a próxima",
                   "abcd\nls\n", 4, longa, 3, aviso);
    testar_entrada("descarta linha longa terminada em EOF", "abcd", 4,
                   longa_eof, 2, aviso);
    testar_entrada("buffer de um byte aceita linha vazia e rejeita texto",
                   "\nx\n\n", 1, minimo, 4, aviso);

    char dados[TAM_LINHA + 5];
    char texto[TAM_LINHA];
    memset(texto, 'x', TAM_LINHA - 1);
    texto[TAM_LINHA - 1] = '\0';
    memcpy(dados, texto, TAM_LINHA - 1);
    dados[TAM_LINHA - 1] = '\n';
    memcpy(dados + TAM_LINHA, "ls\n", 4);
    const struct leitura_esperada limite[] = {
        {TAM_LINHA - 1, texto}, {2, "ls"}, {LER_EOF, ""}
    };
    testar_entrada("TAM_LINHA aceita exatamente 1023 caracteres", dados,
                   TAM_LINHA, limite, 3, "");

    memset(dados, 'x', TAM_LINHA);
    dados[TAM_LINHA] = '\n';
    memcpy(dados + TAM_LINHA + 1, "ls\n", 4);
    testar_entrada("1024 caracteres são descartados e a próxima linha permanece",
                   dados, TAM_LINHA, longa, 3, aviso);
    testar_erros_entrada();
}

int main(void)
{
    char simples[] = "ls";
    char argumento[] = "ls -l";
    char varios[] = "echo Ola mundo";
    char inicio[] = "   cat Makefile";
    char final[] = "cat Makefile   ";
    char espacos[] = "cat    Makefile";
    char tabs[] = "\t ls\t\t-l\t ";
    char vazia[] = "";
    char brancos[] = "    ";
    char so_tabs[] = "\t \t";
    const char *ls[] = {"ls"};
    const char *ls_l[] = {"ls", "-l"};
    const char *echo[] = {"echo", "Ola", "mundo"};
    const char *cat[] = {"cat", "Makefile"};

    testar_parser("comando simples: ls", simples, ls, 1);
    testar_parser("comando com argumento: ls -l", argumento, ls_l, 2);
    testar_parser("vários argumentos: echo Ola mundo", varios, echo, 3);
    testar_parser("espaços no início", inicio, cat, 2);
    testar_parser("espaços no final", final, cat, 2);
    testar_parser("múltiplos espaços entre palavras", espacos, cat, 2);
    testar_parser("tabulações misturadas com espaços", tabs, ls_l, 2);
    testar_parser("linha vazia", vazia, NULL, 0);
    testar_parser("linha somente com espaços", brancos, NULL, 0);
    testar_parser("linha somente com espaços e tabs", so_tabs, NULL, 0);
    testar_limite_argumentos();

    char no_lugar[] = "ls\t-l";
    char *argv[MAX_ARGS + 1];
    int argc = parsear_linha(no_lugar, argv);
    registrar("ponteiros na linha original, separador zerado e argv[argc] NULL",
              argc == 2 && argv[0] == no_lugar && argv[1] == no_lugar + 3 &&
              no_lugar[2] == '\0' && argv[2] == NULL);

    errno = 0;
    argc = parsear_linha(NULL, argv);
    registrar("parser rejeita linha nula e invalida argv",
              argc == -1 && errno == EINVAL && argv[0] == NULL);
    errno = 0;
    argc = parsear_linha(simples, NULL);
    registrar("parser rejeita vetor nulo", argc == -1 && errno == EINVAL);

    testar_leitura();

    escrever("\n----------------------------------------\n");
    escrever_numero(total - falhas);
    escrever(" de ");
    escrever_numero(total);
    escrever(" testes passaram.\n");
    return falhas == 0 ? 0 : 1;
}
