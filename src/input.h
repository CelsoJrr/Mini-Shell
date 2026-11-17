/*
 * input.h - Interface da leitura de linha (responsabilidade da Pessoa B)
 *
 * Contrato combinado com a Pessoa A (main.c). Se mudar algo aqui, avise A.
 */

#ifndef INPUT_H
#define INPUT_H

#include <sys/types.h> /* ssize_t, size_t */

#define TAM_LINHA 1024 /* tamanho do buffer da linha, incluindo o '\0' */

#define LER_EOF  (-1)  /* Ctrl+D sem nada digitado */
#define LER_ERRO (-2)  /* read() falhou; errno diz o motivo */

/*
 * Lê UMA linha da entrada padrão usando read().
 * Guarda em buf sem o '\n' final e SEMPRE termina com '\0'.
 * Retorno: >= 0 número de caracteres da linha (0 = linha vazia)
 *          LER_EOF ou LER_ERRO
 */
ssize_t ler_linha(char *buf, size_t tam);

#endif /* INPUT_H */
