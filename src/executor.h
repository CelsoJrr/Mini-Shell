/*
 * executor.h - Interface do executor de comandos (responsabilidade da Pessoa C)
 *
 * O executor recebe o comando JÁ separado em palavras pelo parser (Pessoa B)
 * e o executa em um processo filho: fork() -> execvp() -> waitpid().
 */

#ifndef EXECUTOR_H
#define EXECUTOR_H

/* Códigos de retorno especiais (mesma convenção usada pelo bash). */
#define EXEC_ERRO_INTERNO    (-1)  /* fork() ou waitpid() falhou no próprio shell */
#define EXEC_SEM_PERMISSAO   126   /* arquivo existe, mas não pode ser executado  */
#define EXEC_NAO_ENCONTRADO  127   /* comando não encontrado no PATH              */

/*
 * Executa um comando externo em um processo filho e espera ele terminar.
 *
 * Parâmetro:
 *   argv - vetor de strings TERMINADO EM NULL, no formato que o execvp() espera:
 *            argv[0] = nome do comando (ex.: "ls")
 *            argv[1..n-1] = argumentos (ex.: "-l")
 *            argv[n] = NULL
 *          Exemplo para "echo Ola mundo": { "echo", "Ola", "mundo", NULL }
 *
 * Comandos internos (built-ins) como "exit" e "cd" NÃO devem ser passados
 * para cá: eles precisam rodar no próprio processo do shell (o pai), então
 * o loop principal deve tratá-los antes de chamar esta função.
 *
 * Retorno:
 *   0..255              código de saída do comando (0 = sucesso)
 *   EXEC_NAO_ENCONTRADO comando não existe (a mensagem já foi exibida)
 *   EXEC_SEM_PERMISSAO  sem permissão para executar (a mensagem já foi exibida)
 *   128 + N             o comando foi encerrado pelo sinal N (ex.: 139 = SIGSEGV)
 *   EXEC_ERRO_INTERNO   não foi possível criar o filho ou esperar por ele
 *   0 também é retornado se argv for NULL ou vazio (não há nada a executar).
 */
int executar_comando(char *argv[]);

#endif /* EXECUTOR_H */
