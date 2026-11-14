# Projeto: Mini Shell com Chamadas ao Sistema (UFBA – Instituto de Computação)

Você vai me ajudar a criar o repositório inicial de um projeto acadêmico feito por uma equipe de 4 pessoas.
Projeto Integrador da Profa. Dra. Larissa Barbosa Leôncio Pinheiro.

## Objetivo
Desenvolver um mini interpretador de comandos (shell) que simula a execução de comandos em um terminal Linux, explorando chamadas ao sistema. Linguagem escolhida: **C** (padrão C99/C11, compilando com `gcc -Wall -Wextra`).

> Se a equipe preferir Python, avise antes de começar. Use então `os.fork`, `os.execvp`, `os.wait`, `os.read`, `os.write`.

## Funcionalidades obrigatórias
- Exibir prompt interativo `>` ao usuário.
- Ler o comando digitado (inclusive com argumentos, ex.: `ls -l`, `echo Ola mundo`).
- Criar processo filho com `fork()`.
- Filho executa o comando com `execvp()`.
- Pai aguarda o filho com `wait()`/`waitpid()`.
- Continuar executando até o usuário digitar `exit` (também tratar EOF / Ctrl+D).
- Exibir mensagens amigáveis quando o comando não for encontrado ou ocorrer erro.

## Requisitos mínimos obrigatórios
- Usar `fork()`, `execvp()`, `wait()`, `read()` e `write()`.
- **Tratar entrada padrão usando `read()`** (NÃO usar `scanf`, `fgets` ou `getline`).
- **Saída com `write()`** (evitar `printf` para prompt e mensagens; pode usar um helper próprio).
- Executar corretamente no mínimo 3 comandos diferentes com argumentos (`ls`, `cat`, `echo`).
- Tratar erros com mensagens amigáveis (ex.: `comando não encontrado`), usando `perror()` / `errno` quando fizer sentido.
- Modularização mínima: funções separadas para leitura/parsing, execução e controle do loop principal.

## Bônus (só depois que o básico estiver 100%)
- Comando interno `cd` (precisa rodar no processo pai, nunca no filho).
- Redirecionamento de saída (`>`) com `open()` + `dup2()`.
- Pipes (`|`) com `pipe()` + `dup2()`.

## Estrutura de repositório desejada
```
mini-shell/
├── README.md
├── Makefile
├── .gitignore
├── src/
│   ├── main.c         # loop principal: prompt -> ler -> parsear -> executar
│   ├── input.c/.h     # leitura com read(), buffer, tratamento de EOF
│   ├── parser.c/.h    # quebra a linha em argv[] terminado em NULL
│   ├── executor.c/.h  # fork + execvp + wait, tratamento de erros
│   └── utils.c/.h     # helpers de write() (ex.: print_str, print_err)
├── tests/
│   └── testes.md      # comandos testados e saídas esperadas
└── docs/
    └── apresentacao/  # roteiro do vídeo e slides (placeholder)
```

## O que quero que você faça agora
1. Inicialize o repositório git (`git init -b main`).
2. Crie toda a estrutura acima com um **esqueleto funcional**: o shell já deve compilar e rodar, executando `ls`, `cat` e `echo` com argumentos, saindo com `exit` e tratando comando inexistente.
3. Escreva um `Makefile` com os alvos `all`, `clean` e `run`, usando `-Wall -Wextra -g`.
4. Escreva um `.gitignore` adequado para C (binário, `*.o`, etc.).
5. Escreva o `README.md` com as seções exigidas na entrega (abaixo). Deixe a seção de testes e limitações preenchida com o que de fato foi testado.
6. Comente o código em português, de forma clara (a equipe vai apresentar a estrutura e o funcionamento do código).
7. Rode `make`, teste manualmente os comandos e corrija warnings.
8. Faça um commit inicial: `chore: estrutura inicial do mini shell`.
9. **Não** faça push nem crie repositório remoto; eu faço isso depois.

## Detalhes técnicos importantes
- `read(STDIN_FILENO, ...)`: tratar retorno `0` (EOF) encerrando o shell e retorno `-1` (erro).
- Remover o `\n` final e ignorar linhas vazias (sem criar processo).
- Parser: separar por espaços/tabs, gerar `char *argv[]` terminado em `NULL`, com limite máximo de argumentos documentado.
- `exit` é comando interno (built-in), tratado antes do `fork`.
- No filho: se `execvp` retornar, houve erro. Mostrar mensagem amigável (ex.: `mini-shell: comando 'xyz' não encontrado`) e sair com `_exit(127)`.
- Tratar falha de `fork()` com `perror`.
- No pai: `waitpid` no filho; opcionalmente informar o código de saída em caso de falha.
- Evitar vazamento de memória e buffer overflow (checar tamanho do buffer de leitura).

## Divisão da equipe (para organizar o código e as issues)
| Pessoa | Responsabilidade |
|---|---|
| A | Loop principal, prompt, `exit`, Makefile, integração |
| B | Leitura de entrada (`read()`) e parser |
| C | Executor (`fork`/`execvp`/`wait`) e tratamento de erros |
| D | README, testes, vídeo e slides, revisão de PRs |

Crie também `CONTRIBUTING.md` curto com o fluxo de Git da equipe:
- `main` sempre compila.
- Uma branch por tarefa (`feat/parser`, `feat/executor`, `docs/readme`).
- Pull Request com revisão de pelo menos 1 colega antes do merge.
- Commits curtos e claros (`feat: ...`, `fix: ...`, `docs: ...`).

## Entrega final (o README precisa conter)
- Como compilar e rodar.
- Quais chamadas ao sistema foram utilizadas (e onde no código).
- Exemplos de comandos testados e suas saídas.
- Limitações conhecidas da implementação.
- Link/menção ao vídeo curto demonstrando o shell (máx. 5 min).

Também será exigida uma apresentação abordando: introdução e contexto, conceitos de chamadas ao sistema aplicados, estrutura e funcionamento do código, demonstração prática, dificuldades e aprendizados, conclusão e perguntas.

## Quando terminar
Me mostre a árvore de arquivos, o resultado de `make` e uma sessão de teste do shell, e liste os próximos passos para eu subir no GitHub e convidar os colegas.
