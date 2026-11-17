# Como contribuir

Fluxo de Git da equipe:

- `main` **sempre compila** (`make` sem warnings) antes de qualquer merge.
- Uma branch por tarefa: `feat/parser`, `feat/executor`, `docs/readme`...
- Todo código entra por **Pull Request**, revisado por pelo menos 1 colega.
- Commits curtos e claros: `feat: ...`, `fix: ...`, `docs: ...`.
- Não commitar binários (`mini-shell`, `*.o`) nem a pasta de livros em `docs/`.
- Ordem de merge na `main`: executor (C) → leitura/parser (B) → loop principal (A).

Antes de abrir o PR: `make clean && make && make teste`.
