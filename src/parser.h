/*
 * parser.h - Interface do parser (responsabilidade da Pessoa B)
 *
 * Contrato combinado com a Pessoa A (main.c). Se mudar algo aqui, avise A.
 */

#ifndef PARSER_H
#define PARSER_H

#define MAX_ARGS 64 /* máximo de palavras por comando (nome + argumentos) */

/*
 * Separa 'linha' em palavras (separadores: espaço e tab) e preenche argv.
 * Altera 'linha' NO LUGAR: troca separadores por '\0' e faz argv[i]
 * apontar para dentro dela. Não usa malloc, então não há o que liberar.
 * argv precisa ter MAX_ARGS + 1 posições (a última recebe NULL).
 * Retorno: número de palavras (argc); 0 = linha vazia ou só espaços;
 *          -1 = mais de MAX_ARGS palavras (a mensagem já foi exibida).
 */
int parsear_linha(char *linha, char *argv[]);

#endif /* PARSER_H */
