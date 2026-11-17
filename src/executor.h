
#ifndef EXECUTOR_H
#define EXECUTOR_H


#define EXEC_ERRO_INTERNO    (-1)  /* fork() ou wait() falhou no próprio shell    */
#define EXEC_SEM_PERMISSAO   126   /* arquivo existe, mas não pode ser executado  */
#define EXEC_NAO_ENCONTRADO  127   /* comando não encontrado no PATH              */

int executar_comando(char *argv[]);

#endif /* EXECUTOR_H */
