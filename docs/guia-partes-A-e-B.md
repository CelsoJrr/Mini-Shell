# Guia de desenvolvimento: partes A e B

Este guia foi escrito depois que a parte C (executor) ficou pronta. Ele mostra o que A e B precisam entregar para as três partes se encaixarem sem retrabalho. As partes A, B e C dependem umas das outras: **o shell só executa um comando quando as três estiverem ligadas.**

---

## 1. Onde o projeto está

| Item | Dono | Situação |
|---|---|---|
| `src/executor.c/.h`: `fork`/`execvp`/`waitpid` e mensagens de erro | C | pronto |
| `tests/teste_executor.c` e `make teste` | C | pronto (10 testes) |
| `Makefile` e `.gitignore` | A | criados pela C; A passa a manter |
| `src/main.c`: prompt, loop, `exit`, Ctrl+C ignorado | A | parcial: lê com `read()` direto e ainda não chama parser nem executor |
| `src/input.c/.h`: leitura com `read()` | B | não existe |
| `src/parser.c/.h`: linha → `argv[]` | B | não existe |

Hoje o shell compila e mostra o prompt, mas não executa nada. Falta o parser (B) e a ligação no `main.c` (A).

---

## 2. Como as partes se encaixam

```
main.c (A)                    input.c (B)       parser.c (B)        executor.c (C)
----------                    -----------       ------------        --------------
escreve o prompt
ler_linha(linha) ──────────►  read() até '\n'
                 ◄──────────  "ls -l src"
parsear_linha(linha, argv) ───────────────────► separa as palavras
                           ◄─────────────────── {"ls","-l","src",NULL}
argv[0] é "exit"? → sai
executar_comando(argv) ───────────────────────────────────────────► fork/execvp/waitpid
                       ◄─────────────────────────────────────────── código de saída
volta ao prompt
```

A regra que amarra tudo:

- **B** entrega um `argv[]` terminado em `NULL`.
- **C** só sabe executar isso.
- **A** liga as duas pontas e trata os comandos internos (`exit` e, no bônus, `cd`).

---

## 3. Contratos: combinar antes de programar

Os cabeçalhos abaixo são uma proposta. B pode mudar nomes ou parâmetros, mas precisa avisar A antes, porque o `main.c` depende deles.

### `src/input.h` (B)

```c
#ifndef INPUT_H
#define INPUT_H

#include <sys/types.h>   /* ssize_t, size_t */

#define TAM_LINHA 1024   /* tamanho do buffer da linha, incluindo o '\0' */

#define LER_EOF  (-1)    /* Ctrl+D sem nada digitado */
#define LER_ERRO (-2)    /* read() falhou; errno diz o motivo */

/*
 * Lê UMA linha da entrada padrão usando read().
 * Guarda em buf sem o '\n' final e SEMPRE termina com '\0'.
 * Retorno: >= 0 número de caracteres da linha (0 = linha vazia)
 *          LER_EOF ou LER_ERRO
 */
ssize_t ler_linha(char *buf, size_t tam);

#endif
```

### `src/parser.h` (B)

```c
#ifndef PARSER_H
#define PARSER_H

#define MAX_ARGS 64   /* máximo de palavras por comando (nome + argumentos) */

/*
 * Separa 'linha' em palavras (separadores: espaço e tab) e preenche argv.
 * Altera 'linha' NO LUGAR: troca separadores por '\0' e faz argv[i]
 * apontar para dentro dela. Não usa malloc, então não há o que liberar.
 * argv precisa ter MAX_ARGS + 1 posições (a última recebe NULL).
 * Retorno: número de palavras (argc); 0 = linha vazia ou só espaços;
 *          -1 = mais de MAX_ARGS palavras (a mensagem já foi exibida).
 */
int parsear_linha(char *linha, char *argv[]);

#endif
```

### `src/executor.h` (C, já existe)

`int executar_comando(char *argv[]);` O comentário no arquivo explica cada retorno. **Não** chame essa função com `exit` nem com `cd`: comandos internos ficam no `main.c`.

---

## 4. Parte B: leitura e parser

### 4.1 `input.c`: `ler_linha()`

O que a função precisa fazer:

1. Ler da entrada padrão **só com `read()`**. `scanf`, `fgets` e `getline` são proibidos pelo enunciado.
2. Parar no `'\n'`, que não entra no buffer.
3. Colocar **sempre** `'\0'` no fim.
4. Tratar linha maior que o buffer:
   - descartar o resto até o `'\n'`;
   - mostrar `mini-shell: linha muito longa`;
   - devolver 0 com o buffer vazio (o loop ignora a linha).

   Nunca escrever fora do buffer.
5. Tratar EOF:
   - se nada foi lido, devolver `LER_EOF`;
   - se já havia texto (ex.: digitou `ls` e apertou Ctrl+D duas vezes), devolver esse texto como uma linha normal. A próxima chamada devolve `LER_EOF`.
6. Tratar `read()` devolvendo -1:
   - se `errno == EINTR`, tentar de novo;
   - caso contrário, devolver `LER_ERRO`.

**Recomendação: ler 1 byte por vez** (`read(STDIN_FILENO, &c, 1)`) em um laço até o `'\n'`. Os motivos:

- **Várias linhas no mesmo `read()`.** Um único `read()` grande pode trazer várias linhas de uma vez quando a entrada vem de um arquivo ou pipe (`./mini-shell < comandos.txt`). O código atual do `main.c` trataria tudo como um comando só. Ler byte a byte resolve isso sem buffer extra. É o que o próprio bash faz quando a entrada não é um terminal.
- **Entrada do filho.** O shell não consome a entrada que pertence ao comando filho (ex.: `cat` sem argumentos lendo o resto do arquivo).
- **Desempenho.** Fazer uma chamada ao sistema por caractere não faz diferença para algo digitado à mão.

Esqueleto do laço:

```
i = 0, longa = 0
repita:
    r = read(0, &c, 1)
    se r < 0 e errno == EINTR → repete
    se r < 0                  → devolve LER_ERRO
    se r == 0 (EOF)           → se i == 0 e não longa: devolve LER_EOF
                                senão: sai do laço
    se c == '\n'              → sai do laço
    se i < tam - 1            → buf[i++] = c
    senão                     → longa = 1   (continua lendo e descartando)
se longa → avisa, buf[0] = '\0', devolve 0
buf[i] = '\0', devolve i
```

### 4.2 `parser.c`: `parsear_linha()`

1. Os separadores são espaço e tab. Vários seguidos contam como um, e espaços no começo ou no fim são ignorados.
2. Trabalhar **no lugar**: trocar cada separador por `'\0'` e guardar ponteiros para o início de cada palavra. Sem `malloc` não há vazamento de memória.
3. Colocar `argv[argc] = NULL` no final. **É obrigatório**: é assim que o `execvp` sabe onde a lista termina.
4. Com mais de `MAX_ARGS` palavras: mostrar `mini-shell: argumentos demais (máx. 64)` e devolver -1.
5. Dá para usar `strtok(linha, " \t")`, que é C padrão, ou um laço próprio percorrendo os caracteres. O laço próprio é mais fácil de explicar na apresentação.

Casos que precisam funcionar:

| Linha digitada | Retorno | `argv` |
|---|---|---|
| `ls -l` | 2 | `{"ls", "-l", NULL}` |
| `echo Ola mundo` | 3 | `{"echo", "Ola", "mundo", NULL}` |
| `   cat    Makefile  ` | 2 | `{"cat", "Makefile", NULL}` |
| `ls<TAB>-a` | 2 | `{"ls", "-a", NULL}` |
| vazia ou só espaços | 0 | `{NULL}` |
| 65 palavras | -1 | (sem argv) |

**Fora do escopo** (não implementar agora, só listar como limitação no README):

- aspas: `echo "Ola mundo"` mostra as aspas na saída;
- `$VAR`, `~`, `;` e `&&`.

Redirecionamento (`>`) e pipe (`|`) são bônus. Se a equipe for fazer, o parser vai precisar reconhecê-los; combinar com C antes.

### 4.3 Como B testa sem depender de A

Use o mesmo esquema do `tests/teste_executor.c`:

1. Criar `tests/teste_parser.c`, que chama `parsear_linha` com as linhas da tabela acima e confere o retorno e cada `argv[i]` com `strcmp`.
2. Declarar a linha como **array** (`char linha[] = "ls -l";`), e não como ponteiro para literal (`char *linha = "ls -l";`). O parser escreve na linha, e escrever em um literal derruba o programa.
3. Adicionar ao `Makefile`, no próprio PR, um alvo `teste_parser` igual ao `teste_executor`.

O `ler_linha` é mais fácil de testar pela integração (seção 7).

---

## 5. Parte A: loop principal, `exit`, Makefile e integração

### 5.1 O que já está no `main.c` e deve ficar

- **`signal(SIGINT, SIG_IGN)` no início do `main`.** É o que impede o Ctrl+C de fechar o shell. **Não remover:** o executor conta com isso e restaura o padrão no processo filho, para que o Ctrl+C continue interrompendo comandos como `sleep 10`.
- O tratamento de EOF (Ctrl+D) e de erro de leitura. A lógica continua, mas passa a usar os retornos de `ler_linha`.

### 5.2 O que muda

1. **A leitura sai do `main.c`.** O `read()` que está direto no loop vira `ler_linha()` (B), junto com o tratamento do `'\n'` e do `'\0'`.
2. **O `exit` passa a ser conferido em `argv[0]`.** Isso acontece depois do parser, e não mais na linha crua, para que `   exit   ` também funcione. Opcional: `exit 3` sair com código 3.
3. **Os demais comandos vão para o executor.** Tudo que não for comando interno vai para `executar_comando(argv)`.
4. **Prompt:** o enunciado mostra `>` e hoje o código usa `mini-shell> `. Qualquer um serve, mas decidam um só e usem o mesmo no README e no vídeo.

Loop final esperado:

```c
int main(void)
{
    char linha[TAM_LINHA];
    char *argv[MAX_ARGS + 1];

    signal(SIGINT, SIG_IGN);                        /* Ctrl+C não mata o shell */

    while (1) {
        escrever(PROMPT);

        ssize_t n = ler_linha(linha, sizeof(linha)); /* B */
        if (n == LER_EOF) {                          /* Ctrl+D */
            escrever("\n");
            break;
        }
        if (n == LER_ERRO) {
            perror("mini-shell: read");
            break;
        }

        int argc = parsear_linha(linha, argv);       /* B */
        if (argc <= 0)                               /* vazia ou inválida */
            continue;

        if (strcmp(argv[0], "exit") == 0)            /* comando interno: roda no pai */
            break;

        executar_comando(argv);                      /* C */
    }
    return 0;
}
```

**Por que `exit` e `cd` não podem ir para o executor?** O executor roda o comando em um processo **filho**. Um `exit` no filho encerraria só o filho, e um `chdir()` no filho mudaria só o diretório do filho. Nos dois casos o shell continuaria igual. Vale citar isso na apresentação, porque mostra o isolamento entre processos.

### 5.3 Makefile

O Makefile já existe e compila `main.c` e `executor.c`. Quando B entregar, basta atualizar:

```make
SRCS = src/main.c src/input.c src/parser.c src/executor.c

src/main.o:     src/input.h src/parser.h src/executor.h
src/input.o:    src/input.h
src/parser.o:   src/parser.h
src/executor.o: src/executor.h
```

As linhas de dependência de cabeçalho fazem o `make` recompilar o `.o` quando o `.h` muda. Lembrete: no Makefile, as linhas de comando começam com **TAB**, não com espaços.

### 5.4 O que A precisa decidir

- **`utils.c/.h`.** O README previa helpers de `write()` (`print_str`, `print_err`). Hoje cada módulo tem o seu: `escrever` no `main.c` e `escrever_erro` no `executor.c`. Não é obrigatório. Se A criar, C troca o executor para usar.
- **`cd` (bônus).** Roda no pai com `chdir()` e entra ao lado do `exit` no loop. C pode fazer depois da integração.

---

## 6. Ordem de trabalho

A e B podem trabalhar em paralelo, desde que combinem os cabeçalhos da seção 3 primeiro:

1. **Combinar `input.h` e `parser.h`.** B propõe e A confirma. Commitar só os `.h` já destrava A.
2. **B** implementa `input.c`, `parser.c` e `tests/teste_parser.c` na branch `parte-B`.
3. **A** escreve o loop final na branch `parte-A`, já usando os `.h`. Para compilar antes de B terminar, dá para usar um stub temporário, por exemplo um `parsear_linha` que faz só `argv[0] = linha; argv[1] = NULL; return 1;`. Apague o stub quando o código de B chegar.
4. **Merge na `main` nesta ordem:** `parte-C`, `parte-B` e por último `parte-A`. O loop é a última peça porque usa as outras duas. A `parte-C` já alterou o `main.c` (Ctrl+C e `'\0'`), então **A deve começar a partir da `main` depois do merge da `parte-C`**, para evitar conflito.
5. Depois do merge, rodar o teste de integração abaixo e passar os resultados para D (README e `tests/testes.md`).

---

## 7. Teste de integração (com tudo junto)

No Linux ou WSL:

```sh
make clean && make
make teste        # executor: 10 de 10
printf 'echo Ola mundo\nls -l src\ncat Makefile\nxyz\n   \nexit\n' | ./mini-shell
make run          # modo interativo
```

O teste com `printf ... |` manda várias linhas de uma vez. Ele só funciona se `ler_linha` separar as linhas corretamente (seção 4.1). Saída esperada:

| Entrada | Esperado |
|---|---|
| `echo Ola mundo` | `Ola mundo` |
| `ls -l src` | listagem da pasta `src` |
| `cat Makefile` | conteúdo do Makefile |
| `xyz` | `mini-shell: comando 'xyz' não encontrado` |
| linha só com espaços | nada; volta ao prompt |
| `exit` | o shell termina |

Checklist no modo interativo:

- [ ] Ctrl+D no prompt vazio encerra o shell.
- [ ] `sleep 10` seguido de Ctrl+C interrompe o `sleep`, e o shell continua (`mini-shell: 'sleep' foi encerrado pelo sinal 2`).
- [ ] Ctrl+C no prompt não fecha o shell.
- [ ] `ls arquivo_que_nao_existe` mostra o erro do `ls` e `mini-shell: 'ls' terminou com código de saída 2`.
- [ ] Linha com mais de 1023 caracteres mostra `linha muito longa`, sem travar nem corromper memória.
- [ ] `exit` com espaços antes ou depois funciona.

---

## 8. Regras que valem para todos

- Entrada e saída **só com `read()` e `write()`**. Nada de `printf`, `scanf`, `fgets` ou `getline`. O `perror()` é permitido para erros de chamadas ao sistema.
- Compilar com `make` (`-std=c11 -Wall -Wextra -g`) e chegar a **zero warnings** antes de abrir PR.
- Compilar e testar em **Linux ou WSL**: `fork` e `execvp` não existem no Windows. A tarefa de build do VS Code compila só o arquivo aberto e vai falhar quando houver vários módulos, então usem `make` no terminal.
- Comentários em português, explicando o **porquê** de cada coisa, já que a equipe vai apresentar o código.
- Não commitar binários (`mini-shell`, `*.o`), que já estão no `.gitignore`, nem a pasta `src/docs/`, que tem o livro inteiro.
