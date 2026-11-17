/*
 * input.h - Interface de leitura da entrada (responsabilidade da Pessoa B)
 */

#ifndef INPUT_H
#define INPUT_H

#include <sys/types.h>

#define TAM_LINHA 1024
#define LER_EOF  (-1)
#define LER_ERRO (-2)

/*
 * Lê uma linha de stdin com read(), sem guardar o '\n' final.
 * buf deve apontar para um buffer de tam bytes, incluindo o '\0'.
 * Retorno: >= 0 = caracteres guardados; LER_EOF = EOF sem texto;
 *          LER_ERRO = falha de leitura (errno informa a causa).
 * Linha longa: descarta até '\n' ou EOF, avisa no stderr e retorna 0.
 * Linha vazia também retorna 0; cabe ao chamador ignorá-la.
 * Com buf válido e tam > 0, a string sempre fica terminada em '\0';
 * em caso de erro, fica vazia. buf NULL ou tam zero causam EINVAL.
 */
ssize_t ler_linha(char *buf, size_t tam);

#endif
