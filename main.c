/*
 * main.c - Sistema da recepcao de uma academia
 *
 * Junta os tres TADs (Aluno, Matricula e Turma) em um menu. Os TADs nao se
 * conhecem: e aqui que as regras entre eles sao conferidas, como as chaves
 * estrangeiras faziam no banco. Exemplo: so se inscreve em uma turma quem
 * esta cadastrado e tem matricula ativa.
 *
 * Compilar: gcc -std=c99 -Wall -Wextra -pedantic main.c aluno.c matricula.c turma.c -o academia
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "aluno.h"
#include "matricula.h"
#include "turma.h"

#define TAM_LINHA 512

/* Catalogo fixo de planos (a tabela Plano ficou fora dos TADs) */
static const char *NOMES_PLANOS[] = {"Mensal", "Trimestral", "Anual"};
#define QTD_PLANOS 3

static const char *NOMES_DIAS[] = {"domingo", "segunda", "terca", "quarta",
                                   "quinta", "sexta", "sabado"};

/* ====================== Mensagens de resultado ====================== */

static const char *mensagem_aluno(ResultadoAluno r) {
    switch (r) {
        case ALUNO_OK:                  return "Operacao realizada.";
        case ALUNO_ERRO_PARAMETRO:      return "Erro: dados invalidos.";
        case ALUNO_ERRO_DUPLICADO:      return "Erro: CPF ja cadastrado.";
        case ALUNO_ERRO_NAO_ENCONTRADO: return "Erro: aluno nao encontrado.";
        case ALUNO_ERRO_VAZIA:          return "Erro: nenhum aluno cadastrado.";
        case ALUNO_ERRO_MEMORIA:        return "Erro: memoria insuficiente.";
    }
    return "Erro desconhecido.";
}

static const char *mensagem_matricula(ResultadoMatricula r) {
    switch (r) {
        case MATRICULA_OK:                  return "Operacao realizada.";
        case MATRICULA_ERRO_PARAMETRO:      return "Erro: dados invalidos (confira plano e datas).";
        case MATRICULA_ERRO_NAO_ENCONTRADA: return "Erro: matricula nao encontrada.";
        case MATRICULA_ERRO_VAZIA:          return "Erro: nenhuma matricula registrada.";
        case MATRICULA_ERRO_JA_ATIVA:       return "Erro: o aluno ja tem uma matricula ativa.";
        case MATRICULA_ERRO_MEMORIA:        return "Erro: memoria insuficiente.";
    }
    return "Erro desconhecido.";
}

static const char *mensagem_turma(ResultadoTurma r) {
    switch (r) {
        case TURMA_OK:                  return "Operacao realizada.";
        case TURMA_ERRO_PARAMETRO:      return "Erro: dados invalidos.";
        case TURMA_ERRO_DUPLICADA:      return "Erro: id de turma ou aluno repetido.";
        case TURMA_ERRO_NAO_ENCONTRADA: return "Erro: turma ou aluno nao encontrado.";
        case TURMA_ERRO_VAZIA:          return "Erro: nao ha alunos nessa turma ou fila.";
        case TURMA_ERRO_CHEIA:          return "Erro: a grade horaria esta cheia.";
        case TURMA_ERRO_INATIVA:        return "Erro: a turma nao esta ativa.";
        case TURMA_ERRO_MEMORIA:        return "Erro: memoria insuficiente.";
    }
    return "Erro desconhecido.";
}

/* ====================== Leitura do teclado ======================
 * Todas as funcoes retornam 1 se leram um valor e 0 se o usuario cancelou
 * (Enter vazio) ou se a entrada acabou. */

/* Le uma linha inteira, sem o '\n'. Descarta o que nao couber.
 * Retorna 0 apenas se a entrada acabou (Ctrl+Z / Ctrl+D). */
static int ler_linha(const char *mensagem, char *destino, int tamanho) {
    size_t fim;
    int c;

    printf("%s", mensagem);
    fflush(stdout);
    if (fgets(destino, tamanho, stdin) == NULL) {
        destino[0] = '\0';
        return 0;
    }
    fim = strcspn(destino, "\r\n");
    if (destino[fim] == '\0') {
        while ((c = getchar()) != '\n' && c != EOF) {
            /* descarta o resto da linha */
        }
    }
    destino[fim] = '\0';
    return 1;
}

/* Le um texto que caiba em "destino". Enter vazio cancela. */
static int ler_texto(const char *mensagem, char *destino, int tamanho) {
    char linha[TAM_LINHA];

    while (ler_linha(mensagem, linha, TAM_LINHA)) {
        if (linha[0] == '\0') {
            return 0;
        }
        if (strlen(linha) < (size_t)tamanho) {
            strcpy(destino, linha);
            return 1;
        }
        printf("Texto muito longo (maximo de %d caracteres).\n", tamanho - 1);
    }
    return 0;
}

/* Le um inteiro entre minimo e maximo. Enter vazio cancela. */
static int ler_inteiro(const char *mensagem, int minimo, int maximo, int *valor) {
    char linha[TAM_LINHA];
    char *resto;
    long lido;

    while (ler_linha(mensagem, linha, TAM_LINHA)) {
        if (linha[0] == '\0') {
            return 0;
        }
        lido = strtol(linha, &resto, 10);
        if (resto != linha && *resto == '\0' && lido >= minimo && lido <= maximo) {
            *valor = (int)lido;
            return 1;
        }
        printf("Valor invalido. Digite um numero de %d a %d.\n", minimo, maximo);
    }
    return 0;
}

/* Confere o texto com um modelo em que '0' significa "qualquer digito". */
static int segue_modelo(const char *texto, const char *modelo) {
    int i;

    if (strlen(texto) != strlen(modelo)) {
        return 0;
    }
    for (i = 0; modelo[i] != '\0'; i++) {
        if (modelo[i] == '0') {
            if (texto[i] < '0' || texto[i] > '9') return 0;
        } else if (texto[i] != modelo[i]) {
            return 0;
        }
    }
    return 1;
}

static int ler_cpf(const char *mensagem, char cpf[TAM_CPF]) {
    while (ler_texto(mensagem, cpf, TAM_CPF)) {
        if (segue_modelo(cpf, "000.000.000-00")) {
            return 1;
        }
        printf("CPF invalido. Use o formato 000.000.000-00.\n");
    }
    return 0;
}

static int data_existe(const char *data) {
    static const int DIAS[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int ano, mes, dia, limite;

    if (!segue_modelo(data, "0000-00-00")) {
        return 0;
    }
    ano = atoi(data);
    mes = atoi(data + 5);
    dia = atoi(data + 8);
    if (mes < 1 || mes > 12) {
        return 0;
    }
    limite = DIAS[mes - 1];
    if (mes == 2 && ((ano % 4 == 0 && ano % 100 != 0) || ano % 400 == 0)) {
        limite = 29;
    }
    return dia >= 1 && dia <= limite;
}

static int ler_data(const char *mensagem, char data[TAM_DATA]) {
    while (ler_texto(mensagem, data, TAM_DATA)) {
        if (data_existe(data)) {
            return 1;
        }
        printf("Data invalida. Use o formato AAAA-MM-DD.\n");
    }
    return 0;
}

static int ler_horario(const char *mensagem, char horario[TAM_HORARIO]) {
    while (ler_texto(mensagem, horario, TAM_HORARIO)) {
        if (segue_modelo(horario, "00:00") && atoi(horario) <= 23 &&
            atoi(horario + 3) <= 59) {
            return 1;
        }
        printf("Horario invalido. Use o formato HH:MM.\n");
    }
    return 0;
}

/* Data de hoje no formato "AAAA-MM-DD", pelo relogio do computador. */
static void data_de_hoje(char data[TAM_DATA]) {
    time_t agora = time(NULL);
    strftime(data, TAM_DATA, "%Y-%m-%d", localtime(&agora));
}

/* ====================== Apoio aos menus ====================== */

/* Retorna o nome do aluno, para as mensagens nao mostrarem so o CPF. */
static const char *nome_do_aluno(const ListaAlunos *alunos, const char *cpf) {
    const Aluno *aluno = buscar_aluno_por_cpf(alunos, cpf);
    return aluno == NULL ? "(aluno nao cadastrado)" : aluno->nome_completo;
}

/* Le um CPF e confere se o aluno existe. Retorna o aluno ou NULL. */
static Aluno *pedir_aluno(const ListaAlunos *alunos) {
    char cpf[TAM_CPF];
    Aluno *aluno;

    if (!ler_cpf("CPF do aluno (000.000.000-00): ", cpf)) {
        printf("Operacao cancelada.\n");
        return NULL;
    }
    aluno = buscar_aluno_por_cpf(alunos, cpf);
    if (aluno == NULL) {
        printf("Erro: aluno nao encontrado.\n");
    }
    return aluno;
}

/* Le um id e confere se a turma existe. Retorna a turma ou NULL. */
static Turma *pedir_turma(GradeTurmas *grade) {
    int id;
    Turma *turma;

    if (!ler_inteiro("Id da turma: ", 1, 9999, &id)) {
        printf("Operacao cancelada.\n");
        return NULL;
    }
    turma = buscar_turma_por_id(grade, id);
    if (turma == NULL) {
        printf("Erro: turma nao encontrada.\n");
    }
    return turma;
}

/* Retorna 1 se o aluno participa ou espera vaga em alguma turma. */
static int aluno_usa_alguma_turma(const GradeTurmas *grade, const char *cpf) {
    int i;

    for (i = 0; i < grade->quantidade; i++) {
        if (aluno_esta_inscrito(&grade->turmas[i], cpf) ||
            posicao_na_espera(&grade->turmas[i], cpf) > 0) {
            return 1;
        }
    }
    return 0;
}

/* ====================== Alunos ====================== */

static void opcao_cadastrar_aluno(ListaAlunos *alunos) {
    Aluno novo;

    printf("(Enter vazio cancela)\n");
    if (!ler_cpf("CPF (000.000.000-00): ", novo.cpf)) {
        printf("Cadastro cancelado.\n");
        return;
    }
    // Avisa logo, antes de pedir o resto dos dados
    if (buscar_aluno_por_cpf(alunos, novo.cpf) != NULL) {
        printf("%s\n", mensagem_aluno(ALUNO_ERRO_DUPLICADO));
        return;
    }
    if (!ler_texto("Nome completo: ", novo.nome_completo, TAM_NOME) ||
        !ler_data("Nascimento (AAAA-MM-DD): ", novo.data_nascimento) ||
        !ler_texto("Telefone: ", novo.telefone, TAM_TELEFONE) ||
        !ler_texto("E-mail: ", novo.email, TAM_EMAIL) ||
        !ler_texto("Endereco: ", novo.endereco, TAM_ENDERECO)) {
        printf("Cadastro cancelado.\n");
        return;
    }
    printf("%s\n", mensagem_aluno(inserir_aluno(alunos, &novo)));
}

static void opcao_buscar_aluno(const ListaAlunos *alunos) {
    const Aluno *aluno = pedir_aluno(alunos);

    if (aluno != NULL) {
        printf("Nome:       %s\nNascimento: %s\nTelefone:   %s\n"
               "E-mail:     %s\nEndereco:   %s\n",
               aluno->nome_completo, aluno->data_nascimento, aluno->telefone,
               aluno->email, aluno->endereco);
    }
}

static void opcao_buscar_por_nome(const ListaAlunos *alunos) {
    char trecho[TAM_NOME];

    if (!ler_texto("Parte do nome: ", trecho, TAM_NOME)) {
        printf("Operacao cancelada.\n");
        return;
    }
    printf("%d aluno(s) encontrado(s).\n", buscar_alunos_por_nome(alunos, trecho));
}

static void opcao_atualizar_aluno(ListaAlunos *alunos) {
    const Aluno *atual = pedir_aluno(alunos);
    Aluno dados;

    if (atual == NULL) {
        return;
    }

    // Comeca com os dados atuais; Enter vazio mantem o campo como esta
    dados = *atual;
    printf("Aluno: %s (Enter mantem o valor atual)\n", dados.nome_completo);
    ler_texto("Novo nome: ", dados.nome_completo, TAM_NOME);
    if (!ler_data("Novo nascimento (AAAA-MM-DD): ", dados.data_nascimento)) {
        strcpy(dados.data_nascimento, atual->data_nascimento);
    }
    ler_texto("Novo telefone: ", dados.telefone, TAM_TELEFONE);
    ler_texto("Novo e-mail: ", dados.email, TAM_EMAIL);
    ler_texto("Novo endereco: ", dados.endereco, TAM_ENDERECO);
    printf("%s\n", mensagem_aluno(atualizar_aluno(alunos, dados.cpf, &dados)));
}

static void opcao_remover_aluno(ListaAlunos *alunos,
                                const ListaMatriculas *matriculas,
                                const GradeTurmas *grade) {
    const Aluno *aluno = pedir_aluno(alunos);
    char cpf[TAM_CPF];

    if (aluno == NULL) {
        return;
    }
    strcpy(cpf, aluno->cpf);   // o ponteiro deixa de valer apos a remocao

    // Faz o papel das chaves estrangeiras do banco
    if (listar_matriculas_do_aluno(matriculas, cpf) > 0) {
        printf("Erro: o aluno tem as matriculas acima. Remova-as antes.\n");
        return;
    }
    if (aluno_usa_alguma_turma(grade, cpf)) {
        printf("Erro: o aluno esta em uma turma ou fila de espera.\n");
        return;
    }
    printf("%s\n", mensagem_aluno(remover_aluno(alunos, cpf)));
}

static void menu_alunos(ListaAlunos *alunos, const ListaMatriculas *matriculas,
                        const GradeTurmas *grade) {
    int opcao;

    do {
        printf("\n--- ALUNOS (%d cadastrados) ---\n"
               "1. Cadastrar\n2. Buscar por CPF\n3. Buscar por nome\n"
               "4. Atualizar dados\n5. Remover\n6. Listar todos\n0. Voltar\n",
               quantidade_alunos(alunos));
        if (!ler_inteiro("Opcao: ", 0, 6, &opcao)) {
            opcao = 0;
        }
        switch (opcao) {
            case 1: opcao_cadastrar_aluno(alunos); break;
            case 2: opcao_buscar_aluno(alunos); break;
            case 3: opcao_buscar_por_nome(alunos); break;
            case 4: opcao_atualizar_aluno(alunos); break;
            case 5: opcao_remover_aluno(alunos, matriculas, grade); break;
            case 6: listar_alunos(alunos); break;
        }
    } while (opcao != 0);
}

/* ====================== Matriculas ====================== */

static void opcao_nova_matricula(ListaMatriculas *matriculas,
                                 const ListaAlunos *alunos) {
    const Aluno *aluno = pedir_aluno(alunos);
    char inicio[TAM_DATA], termino[TAM_DATA];
    int plano, id, i;
    ResultadoMatricula resultado;

    if (aluno == NULL) {
        return;
    }
    for (i = 0; i < QTD_PLANOS; i++) {
        printf("  %d. %s\n", i + 1, NOMES_PLANOS[i]);
    }
    if (!ler_inteiro("Plano: ", 1, QTD_PLANOS, &plano) ||
        !ler_data("Inicio (AAAA-MM-DD): ", inicio) ||
        !ler_data("Termino previsto (AAAA-MM-DD): ", termino)) {
        printf("Operacao cancelada.\n");
        return;
    }

    resultado = inserir_matricula(matriculas, aluno->cpf, plano, inicio,
                                  termino, &id);
    if (resultado == MATRICULA_OK) {
        printf("Matricula %d criada para %s.\n", id, aluno->nome_completo);
    } else {
        printf("%s\n", mensagem_matricula(resultado));
    }
}

static void opcao_consultar_ativa(const ListaMatriculas *matriculas,
                                  const ListaAlunos *alunos) {
    const Aluno *aluno = pedir_aluno(alunos);
    const Matricula *m;

    if (aluno == NULL) {
        return;
    }
    m = buscar_matricula_ativa(matriculas, aluno->cpf);
    if (m == NULL) {
        printf("%s nao tem matricula ativa.\n", aluno->nome_completo);
    } else {
        printf("%s: matricula %d ativa ate %s.\n", aluno->nome_completo, m->id,
               m->data_prevista_termino);
    }
}

static void opcao_buscar_matricula(const ListaMatriculas *matriculas,
                                   const ListaAlunos *alunos) {
    static const char *SITUACOES[] = {"ativa", "trancada", "cancelada", "encerrada"};
    const Matricula *m;
    int id;

    if (!ler_inteiro("Id da matricula: ", 1, 999999, &id)) {
        printf("Operacao cancelada.\n");
        return;
    }
    m = buscar_matricula_por_id(matriculas, id);
    if (m == NULL) {
        printf("%s\n", mensagem_matricula(MATRICULA_ERRO_NAO_ENCONTRADA));
        return;
    }
    printf("Aluno:    %s (%s)\nPlano:    %d\nPeriodo:  %s a %s\nSituacao: %s\n",
           nome_do_aluno(alunos, m->cpf_aluno), m->cpf_aluno, m->id_plano,
           m->data_inicio, m->data_prevista_termino, SITUACOES[m->situacao]);
}

static void opcao_situacao_matricula(ListaMatriculas *matriculas) {
    int id, situacao;

    if (!ler_inteiro("Id da matricula: ", 1, 999999, &id) ||
        !ler_inteiro("Nova situacao (0 ativa, 1 trancada, 2 cancelada, "
                     "3 encerrada): ", 0, 3, &situacao)) {
        printf("Operacao cancelada.\n");
        return;
    }
    printf("%s\n", mensagem_matricula(atualizar_situacao_matricula(
                       matriculas, id, (SituacaoMatricula)situacao)));
}

static void opcao_historico(const ListaMatriculas *matriculas,
                            const ListaAlunos *alunos) {
    const Aluno *aluno = pedir_aluno(alunos);

    if (aluno != NULL) {
        printf("%d matricula(s) no historico.\n",
               listar_matriculas_do_aluno(matriculas, aluno->cpf));
    }
}

static void opcao_vencendo(const ListaMatriculas *matriculas) {
    char limite[TAM_DATA];

    if (!ler_data("Vencendo ate (AAAA-MM-DD): ", limite)) {
        printf("Operacao cancelada.\n");
        return;
    }
    printf("%d matricula(s) para renovar.\n",
           listar_matriculas_vencendo(matriculas, limite));
}

static void opcao_remover_matricula(ListaMatriculas *matriculas) {
    int id;

    printf("Use apenas para lancamento errado; o normal e cancelar.\n");
    if (!ler_inteiro("Id da matricula: ", 1, 999999, &id)) {
        printf("Operacao cancelada.\n");
        return;
    }
    printf("%s\n", mensagem_matricula(remover_matricula(matriculas, id)));
}

static void menu_matriculas(ListaMatriculas *matriculas,
                            const ListaAlunos *alunos) {
    int opcao;

    do {
        printf("\n--- MATRICULAS ---\n"
               "1. Nova matricula\n2. Consultar matricula ativa do aluno\n"
               "3. Buscar por id\n4. Mudar situacao\n5. Historico do aluno\n"
               "6. Vencendo ate uma data\n7. Listar todas\n8. Remover\n0. Voltar\n");
        if (!ler_inteiro("Opcao: ", 0, 8, &opcao)) {
            opcao = 0;
        }
        switch (opcao) {
            case 1: opcao_nova_matricula(matriculas, alunos); break;
            case 2: opcao_consultar_ativa(matriculas, alunos); break;
            case 3: opcao_buscar_matricula(matriculas, alunos); break;
            case 4: opcao_situacao_matricula(matriculas); break;
            case 5: opcao_historico(matriculas, alunos); break;
            case 6: opcao_vencendo(matriculas); break;
            case 7: listar_matriculas(matriculas); break;
            case 8: opcao_remover_matricula(matriculas); break;
        }
    } while (opcao != 0);
}

/* ====================== Turmas ====================== */

static void opcao_cadastrar_turma(GradeTurmas *grade) {
    Turma nova;

    printf("(Enter vazio cancela)\n");
    if (!ler_inteiro("Id da turma: ", 1, 9999, &nova.id) ||
        !ler_inteiro("Id da modalidade: ", 1, 9999, &nova.id_modalidade) ||
        !ler_cpf("CPF do professor (000.000.000-00): ", nova.cpf_professor) ||
        !ler_inteiro("Dia (1 domingo ... 7 sabado): ", 1, 7, &nova.dia_da_semana) ||
        !ler_horario("Inicio (HH:MM): ", nova.horario_inicio) ||
        !ler_horario("Termino (HH:MM): ", nova.horario_termino) ||
        !ler_inteiro("Vagas: ", 1, MAX_PARTICIPANTES, &nova.capacidade_maxima)) {
        printf("Cadastro cancelado.\n");
        return;
    }
    if (strcmp(nova.horario_termino, nova.horario_inicio) <= 0) {
        printf("Erro: o termino deve ser depois do inicio.\n");
        return;
    }
    nova.situacao = TURMA_ATIVA;
    nova.quantidade_participantes = 0;
    nova.espera.inicio = NULL;
    nova.espera.fim = NULL;
    nova.espera.quantidade = 0;
    printf("%s\n", mensagem_turma(cadastrar_turma(grade, &nova)));
}

static void opcao_turmas_do_dia(const GradeTurmas *grade) {
    int dia;

    if (!ler_inteiro("Dia (1 domingo ... 7 sabado): ", 1, 7, &dia)) {
        printf("Operacao cancelada.\n");
        return;
    }
    printf("%d turma(s) ativa(s) no dia: %s.\n",
           listar_turmas_do_dia(grade, dia), NOMES_DIAS[dia - 1]);
}

static void opcao_situacao_turma(GradeTurmas *grade) {
    int id, situacao;

    if (!ler_inteiro("Id da turma: ", 1, 9999, &id) ||
        !ler_inteiro("Nova situacao (0 ativa, 1 suspensa, 2 encerrada): ",
                     0, 2, &situacao)) {
        printf("Operacao cancelada.\n");
        return;
    }
    printf("%s\n", mensagem_turma(alterar_situacao_turma(
                       grade, id, (SituacaoTurma)situacao)));
}

static void opcao_inscrever(GradeTurmas *grade, const ListaAlunos *alunos,
                            const ListaMatriculas *matriculas) {
    Turma *turma = pedir_turma(grade);
    const Aluno *aluno;
    char hoje[TAM_DATA];
    StatusInscricao status;
    ResultadoTurma resultado;

    if (turma == NULL || (aluno = pedir_aluno(alunos)) == NULL) {
        return;
    }
    if (buscar_matricula_ativa(matriculas, aluno->cpf) == NULL) {
        printf("Erro: %s nao tem matricula ativa.\n", aluno->nome_completo);
        return;
    }

    data_de_hoje(hoje);
    resultado = inscrever_aluno(turma, aluno->cpf, hoje, &status);
    if (resultado != TURMA_OK) {
        printf("%s\n", mensagem_turma(resultado));
    } else if (status == INSCRICAO_CONFIRMADA) {
        printf("Inscricao confirmada: %s.\n", aluno->nome_completo);
    } else {
        printf("Turma cheia. %s entrou na fila de espera, posicao %d.\n",
               aluno->nome_completo, posicao_na_espera(turma, aluno->cpf));
    }
}

static void opcao_cancelar_participacao(GradeTurmas *grade,
                                        const ListaAlunos *alunos,
                                        const ListaMatriculas *matriculas) {
    Turma *turma = pedir_turma(grade);
    const Aluno *aluno;
    char hoje[TAM_DATA];
    char promovido[TAM_CPF] = "";
    ResultadoTurma resultado;

    if (turma == NULL || (aluno = pedir_aluno(alunos)) == NULL) {
        return;
    }

    data_de_hoje(hoje);
    resultado = cancelar_participacao(turma, aluno->cpf, hoje, promovido);
    if (resultado != TURMA_OK) {
        printf("%s\n", mensagem_turma(resultado));
        return;
    }
    printf("Participacao de %s cancelada.\n", aluno->nome_completo);
    if (promovido[0] == '\0') {
        printf("A fila de espera esta vazia: a vaga ficou livre.\n");
        return;
    }
    printf("A vaga foi para o primeiro da fila: %s (%s).\n",
           nome_do_aluno(alunos, promovido), promovido);
    if (buscar_matricula_ativa(matriculas, promovido) == NULL) {
        printf("Aviso: esse aluno esta sem matricula ativa.\n");
    }
}

static void opcao_desistir(GradeTurmas *grade, const ListaAlunos *alunos) {
    Turma *turma = pedir_turma(grade);
    const Aluno *aluno;

    if (turma == NULL || (aluno = pedir_aluno(alunos)) == NULL) {
        return;
    }
    printf("%s\n", mensagem_turma(desistir_da_espera(turma, aluno->cpf)));
}

static void opcao_check_in(GradeTurmas *grade, const ListaAlunos *alunos,
                           const ListaMatriculas *matriculas) {
    Turma *turma = pedir_turma(grade);
    const Aluno *aluno;

    if (turma == NULL || (aluno = pedir_aluno(alunos)) == NULL) {
        return;
    }
    if (turma->situacao != TURMA_ATIVA) {
        printf("Entrada negada: a turma nao esta ativa.\n");
    } else if (buscar_matricula_ativa(matriculas, aluno->cpf) == NULL) {
        printf("Entrada negada: %s nao tem matricula ativa.\n", aluno->nome_completo);
    } else if (!aluno_esta_inscrito(turma, aluno->cpf)) {
        printf("Entrada negada: %s nao esta inscrito(a) na turma.\n",
               aluno->nome_completo);
    } else {
        printf("Entrada liberada: %s.\n", aluno->nome_completo);
    }
}

static void opcao_posicao_espera(GradeTurmas *grade, const ListaAlunos *alunos) {
    Turma *turma = pedir_turma(grade);
    const Aluno *aluno;
    int posicao;

    if (turma == NULL || (aluno = pedir_aluno(alunos)) == NULL) {
        return;
    }
    posicao = posicao_na_espera(turma, aluno->cpf);
    if (posicao > 0) {
        printf("%s esta na posicao %d da fila.\n", aluno->nome_completo, posicao);
    } else {
        printf("%s nao esta na fila dessa turma.\n", aluno->nome_completo);
    }
}

static void opcao_chamada(GradeTurmas *grade) {
    const Turma *turma = pedir_turma(grade);

    if (turma != NULL) {
        printf("%d participante(s).\n", listar_participantes(turma));
    }
}

static void opcao_listar_espera(GradeTurmas *grade) {
    const Turma *turma = pedir_turma(grade);

    if (turma != NULL) {
        printf("%d aluno(s) na fila de espera.\n", listar_espera(turma));
    }
}

static void menu_turmas(GradeTurmas *grade, const ListaAlunos *alunos,
                        const ListaMatriculas *matriculas) {
    int opcao;

    do {
        printf("\n--- TURMAS ---\n"
               "1. Cadastrar turma\n2. Turmas do dia\n3. Mudar situacao\n"
               "4. Inscrever aluno\n5. Cancelar participacao\n"
               "6. Desistir da espera\n7. Check-in na aula\n"
               "8. Posicao na fila de espera\n9. Lista de chamada\n"
               "10. Ver fila de espera\n0. Voltar\n");
        if (!ler_inteiro("Opcao: ", 0, 10, &opcao)) {
            opcao = 0;
        }
        switch (opcao) {
            case 1: opcao_cadastrar_turma(grade); break;
            case 2: opcao_turmas_do_dia(grade); break;
            case 3: opcao_situacao_turma(grade); break;
            case 4: opcao_inscrever(grade, alunos, matriculas); break;
            case 5: opcao_cancelar_participacao(grade, alunos, matriculas); break;
            case 6: opcao_desistir(grade, alunos); break;
            case 7: opcao_check_in(grade, alunos, matriculas); break;
            case 8: opcao_posicao_espera(grade, alunos); break;
            case 9: opcao_chamada(grade); break;
            case 10: opcao_listar_espera(grade); break;
        }
    } while (opcao != 0);
}

/* ====================== Dados de exemplo ====================== */

/* Simula um dia comum na academia, para o menu nao comecar vazio. Os alunos
 * sao inseridos fora de ordem de proposito: a lista os deixa ordenados. A
 * turma 2 fica cheia (3 vagas) e com dois alunos na fila de espera.
 * Retorna 1 se tudo foi carregado ou 0 se alguma insercao falhou. */
static int carregar_exemplo(ListaAlunos *alunos, ListaMatriculas *matriculas,
                            GradeTurmas *grade) {
    static const Aluno ALUNOS[] = {
        {"555.555.555-55", "Elisa Martins", "2001-04-12", "(31)95555-5555", "elisa@email.com", "Rua E, 50"},
        {"222.222.222-22", "Bruno Carvalho", "1998-09-30", "(31)92222-2222", "bruno@email.com", "Rua B, 20"},
        {"777.777.777-77", "Gustavo Pereira", "1990-01-25", "(31)97777-7777", "gustavo@email.com", "Rua G, 70"},
        {"111.111.111-11", "Ana Souza", "2003-06-08", "(31)91111-1111", "ana@email.com", "Rua A, 10"},
        {"444.444.444-44", "Daniel Rocha", "1985-12-03", "(31)94444-4444", "daniel@email.com", "Rua D, 40"},
        {"333.333.333-33", "Carla Souza", "1995-02-17", "(31)93333-3333", "carla@email.com", "Rua C, 30"},
        {"666.666.666-66", "Fernanda Lima", "2000-07-21", "(31)96666-6666", "fernanda@email.com", "Rua F, 60"}
    };
    // O aluno 777 fica sem matricula ativa, para demonstrar a recusa
    static const struct { const char *cpf; int plano; const char *inicio, *termino; } MATRICULAS[] = {
        {"111.111.111-11", 3, "2026-01-10", "2027-01-09"},
        {"444.444.444-44", 3, "2026-05-02", "2027-05-01"},
        {"222.222.222-22", 2, "2026-09-15", "2026-12-14"},
        {"555.555.555-55", 2, "2026-10-20", "2027-01-19"},
        {"333.333.333-33", 1, "2026-11-08", "2026-12-07"},
        {"666.666.666-66", 1, "2026-11-25", "2026-12-24"}
    };
    static const char *INSCRITOS_TURMA_2[] = {
        "111.111.111-11", "222.222.222-22", "333.333.333-33",   // 3 vagas
        "444.444.444-44", "555.555.555-55"                      // fila
    };
    Turma turmas[] = {
        {.id = 1, .id_modalidade = 1, .cpf_professor = "900.000.000-01", .dia_da_semana = 3,
         .horario_inicio = "19:00", .horario_termino = "19:50", .capacidade_maxima = 20},
        {.id = 2, .id_modalidade = 2, .cpf_professor = "900.000.000-02", .dia_da_semana = 3,
         .horario_inicio = "20:00", .horario_termino = "21:00", .capacidade_maxima = 3},
        {.id = 3, .id_modalidade = 3, .cpf_professor = "900.000.000-01", .dia_da_semana = 5,
         .horario_inicio = "07:00", .horario_termino = "07:50", .capacidade_maxima = 15}
    };
    size_t i;
    int id;

    for (i = 0; i < sizeof(ALUNOS) / sizeof(ALUNOS[0]); i++) {
        if (inserir_aluno(alunos, &ALUNOS[i]) != ALUNO_OK) return 0;
    }

    // Historico: duas matriculas antigas, ja encerradas
    if (inserir_matricula(matriculas, "111.111.111-11", 1, "2025-12-01",
                          "2025-12-31", &id) != MATRICULA_OK ||
        atualizar_situacao_matricula(matriculas, id, MATRICULA_ENCERRADA) != MATRICULA_OK ||
        inserir_matricula(matriculas, "777.777.777-77", 1, "2025-12-10",
                          "2026-01-09", &id) != MATRICULA_OK ||
        atualizar_situacao_matricula(matriculas, id, MATRICULA_ENCERRADA) != MATRICULA_OK) {
        return 0;
    }
    for (i = 0; i < sizeof(MATRICULAS) / sizeof(MATRICULAS[0]); i++) {
        if (inserir_matricula(matriculas, MATRICULAS[i].cpf, MATRICULAS[i].plano,
                              MATRICULAS[i].inicio, MATRICULAS[i].termino,
                              NULL) != MATRICULA_OK) return 0;
    }

    for (i = 0; i < sizeof(turmas) / sizeof(turmas[0]); i++) {
        if (cadastrar_turma(grade, &turmas[i]) != TURMA_OK) return 0;
    }
    for (i = 0; i < sizeof(INSCRITOS_TURMA_2) / sizeof(INSCRITOS_TURMA_2[0]); i++) {
        if (inscrever_aluno(buscar_turma_por_id(grade, 2), INSCRITOS_TURMA_2[i],
                            "2026-11-26", NULL) != TURMA_OK) return 0;
    }
    return 1;
}

/* ====================== Programa principal ====================== */

int main(void) {
    ListaAlunos *alunos = criar_lista_alunos(CAPACIDADE_INICIAL_ALUNOS);
    ListaMatriculas *matriculas = criar_lista_matriculas();
    GradeTurmas grade;
    int opcao;

    inicializar_grade(&grade);
    if (alunos == NULL || matriculas == NULL) {
        printf("Erro: memoria insuficiente para iniciar o sistema.\n");
        liberar_lista_alunos(alunos);         // aceitam NULL
        liberar_lista_matriculas(matriculas);
        return EXIT_FAILURE;
    }
    if (!carregar_exemplo(alunos, matriculas, &grade)) {
        printf("Aviso: nem todos os dados de exemplo foram carregados.\n");
    }

    do {
        printf("\n===== ACADEMIA =====\n"
               "1. Alunos\n2. Matriculas\n3. Turmas\n0. Sair\n");
        if (!ler_inteiro("Opcao: ", 0, 3, &opcao)) {
            // Enter vazio mostra o menu de novo; fim da entrada encerra
            opcao = feof(stdin) ? 0 : -1;
        }
        switch (opcao) {
            case 1: menu_alunos(alunos, matriculas, &grade); break;
            case 2: menu_matriculas(matriculas, alunos); break;
            case 3: menu_turmas(&grade, alunos, matriculas); break;
        }
    } while (opcao != 0);

    // Libera toda a memoria antes de sair
    liberar_lista_alunos(alunos);
    liberar_lista_matriculas(matriculas);
    liberar_grade(&grade);
    printf("Memoria liberada. Ate logo!\n");
    return EXIT_SUCCESS;
}
