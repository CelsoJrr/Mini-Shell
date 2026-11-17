/*
 * parser.h - Interface do parser de comandos (responsabilidade da Pessoa B)
 */

#ifndef PARSER_H
#define PARSER_H

#define MAX_ARGS 64

/*
 * Separa linha por espaços e tabulações, alterando a própria string.
 * linha deve ser modificável; argv deve ter MAX_ARGS + 1 posições.
 * Os ponteiros de argv apontam para linha: não devem ser liberados e só
 * permanecem válidos enquanto o conteúdo dessa linha for preservado.
 * Retorno: número de palavras (0 = vazia), com argv[argc] == NULL;
 *          -1 = mais de MAX_ARGS palavras (aviso já exibido), ou argumento
 *          NULL (errno = EINVAL). Em erro, um argv válido fica todo NULL.
 */
int parsear_linha(char *linha, char *argv[]);

#endif
