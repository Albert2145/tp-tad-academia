/*
 * aluno.c - Implementacao do TAD Aluno
 *
 * Array dinamico mantido ORDENADO pelo CPF. A ordem e o que permite a busca
 * binaria, usada por quase todas as operacoes.
 */
#include "aluno.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------- Funcoes auxiliares (visiveis apenas neste arquivo) ---------- */

/* Busca binaria: cada comparacao descarta metade dos alunos que sobraram.
 * Retorna a posicao do CPF e coloca 1 em *encontrado. Se o CPF nao existir,
 * coloca 0 em *encontrado e retorna a posicao onde ele deveria entrar. */
static int localizar_posicao(const ListaAlunos *lista, const char *cpf,
                             int *encontrado) {
    int inicio = 0;
    int fim = lista->quantidade - 1;

    *encontrado = 0;
    while (inicio <= fim) {
        int meio = inicio + (fim - inicio) / 2;
        int comparacao = strcmp(cpf, lista->dados[meio].cpf);

        if (comparacao == 0) {
            *encontrado = 1;
            return meio;
        }
        if (comparacao < 0) {
            fim = meio - 1;      // so pode estar na metade esquerda
        } else {
            inicio = meio + 1;   // so pode estar na metade direita
        }
    }
    return inicio;
}

/* Retorna 1 se "trecho" aparece dentro de "texto", sem diferenciar
 * maiusculas de minusculas. */
static int contem_trecho(const char *texto, const char *trecho) {
    size_t i, j;

    for (i = 0; texto[i] != '\0'; i++) {
        j = 0;
        while (trecho[j] != '\0' && texto[i + j] != '\0' &&
               tolower((unsigned char)texto[i + j]) ==
               tolower((unsigned char)trecho[j])) {
            j++;
        }
        if (trecho[j] == '\0') {
            return 1;
        }
    }
    return trecho[0] == '\0';   // um trecho vazio esta em qualquer texto
}

static void imprimir_aluno(const Aluno *aluno) {
    printf("%-14s | %-28s | %-10s | %s\n", aluno->cpf, aluno->nome_completo,
           aluno->data_nascimento, aluno->telefone);
}

/* ---------- Operacoes ---------- */

ListaAlunos *criar_lista_alunos(int capacidade_inicial) {
    ListaAlunos *lista;

    if (capacidade_inicial <= 0) {
        capacidade_inicial = CAPACIDADE_INICIAL_ALUNOS;
    }

    lista = malloc(sizeof(ListaAlunos));
    if (lista == NULL) {
        return NULL;
    }

    lista->dados = malloc((size_t)capacidade_inicial * sizeof(Aluno));
    if (lista->dados == NULL) {
        free(lista);   // nao deixa a struct perdida se o vetor falhar
        return NULL;
    }

    lista->quantidade = 0;
    lista->capacidade = capacidade_inicial;
    return lista;
}

void liberar_lista_alunos(ListaAlunos *lista) {
    if (lista == NULL) {
        return;
    }
    free(lista->dados);
    free(lista);
}

ResultadoAluno inserir_aluno(ListaAlunos *lista, const Aluno *novo) {
    Aluno copia;
    int posicao, encontrado, i;

    if (lista == NULL || novo == NULL || novo->cpf[0] == '\0') {
        return ALUNO_ERRO_PARAMETRO;
    }

    posicao = localizar_posicao(lista, novo->cpf, &encontrado);
    if (encontrado) {
        return ALUNO_ERRO_DUPLICADO;
    }

    // Copia antes do realloc, pois "novo" pode apontar para dentro do vetor
    copia = *novo;

    if (lista->quantidade == lista->capacidade) {
        int nova_capacidade = lista->capacidade * 2;
        // Variavel separada: se o realloc falhar, o vetor antigo continua valido
        Aluno *novo_vetor = realloc(lista->dados,
                                    (size_t)nova_capacidade * sizeof(Aluno));
        if (novo_vetor == NULL) {
            return ALUNO_ERRO_MEMORIA;
        }
        lista->dados = novo_vetor;
        lista->capacidade = nova_capacidade;
    }

    // Abre espaco: desloca uma posicao para a direita, do ultimo ate "posicao"
    for (i = lista->quantidade; i > posicao; i--) {
        lista->dados[i] = lista->dados[i - 1];
    }
    lista->dados[posicao] = copia;
    lista->quantidade++;
    return ALUNO_OK;
}

Aluno *buscar_aluno_por_cpf(const ListaAlunos *lista, const char *cpf) {
    int posicao, encontrado;

    if (lista == NULL || cpf == NULL) {
        return NULL;
    }

    posicao = localizar_posicao(lista, cpf, &encontrado);
    return encontrado ? &lista->dados[posicao] : NULL;
}

int buscar_alunos_por_nome(const ListaAlunos *lista, const char *trecho) {
    int i, encontrados = 0;

    if (lista == NULL || trecho == NULL) {
        return -1;
    }

    for (i = 0; i < lista->quantidade; i++) {
        if (contem_trecho(lista->dados[i].nome_completo, trecho)) {
            imprimir_aluno(&lista->dados[i]);
            encontrados++;
        }
    }
    return encontrados;
}

ResultadoAluno atualizar_aluno(ListaAlunos *lista, const char *cpf,
                               const Aluno *novos_dados) {
    Aluno *aluno;
    char cpf_original[TAM_CPF];

    if (lista == NULL || cpf == NULL || novos_dados == NULL) {
        return ALUNO_ERRO_PARAMETRO;
    }
    if (lista->quantidade == 0) {
        return ALUNO_ERRO_VAZIA;
    }

    aluno = buscar_aluno_por_cpf(lista, cpf);
    if (aluno == NULL) {
        return ALUNO_ERRO_NAO_ENCONTRADO;
    }

    // Troca todos os campos e devolve o CPF original, que nunca muda
    strcpy(cpf_original, aluno->cpf);
    *aluno = *novos_dados;
    strcpy(aluno->cpf, cpf_original);
    return ALUNO_OK;
}

ResultadoAluno remover_aluno(ListaAlunos *lista, const char *cpf) {
    int posicao, encontrado, i;

    if (lista == NULL || cpf == NULL) {
        return ALUNO_ERRO_PARAMETRO;
    }
    if (lista->quantidade == 0) {
        return ALUNO_ERRO_VAZIA;
    }

    posicao = localizar_posicao(lista, cpf, &encontrado);
    if (!encontrado) {
        return ALUNO_ERRO_NAO_ENCONTRADO;
    }

    // Fecha o buraco: desloca os seguintes uma posicao para a esquerda
    for (i = posicao; i < lista->quantidade - 1; i++) {
        lista->dados[i] = lista->dados[i + 1];
    }
    lista->quantidade--;
    return ALUNO_OK;
}

void listar_alunos(const ListaAlunos *lista) {
    int i;

    if (lista == NULL || lista->quantidade == 0) {
        printf("Nenhum aluno cadastrado.\n");
        return;
    }

    for (i = 0; i < lista->quantidade; i++) {
        imprimir_aluno(&lista->dados[i]);
    }
}

int quantidade_alunos(const ListaAlunos *lista) {
    return lista == NULL ? 0 : lista->quantidade;
}
