/*
 * matricula.c - Implementacao do TAD Matricula
 *
 * Lista simplesmente encadeada com insercao no INICIO: a matricula mais
 * recente e sempre o primeiro no, e nada e deslocado nem copiado ao inserir.
 */
#include "matricula.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------- Funcoes auxiliares (visiveis apenas neste arquivo) ---------- */

/* Retorna 1 se o texto nao e NULL, nao e vazio e cabe no campo de CPF. */
static int cpf_valido(const char *cpf) {
    return cpf != NULL && cpf[0] != '\0' && strlen(cpf) < TAM_CPF;
}

/* Retorna 1 se o texto esta no formato "AAAA-MM-DD". A comparacao de datas
 * com strcmp so funciona se todas estiverem exatamente nesse formato. */
static int data_valida(const char *data) {
    int i, mes, dia;

    if (data == NULL || strlen(data) != TAM_DATA - 1) {
        return 0;
    }
    for (i = 0; i < TAM_DATA - 1; i++) {
        if (i == 4 || i == 7) {
            if (data[i] != '-') return 0;
        } else if (data[i] < '0' || data[i] > '9') {
            return 0;
        }
    }
    mes = (data[5] - '0') * 10 + (data[6] - '0');
    dia = (data[8] - '0') * 10 + (data[9] - '0');
    return mes >= 1 && mes <= 12 && dia >= 1 && dia <= 31;
}

static const char *texto_situacao(SituacaoMatricula situacao) {
    switch (situacao) {
        case MATRICULA_ATIVA:     return "ATIVA";
        case MATRICULA_TRANCADA:  return "TRANCADA";
        case MATRICULA_CANCELADA: return "CANCELADA";
        case MATRICULA_ENCERRADA: return "ENCERRADA";
    }
    return "DESCONHECIDA";
}

static void imprimir_matricula(const Matricula *m) {
    printf("Matricula %-4d | CPF %-14s | Plano %d | %s a %s | %s\n",
           m->id, m->cpf_aluno, m->id_plano, m->data_inicio,
           m->data_prevista_termino, texto_situacao(m->situacao));
}

/* ---------- Operacoes ---------- */

ListaMatriculas *criar_lista_matriculas(void) {
    ListaMatriculas *lista = malloc(sizeof(ListaMatriculas));

    if (lista == NULL) {
        return NULL;
    }
    lista->inicio = NULL;
    lista->quantidade = 0;
    lista->proximo_id = 1;
    return lista;
}

void liberar_lista_matriculas(ListaMatriculas *lista) {
    NoMatricula *atual;

    if (lista == NULL) {
        return;
    }

    atual = lista->inicio;
    while (atual != NULL) {
        NoMatricula *proximo = atual->proximo;   // guarda antes de liberar
        free(atual);
        atual = proximo;
    }
    free(lista);
}

ResultadoMatricula inserir_matricula(ListaMatriculas *lista,
                                     const char *cpf_aluno, int id_plano,
                                     const char *data_inicio,
                                     const char *data_prevista_termino,
                                     int *id_gerado) {
    NoMatricula *novo;

    if (lista == NULL || !cpf_valido(cpf_aluno) || id_plano <= 0 ||
        !data_valida(data_inicio) || !data_valida(data_prevista_termino) ||
        strcmp(data_prevista_termino, data_inicio) < 0) {
        return MATRICULA_ERRO_PARAMETRO;
    }

    // Regra do sistema: cada aluno tem no maximo uma matricula ativa
    if (buscar_matricula_ativa(lista, cpf_aluno) != NULL) {
        return MATRICULA_ERRO_JA_ATIVA;
    }

    novo = malloc(sizeof(NoMatricula));
    if (novo == NULL) {
        return MATRICULA_ERRO_MEMORIA;
    }

    novo->dado.id = lista->proximo_id;
    strcpy(novo->dado.cpf_aluno, cpf_aluno);
    novo->dado.id_plano = id_plano;
    strcpy(novo->dado.data_inicio, data_inicio);
    strcpy(novo->dado.data_prevista_termino, data_prevista_termino);
    novo->dado.situacao = MATRICULA_ATIVA;

    // Liga no inicio: so dois ponteiros mudam, qualquer que seja o tamanho
    novo->proximo = lista->inicio;
    lista->inicio = novo;

    lista->proximo_id++;
    lista->quantidade++;
    if (id_gerado != NULL) {
        *id_gerado = novo->dado.id;
    }
    return MATRICULA_OK;
}

Matricula *buscar_matricula_ativa(const ListaMatriculas *lista,
                                  const char *cpf_aluno) {
    NoMatricula *atual;

    if (lista == NULL || cpf_aluno == NULL) {
        return NULL;
    }

    for (atual = lista->inicio; atual != NULL; atual = atual->proximo) {
        if (atual->dado.situacao == MATRICULA_ATIVA &&
            strcmp(atual->dado.cpf_aluno, cpf_aluno) == 0) {
            return &atual->dado;   // so existe uma ativa: pode parar aqui
        }
    }
    return NULL;
}

Matricula *buscar_matricula_por_id(const ListaMatriculas *lista, int id) {
    NoMatricula *atual;

    if (lista == NULL) {
        return NULL;
    }

    for (atual = lista->inicio; atual != NULL; atual = atual->proximo) {
        if (atual->dado.id == id) {
            return &atual->dado;
        }
    }
    return NULL;
}

ResultadoMatricula atualizar_situacao_matricula(ListaMatriculas *lista, int id,
                                                SituacaoMatricula nova_situacao) {
    Matricula *matricula;

    if (lista == NULL || (int)nova_situacao < MATRICULA_ATIVA ||
        (int)nova_situacao > MATRICULA_ENCERRADA) {
        return MATRICULA_ERRO_PARAMETRO;
    }
    if (lista->inicio == NULL) {
        return MATRICULA_ERRO_VAZIA;
    }

    matricula = buscar_matricula_por_id(lista, id);
    if (matricula == NULL) {
        return MATRICULA_ERRO_NAO_ENCONTRADA;
    }

    if (nova_situacao == MATRICULA_ATIVA) {
        Matricula *ativa = buscar_matricula_ativa(lista, matricula->cpf_aluno);
        if (ativa != NULL && ativa != matricula) {
            return MATRICULA_ERRO_JA_ATIVA;
        }
    }

    matricula->situacao = nova_situacao;
    return MATRICULA_OK;
}

int listar_matriculas_do_aluno(const ListaMatriculas *lista,
                               const char *cpf_aluno) {
    const NoMatricula *atual;
    int impressas = 0;

    if (lista == NULL || cpf_aluno == NULL) {
        return -1;
    }

    for (atual = lista->inicio; atual != NULL; atual = atual->proximo) {
        if (strcmp(atual->dado.cpf_aluno, cpf_aluno) == 0) {
            imprimir_matricula(&atual->dado);
            impressas++;
        }
    }
    return impressas;
}

int listar_matriculas_vencendo(const ListaMatriculas *lista,
                               const char *data_limite) {
    const NoMatricula *atual;
    int impressas = 0;

    if (lista == NULL || data_limite == NULL) {
        return -1;
    }

    for (atual = lista->inicio; atual != NULL; atual = atual->proximo) {
        if (atual->dado.situacao == MATRICULA_ATIVA &&
            strcmp(atual->dado.data_prevista_termino, data_limite) <= 0) {
            imprimir_matricula(&atual->dado);
            impressas++;
        }
    }
    return impressas;
}

void listar_matriculas(const ListaMatriculas *lista) {
    const NoMatricula *atual;

    if (lista == NULL || lista->inicio == NULL) {
        printf("Nenhuma matricula registrada.\n");
        return;
    }

    for (atual = lista->inicio; atual != NULL; atual = atual->proximo) {
        imprimir_matricula(&atual->dado);
    }
}

ResultadoMatricula remover_matricula(ListaMatriculas *lista, int id) {
    NoMatricula *anterior = NULL;
    NoMatricula *atual;

    if (lista == NULL) {
        return MATRICULA_ERRO_PARAMETRO;
    }
    if (lista->inicio == NULL) {
        return MATRICULA_ERRO_VAZIA;
    }

    atual = lista->inicio;
    while (atual != NULL && atual->dado.id != id) {
        anterior = atual;
        atual = atual->proximo;
    }
    if (atual == NULL) {
        return MATRICULA_ERRO_NAO_ENCONTRADA;
    }

    if (anterior == NULL) {
        lista->inicio = atual->proximo;       // era o primeiro no
    } else {
        anterior->proximo = atual->proximo;   // pula o no removido
    }
    free(atual);
    lista->quantidade--;
    return MATRICULA_OK;
}
