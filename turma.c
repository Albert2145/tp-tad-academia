/*
 * turma.c - Implementacao do TAD Turma (inclui a Participacao dos alunos)
 *
 * Tres estruturas: array estatico de turmas (grade), array estatico de
 * participantes em cada turma e fila encadeada (FIFO) de espera.
 */
#include "turma.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------- Funcoes auxiliares (visiveis apenas neste arquivo) ---------- */

/* Retorna 1 se o texto nao e NULL, nao e vazio e cabe no campo de CPF. */
static int cpf_valido(const char *cpf) {
    return cpf != NULL && cpf[0] != '\0' && strlen(cpf) < TAM_CPF;
}

/* Retorna 1 se o texto esta no formato "AAAA-MM-DD". */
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

/* Retorna a posicao do aluno no array de participantes, ou -1. */
static int posicao_participante(const Turma *turma, const char *cpf_aluno) {
    int i;

    for (i = 0; i < turma->quantidade_participantes; i++) {
        if (strcmp(turma->participantes[i].cpf_aluno, cpf_aluno) == 0) {
            return i;
        }
    }
    return -1;
}

/* Coloca o aluno no fim do array. So chamar quando houver vaga. */
static void adicionar_participante(Turma *turma, const char *cpf_aluno,
                                   const char *data) {
    Participante *vaga = &turma->participantes[turma->quantidade_participantes];

    strcpy(vaga->cpf_aluno, cpf_aluno);
    strcpy(vaga->data_inicio, data);
    turma->quantidade_participantes++;
}

static void inicializar_fila(FilaEspera *fila) {
    fila->inicio = NULL;
    fila->fim = NULL;
    fila->quantidade = 0;
}

/* Entra no FIM da fila, sem percorrer ninguem.
 * Retorna 1 se deu certo ou 0 se faltou memoria. */
static int enfileirar(FilaEspera *fila, const char *cpf_aluno,
                      const char *data) {
    NoEspera *novo = malloc(sizeof(NoEspera));

    if (novo == NULL) {
        return 0;
    }
    strcpy(novo->cpf_aluno, cpf_aluno);
    strcpy(novo->data_pedido, data);
    novo->proximo = NULL;

    if (fila->fim == NULL) {
        fila->inicio = novo;         // fila vazia: e o primeiro e o ultimo
    } else {
        fila->fim->proximo = novo;
    }
    fila->fim = novo;
    fila->quantidade++;
    return 1;
}

/* Sai do INICIO da fila, sem percorrer ninguem. Copia o CPF para
 * cpf_retirado. Retorna 1, ou 0 se a fila estiver vazia. */
static int desenfileirar(FilaEspera *fila, char *cpf_retirado) {
    NoEspera *primeiro = fila->inicio;

    if (primeiro == NULL) {
        return 0;
    }
    strcpy(cpf_retirado, primeiro->cpf_aluno);
    fila->inicio = primeiro->proximo;
    if (fila->inicio == NULL) {
        fila->fim = NULL;            // saiu o unico que estava na fila
    }
    free(primeiro);
    fila->quantidade--;
    return 1;
}

static void liberar_fila(FilaEspera *fila) {
    NoEspera *atual = fila->inicio;

    while (atual != NULL) {
        NoEspera *proximo = atual->proximo;   // guarda antes de liberar
        free(atual);
        atual = proximo;
    }
    inicializar_fila(fila);
}

/* ================= Operacoes da grade (conjunto de turmas) ================= */

ResultadoTurma inicializar_grade(GradeTurmas *grade) {
    if (grade == NULL) {
        return TURMA_ERRO_PARAMETRO;
    }
    grade->quantidade = 0;
    return TURMA_OK;
}

void liberar_grade(GradeTurmas *grade) {
    int i;

    if (grade == NULL) {
        return;
    }
    for (i = 0; i < grade->quantidade; i++) {
        liberar_fila(&grade->turmas[i].espera);
    }
    grade->quantidade = 0;
}

ResultadoTurma cadastrar_turma(GradeTurmas *grade, const Turma *nova) {
    Turma *destino;

    if (grade == NULL || nova == NULL ||
        nova->dia_da_semana < 1 || nova->dia_da_semana > 7 ||
        nova->capacidade_maxima < 1 ||
        nova->capacidade_maxima > MAX_PARTICIPANTES) {
        return TURMA_ERRO_PARAMETRO;
    }
    if (buscar_turma_por_id(grade, nova->id) != NULL) {
        return TURMA_ERRO_DUPLICADA;
    }
    if (grade->quantidade == MAX_TURMAS) {
        return TURMA_ERRO_CHEIA;
    }

    destino = &grade->turmas[grade->quantidade];
    *destino = *nova;
    destino->quantidade_participantes = 0;
    inicializar_fila(&destino->espera);
    grade->quantidade++;
    return TURMA_OK;
}

Turma *buscar_turma_por_id(GradeTurmas *grade, int id) {
    int i;

    if (grade == NULL) {
        return NULL;
    }
    for (i = 0; i < grade->quantidade; i++) {
        if (grade->turmas[i].id == id) {
            return &grade->turmas[i];
        }
    }
    return NULL;
}

int listar_turmas_do_dia(const GradeTurmas *grade, int dia_da_semana) {
    int i, impressas = 0;

    if (grade == NULL || dia_da_semana < 1 || dia_da_semana > 7) {
        return -1;
    }

    for (i = 0; i < grade->quantidade; i++) {
        const Turma *t = &grade->turmas[i];

        if (t->situacao == TURMA_ATIVA && t->dia_da_semana == dia_da_semana) {
            printf("Turma %-3d | Modalidade %d | %s as %s | "
                   "Vagas livres: %d de %d | Em espera: %d\n",
                   t->id, t->id_modalidade, t->horario_inicio,
                   t->horario_termino,
                   t->capacidade_maxima - t->quantidade_participantes,
                   t->capacidade_maxima, t->espera.quantidade);
            impressas++;
        }
    }
    return impressas;
}

ResultadoTurma alterar_situacao_turma(GradeTurmas *grade, int id,
                                      SituacaoTurma nova_situacao) {
    Turma *turma;

    if (grade == NULL || (int)nova_situacao < TURMA_ATIVA ||
        (int)nova_situacao > TURMA_ENCERRADA) {
        return TURMA_ERRO_PARAMETRO;
    }

    turma = buscar_turma_por_id(grade, id);
    if (turma == NULL) {
        return TURMA_ERRO_NAO_ENCONTRADA;
    }
    turma->situacao = nova_situacao;
    return TURMA_OK;
}

/* ============ Operacoes de participacao (dentro de uma turma) ============ */

ResultadoTurma inscrever_aluno(Turma *turma, const char *cpf_aluno,
                               const char *data, StatusInscricao *status) {
    StatusInscricao resultado;

    if (turma == NULL || !cpf_valido(cpf_aluno) || !data_valida(data)) {
        return TURMA_ERRO_PARAMETRO;
    }
    if (turma->situacao != TURMA_ATIVA) {
        return TURMA_ERRO_INATIVA;
    }
    if (posicao_participante(turma, cpf_aluno) >= 0 ||
        posicao_na_espera(turma, cpf_aluno) > 0) {
        return TURMA_ERRO_DUPLICADA;
    }

    if (turma->quantidade_participantes < turma->capacidade_maxima) {
        adicionar_participante(turma, cpf_aluno, data);
        resultado = INSCRICAO_CONFIRMADA;
    } else {
        if (!enfileirar(&turma->espera, cpf_aluno, data)) {
            return TURMA_ERRO_MEMORIA;
        }
        resultado = INSCRICAO_EM_ESPERA;
    }

    if (status != NULL) {
        *status = resultado;
    }
    return TURMA_OK;
}

ResultadoTurma cancelar_participacao(Turma *turma, const char *cpf_aluno,
                                     const char *data, char *cpf_promovido) {
    char cpf_da_fila[TAM_CPF] = "";
    int posicao, ultimo;

    if (turma == NULL || !cpf_valido(cpf_aluno) || !data_valida(data)) {
        return TURMA_ERRO_PARAMETRO;
    }
    if (turma->quantidade_participantes == 0) {
        return TURMA_ERRO_VAZIA;
    }

    posicao = posicao_participante(turma, cpf_aluno);
    if (posicao < 0) {
        return TURMA_ERRO_NAO_ENCONTRADA;
    }

    // A ordem nao importa: o ultimo ocupa a vaga (1 copia, sem deslocar)
    ultimo = turma->quantidade_participantes - 1;
    if (posicao != ultimo) {
        turma->participantes[posicao] = turma->participantes[ultimo];
    }
    turma->quantidade_participantes--;

    // Quem chegou primeiro na fila ganha a vaga que abriu
    if (desenfileirar(&turma->espera, cpf_da_fila)) {
        adicionar_participante(turma, cpf_da_fila, data);
    }
    if (cpf_promovido != NULL) {
        strcpy(cpf_promovido, cpf_da_fila);
    }
    return TURMA_OK;
}

ResultadoTurma desistir_da_espera(Turma *turma, const char *cpf_aluno) {
    NoEspera *anterior = NULL;
    NoEspera *atual;

    if (turma == NULL || !cpf_valido(cpf_aluno)) {
        return TURMA_ERRO_PARAMETRO;
    }
    if (turma->espera.inicio == NULL) {
        return TURMA_ERRO_VAZIA;
    }

    atual = turma->espera.inicio;
    while (atual != NULL && strcmp(atual->cpf_aluno, cpf_aluno) != 0) {
        anterior = atual;
        atual = atual->proximo;
    }
    if (atual == NULL) {
        return TURMA_ERRO_NAO_ENCONTRADA;
    }

    if (anterior == NULL) {
        turma->espera.inicio = atual->proximo;   // era o primeiro da fila
    } else {
        anterior->proximo = atual->proximo;      // pula quem desistiu
    }
    if (atual == turma->espera.fim) {
        turma->espera.fim = anterior;            // era o ultimo da fila
    }
    free(atual);
    turma->espera.quantidade--;
    return TURMA_OK;
}

int aluno_esta_inscrito(const Turma *turma, const char *cpf_aluno) {
    if (turma == NULL || cpf_aluno == NULL) {
        return 0;
    }
    return posicao_participante(turma, cpf_aluno) >= 0;
}

int posicao_na_espera(const Turma *turma, const char *cpf_aluno) {
    const NoEspera *atual;
    int posicao = 1;

    if (turma == NULL || cpf_aluno == NULL) {
        return -1;
    }

    for (atual = turma->espera.inicio; atual != NULL; atual = atual->proximo) {
        if (strcmp(atual->cpf_aluno, cpf_aluno) == 0) {
            return posicao;
        }
        posicao++;
    }
    return 0;
}

int listar_participantes(const Turma *turma) {
    int i;

    if (turma == NULL) {
        return -1;
    }
    for (i = 0; i < turma->quantidade_participantes; i++) {
        printf("%2d. CPF %s | desde %s\n", i + 1,
               turma->participantes[i].cpf_aluno,
               turma->participantes[i].data_inicio);
    }
    return turma->quantidade_participantes;
}

int listar_espera(const Turma *turma) {
    const NoEspera *atual;
    int posicao = 1;

    if (turma == NULL) {
        return -1;
    }
    for (atual = turma->espera.inicio; atual != NULL; atual = atual->proximo) {
        printf("%2d. CPF %s | na fila desde %s\n", posicao, atual->cpf_aluno,
               atual->data_pedido);
        posicao++;
    }
    return turma->espera.quantidade;
}
