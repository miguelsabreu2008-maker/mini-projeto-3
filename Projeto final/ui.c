#include "ui.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "arquivo.h"
#include "financas.h"

#define TAM_ENTRADA 256

/* Vira 1 quando a entrada padrao termina (EOF / Ctrl+D), evitando laco infinito */
static int entrada_encerrada = 0;

/* ------------------------------------------------------------------ */
/* Leitura de entrada                                                  */
/* ------------------------------------------------------------------ */

static void descartar_resto_linha(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {
        /* descarta o excedente */
    }
}

static int ler_linha(char *destino, size_t tamanho)
{
    if (entrada_encerrada) {
        destino[0] = '\0';
        return 0;
    }

    if (fgets(destino, (int)tamanho, stdin) == NULL) {
        entrada_encerrada = 1;
        destino[0] = '\0';
        return 0;
    }

    size_t len = strlen(destino);
    if (len > 0 && destino[len - 1] == '\n') {
        destino[--len] = '\0';
        if (len > 0 && destino[len - 1] == '\r') {
            destino[--len] = '\0';
        }
    } else {
        descartar_resto_linha();
    }

    return 1;
}

static void mostrar_prompt(const char *rotulo)
{
    printf("%s", rotulo);
    fflush(stdout);
}

/*
 * Le um inteiro entre minimo e maximo.
 * Se o usuario apertar Enter e "padrao" estiver na faixa, usa o padrao;
 * caso contrario, exige um valor.
 * Retorna 0 somente no fim da entrada (EOF).
 */
static int ler_inteiro(const char *rotulo, int minimo, int maximo,
                       int padrao, int *saida)
{
    char buffer[TAM_ENTRADA];

    for (;;) {
        mostrar_prompt(rotulo);
        if (!ler_linha(buffer, sizeof buffer)) {
            return 0;
        }
        sanitizar_texto(buffer);

        if (buffer[0] == '\0') {
            if (padrao >= minimo && padrao <= maximo) {
                *saida = padrao;
                return 1;
            }
            printf("  Entrada obrigatoria.\n");
            continue;
        }

        char *fim = NULL;
        long valor = strtol(buffer, &fim, 10);

        if (fim != buffer && *fim == '\0'
            && valor >= minimo && valor <= maximo) {
            *saida = (int)valor;
            return 1;
        }

        printf("  Valor invalido. Digite um numero entre %d e %d.\n",
               minimo, maximo);
    }
}

/* permitir_vazio = 1 mantem o valor atual quando o usuario so aperta Enter */
static int ler_valor(const char *rotulo, double *saida, int permitir_vazio)
{
    char buffer[TAM_ENTRADA];

    for (;;) {
        mostrar_prompt(rotulo);
        if (!ler_linha(buffer, sizeof buffer)) {
            return 0;
        }
        sanitizar_texto(buffer);

        if (buffer[0] == '\0') {
            if (permitir_vazio) {
                return 1;
            }
            printf("  Valor obrigatorio.\n");
            continue;
        }

        for (char *p = buffer; *p != '\0'; p++) {
            if (*p == ',') {
                *p = '.';
            }
        }

        char *fim = NULL;
        errno = 0;
        double valor = strtod(buffer, &fim);

        if (errno == 0 && fim != buffer && *fim == '\0'
            && valor > 0.0 && valor < 1.0e12) {
            *saida = valor;
            return 1;
        }

        printf("  Valor invalido. Use apenas numeros, ex: 1250.90\n");
    }
}

/* obrigatorio = 1 nao aceita campo vazio */
static int ler_texto(const char *rotulo, char *destino, size_t tamanho,
                     int obrigatorio)
{
    for (;;) {
        mostrar_prompt(rotulo);
        if (!ler_linha(destino, tamanho)) {
            return 0;
        }
        sanitizar_texto(destino);

        if (!obrigatorio || destino[0] != '\0') {
            return 1;
        }
        printf("  Este campo nao pode ficar vazio.\n");
    }
}

static int obter_data_hoje(char *saida, size_t tamanho)
{
    time_t agora = time(NULL);
    if (agora == (time_t)-1) {
        return 0;
    }

    struct tm *info = localtime(&agora);
    if (info == NULL) {
        return 0;
    }

    if (strftime(saida, tamanho, "%d/%m/%Y", info) == 0) {
        return 0;
    }

    return data_valida(saida);
}

static int ler_data(const char *rotulo, char *destino, int permitir_vazio)
{
    char buffer[TAM_ENTRADA];
    char hoje[TAM_DATA];
    int tem_hoje = obter_data_hoje(hoje, sizeof hoje);

    for (;;) {
        if (tem_hoje) {
            printf("%s [Enter = %s]: ", rotulo, hoje);
        } else {
            mostrar_prompt(rotulo);
        }
        fflush(stdout);

        if (!ler_linha(buffer, sizeof buffer)) {
            return 0;
        }
        sanitizar_texto(buffer);

        if (buffer[0] == '\0') {
            if (permitir_vazio) {
                return 1;
            }
            if (tem_hoje) {
                snprintf(destino, TAM_DATA, "%s", hoje);
                return 1;
            }
            printf("  Data obrigatoria.\n");
            continue;
        }

        if (!data_valida(buffer)) {
            printf("  Data invalida. Use o formato DD/MM/AAAA.\n");
            continue;
        }

        snprintf(destino, TAM_DATA, "%s", buffer);
        return 1;
    }
}

static int ler_mes_ano(const char *rotulo, char *destino)
{
    char buffer[TAM_ENTRADA];

    for (;;) {
        mostrar_prompt(rotulo);
        if (!ler_linha(buffer, sizeof buffer)) {
            return 0;
        }
        sanitizar_texto(buffer);

        if (buffer[0] == '\0') {
            destino[0] = '\0';
            return 1;
        }

        if (strlen(buffer) == 7 && buffer[2] == '/'
            && isdigit((unsigned char)buffer[0])
            && isdigit((unsigned char)buffer[1])
            && isdigit((unsigned char)buffer[3])
            && isdigit((unsigned char)buffer[4])
            && isdigit((unsigned char)buffer[5])
            && isdigit((unsigned char)buffer[6])) {
            int mes = (buffer[0] - '0') * 10 + (buffer[1] - '0');
            if (mes >= 1 && mes <= 12) {
                snprintf(destino, TAM_MES_ANO, "%s", buffer);
                return 1;
            }
        }

        printf("  Periodo invalido. Use MM/AAAA, ex: 03/2026.\n");
    }
}

/* ------------------------------------------------------------------ */
/* Impressao                                                           */
/* ------------------------------------------------------------------ */

static void imprimir_cabecalho_tabela(void)
{
    printf("\n  %4s  %-7s  %-16s  %12s  %-10s  %s\n",
           "ID", "TIPO", "CATEGORIA", "VALOR", "DATA", "DESCRICAO");
    printf("  %s\n", "------------------------------------------------------"
                     "----------------------------------");
}

static void imprimir_lancamento(const Lancamento *l)
{
    char valor[32];
    formatar_moeda(l->valor, valor, sizeof valor);

    printf("  %4d  %-7s  %-16s  %12s  %-10s  %s\n",
           l->id, tipo_nome(l->tipo), l->categoria, valor, l->data,
           l->descricao);
}

static int salvar(const ListaLancamentos *lista, const char *caminho)
{
    StatusArquivo status = arquivo_salvar(caminho, lista);

    if (status != ARQ_OK) {
        printf("Erro ao gravar \"%s\": %s\n",
               caminho, arquivo_status_descricao(status));
        return -1;
    }

    return 0;
}

/* ------------------------------------------------------------------ */
/* Acoes do menu                                                       */
/* ------------------------------------------------------------------ */

static void acao_cadastrar(ListaLancamentos *lista, const char *caminho)
{
    printf("\n--- Novo lancamento ---\n");
    printf("  1 - Receita\n  2 - Despesa\n");

    int tipo = 0;
    if (!ler_inteiro("Tipo: ", 1, 2, -1, &tipo)) {
        return;
    }

    Lancamento novo;
    memset(&novo, 0, sizeof novo);
    novo.id = lista_proximo_id(lista);
    novo.tipo = (TipoLancamento)tipo;

    if (!ler_valor("Valor (ex: 1250.90): ", &novo.valor, 0)) {
        return;
    }
    if (!ler_texto("Categoria (ex: Alimentacao): ",
                   novo.categoria, TAM_CATEGORIA, 1)) {
        return;
    }
    if (!ler_texto("Descricao: ", novo.descricao, TAM_DESCRICAO, 1)) {
        return;
    }
    if (!ler_data("Data (DD/MM/AAAA): ", novo.data, 0)) {
        return;
    }

    if (lista_adicionar(lista, &novo) != 0) {
        printf("Erro: memoria insuficiente para adicionar o lancamento.\n");
        return;
    }

    if (salvar(lista, caminho) == 0) {
        printf("Lancamento #%d cadastrado com sucesso.\n", novo.id);
    }
}

static void acao_listar(const ListaLancamentos *lista)
{
    if (lista->qtd == 0) {
        printf("\nNenhum lancamento cadastrado ainda.\n");
        return;
    }

    printf("\n--- Filtros (Enter mantem o padrao) ---\n");
    printf("  0 - Todos\n  1 - Receitas\n  2 - Despesas\n");

    int tipo = 0;
    if (!ler_inteiro("Tipo [0]: ", 0, 2, 0, &tipo)) {
        return;
    }

    char categoria[TAM_CATEGORIA];
    if (!ler_texto("Categoria [todas]: ", categoria, TAM_CATEGORIA, 0)) {
        return;
    }

    char mes_ano[TAM_MES_ANO];
    if (!ler_mes_ano("Periodo MM/AAAA [todos]: ", mes_ano)) {
        return;
    }

    imprimir_cabecalho_tabela();

    int encontrados = 0;
    for (int i = 0; i < lista->qtd; i++) {
        const Lancamento *l = &lista->itens[i];
        if (!lancamento_corresponde(l, tipo, categoria, mes_ano)) {
            continue;
        }
        imprimir_lancamento(l);
        encontrados++;
    }

    if (encontrados == 0) {
        printf("\n  Nenhum lancamento corresponde ao filtro.\n");
        return;
    }

    printf("\n  %d lancamento(s) encontrado(s).\n", encontrados);
}

static void acao_editar(ListaLancamentos *lista, const char *caminho)
{
    if (lista->qtd == 0) {
        printf("\nNenhum lancamento cadastrado ainda.\n");
        return;
    }

    int id = 0;
    if (!ler_inteiro("ID do lancamento: ", 1, INT_MAX, -1, &id)) {
        return;
    }

    int indice = lista_indice_por_id(lista, id);
    if (indice < 0) {
        printf("Lancamento #%d nao encontrado.\n", id);
        return;
    }

    Lancamento *l = &lista->itens[indice];
    imprimir_cabecalho_tabela();
    imprimir_lancamento(l);

    printf("\nInforme os novos dados (Enter mantem o valor atual).\n");

    double valor = l->valor;
    if (!ler_valor("Novo valor: ", &valor, 1)) {
        return;
    }

    char buffer[TAM_DESCRICAO];

    if (!ler_texto("Nova categoria: ", buffer, TAM_CATEGORIA, 0)) {
        return;
    }
    if (buffer[0] != '\0') {
        snprintf(l->categoria, TAM_CATEGORIA, "%s", buffer);
    }

    if (!ler_texto("Nova descricao: ", buffer, TAM_DESCRICAO, 0)) {
        return;
    }
    if (buffer[0] != '\0') {
        snprintf(l->descricao, TAM_DESCRICAO, "%s", buffer);
    }

    char data[TAM_DATA];
    snprintf(data, sizeof data, "%s", l->data);
    if (!ler_data("Nova data: ", data, 1)) {
        return;
    }

    l->valor = valor;
    snprintf(l->data, TAM_DATA, "%s", data);

    if (salvar(lista, caminho) == 0) {
        printf("Lancamento #%d atualizado com sucesso.\n", l->id);
    }
}

static void acao_excluir(ListaLancamentos *lista, const char *caminho)
{
    if (lista->qtd == 0) {
        printf("\nNenhum lancamento cadastrado ainda.\n");
        return;
    }

    int id = 0;
    if (!ler_inteiro("ID do lancamento: ", 1, INT_MAX, -1, &id)) {
        return;
    }

    int indice = lista_indice_por_id(lista, id);
    if (indice < 0) {
        printf("Lancamento #%d nao encontrado.\n", id);
        return;
    }

    imprimir_cabecalho_tabela();
    imprimir_lancamento(&lista->itens[indice]);

    int confirmar = 0;
    if (!ler_inteiro("Confirmar exclusao? 1 = sim, 0 = nao [0]: ",
                     0, 1, 0, &confirmar)) {
        return;
    }
    if (confirmar != 1) {
        printf("Exclusao cancelada.\n");
        return;
    }

    if (lista_remover(lista, indice) != 0) {
        printf("Erro ao remover o lancamento.\n");
        return;
    }

    if (salvar(lista, caminho) == 0) {
        printf("Lancamento #%d excluido.\n", id);
    }
}

static void acao_resumo(const ListaLancamentos *lista)
{
    if (lista->qtd == 0) {
        printf("\nNenhum lancamento cadastrado ainda.\n");
        return;
    }

    Resumo resumo = calcular_resumo(lista);

    char receitas[32];
    char despesas[32];
    char saldo[32];
    formatar_moeda(resumo.total_receitas, receitas, sizeof receitas);
    formatar_moeda(resumo.total_despesas, despesas, sizeof despesas);
    formatar_moeda(calcular_saldo(&resumo), saldo, sizeof saldo);

    printf("\n--- Resumo financeiro ---\n");
    printf("  Receitas : %12s  (%d lancamento(s))\n",
           receitas, resumo.qtd_receitas);
    printf("  Despesas : %12s  (%d lancamento(s))\n",
           despesas, resumo.qtd_despesas);
    printf("  Saldo    : %12s\n", saldo);
    printf("  Total    : %d registro(s)\n", lista->qtd);
}

static void acao_categorias(const ListaLancamentos *lista)
{
    CategoriaTotal *grupos = NULL;
    int qtd_grupos = 0;

    if (agrupar_despesas_por_categoria(lista, &grupos, &qtd_grupos) != 0) {
        printf("Erro de memoria ao calcular as categorias.\n");
        return;
    }

    if (qtd_grupos == 0) {
        printf("\nNenhuma despesa registrada ainda.\n");
        free(grupos);
        return;
    }

    Resumo resumo = calcular_resumo(lista);

    printf("\n--- Despesas por categoria ---\n");
    printf("  %-18s  %12s  %6s  %s\n", "CATEGORIA", "TOTAL", "%", "QTD");

    for (int i = 0; i < qtd_grupos; i++) {
        char total[32];
        formatar_moeda(grupos[i].total, total, sizeof total);

        double percentual = (resumo.total_despesas > 0.0)
            ? (grupos[i].total / resumo.total_despesas) * 100.0
            : 0.0;

        printf("  %-18s  %12s  %5.1f%%  %d\n",
               grupos[i].categoria, total, percentual, grupos[i].qtd);
    }

    free(grupos);
}

/* ------------------------------------------------------------------ */
/* Laco principal                                                      */
/* ------------------------------------------------------------------ */

static void exibir_menu(void)
{
    printf("\n============ GERENCIADOR DE FINANCAS PESSOAIS ============\n");
    printf("  1 - Cadastrar lancamento\n");
    printf("  2 - Listar e filtrar\n");
    printf("  3 - Editar lancamento\n");
    printf("  4 - Excluir lancamento\n");
    printf("  5 - Resumo financeiro\n");
    printf("  6 - Despesas por categoria\n");
    printf("  0 - Sair\n");
    printf("==========================================================\n");
}

void ui_executar(const char *caminho)
{
    ListaLancamentos lista;
    lista_iniciar(&lista);

    arquivo_preparar_diretorio(caminho);

    int ignoradas = 0;
    StatusArquivo status = arquivo_carregar(caminho, &lista, &ignoradas);

    if (status != ARQ_OK) {
        fprintf(stderr, "Erro ao carregar \"%s\": %s\n",
                caminho, arquivo_status_descricao(status));
        fprintf(stderr,
                "O programa sera encerrado para nao sobrescrever dados existentes.\n");
        lista_liberar(&lista);
        return;
    }

    printf("Arquivo de dados: %s\n", caminho);
    printf("%d lancamento(s) carregado(s).\n", lista.qtd);

    if (ignoradas > 0) {
        printf("Atencao: %d linha(s) invalida(s) foram ignoradas.\n", ignoradas);
    }

    int opcao = -1;

    do {
        exibir_menu();
        if (!ler_inteiro("Opcao: ", 0, 6, -1, &opcao)) {
            break;
        }

        switch (opcao) {
            case 1: acao_cadastrar(&lista, caminho); break;
            case 2: acao_listar(&lista);             break;
            case 3: acao_editar(&lista, caminho);    break;
            case 4: acao_excluir(&lista, caminho);   break;
            case 5: acao_resumo(&lista);             break;
            case 6: acao_categorias(&lista);         break;
            case 0: break;
            default: printf("Opcao invalida.\n");    break;
        }
    } while (opcao != 0);

    lista_liberar(&lista);
    printf("\nMemoria liberada. Ate logo!\n");
}