#ifndef INPUT_H
#define INPUT_H

#include <sys/types.h>

#define TAM_LINHA 1024
#define LER_EOF  (-1)
#define LER_ERRO (-2)

ssize_t ler_linha(char *buf, size_t tam);

#endif
