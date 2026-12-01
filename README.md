# Trabalho Prático: TADs da Academia

Modelagem de Tipos Abstratos de Dados (TADs) a partir do banco de dados da academia.

**Alunos:** Albert Henrique, João Gabriel e Kerlon Vitor

## Conteúdo

| Arquivo | Descrição |
|---|---|
| [Trabalho_Pratico_Parte_1_TADs_da_Academia.pdf](Trabalho_Pratico_Parte_1_TADs_da_Academia.pdf) | Documento descritivo (Parte 1) |
| [aluno.h](aluno.h), [aluno.c](aluno.c) | TAD Aluno |
| [matricula.h](matricula.h), [matricula.c](matricula.c) | TAD Matrícula |
| [turma.h](turma.h), [turma.c](turma.c) | TAD Turma |
| [main.c](main.c) | Exemplo de uso: menu da recepção da academia |

## Como compilar e executar

```bash
gcc -std=c99 -Wall -Wextra -pedantic main.c aluno.c matricula.c turma.c -o academia
```

```bash
./academia
```
