 #include <signal.h>
 #include <unistd.h>
 #include <string.h>

 #define TAM_BUFFER 1024
 #define PROMPT "mini-shell> "

 static void escrever(const char *msg){
    write(STDOUT_FILENO,msg,strlen(msg));
 }

 int main(void){
    char linha[TAM_BUFFER];

    /* Ctrl+C envia SIGINT. O shell o ignora para não ser encerrado junto
     * com o comando; o filho volta ao padrão antes do execvp (executor.c). */
    signal(SIGINT, SIG_IGN);

    while(1){
        escrever(PROMPT);
        ssize_t n = read(STDIN_FILENO,linha,sizeof(linha)-1);

        if(n == 0){
            escrever("\n");
            break;
        }
        if(n < 0){
            escrever("mini-shell: erro ao ler a entrada\n");
            break;
        }   
        if(linha[n - 1] == '\n'){
            n--;
        }
        /* Termina a string SEMPRE, mesmo sem '\n' no fim (Ctrl+D no meio
         * da linha ou linha que encheu o buffer); senão strcmp leria lixo. */
        linha[n] = '\0';
        if(linha[0] == '\0'){
            continue;
        }
        if(strcmp(linha,"exit") == 0){
            break;
        }
    }
    return 0;
 }