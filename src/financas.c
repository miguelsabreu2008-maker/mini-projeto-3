#include "financas.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CAPACIDADE_INICIAL 8

/* ------------------------------------------------------------------ */
/* Vetor dinamico                                                      */
/* ------------------------------------------------------------------ */

void lista_iniciar(ListaLancamentos *lista)
{
    lista->itens = NULL;
    lista->qtd = 0;
    lista->capacidade = 0;
}

void lista_liberar(ListaLancamentos *lista)
{
    free(lista->itens);
    lista->itens = NULL;
    lista->qtd = 0;
    lista->capacidade = 0;
}

int lista_reservar(ListaLancamentos *lista, int nova_capacidade)
{
    if (nova_capacidade <= lista->capacidade) {
        return 0;
    }

    Lancamento *novo = realloc(lista->itens,
                               (size_t)nova_capacidade * sizeof(Lancamento));
    if (novo == NULL) {
        return -1;   /* memoria insuficiente: vetor original segue intacto */
    }

    lista->itens = novo;
    lista->capacidade = nova_capacidade;
    return 0;
}

int lista_adicionar(ListaLancamentos *lista, const Lancamento *item)
{
    if (lista->qtd == lista->capacidade) {
        int nova = (lista->capacidade == 0)
                   ? CAPACIDADE_INICIAL
                   : lista->capacidade * 2;
        if (lista_reservar(lista, nova) != 0) {
            return -1;
        }
    }

    lista->itens[lista->qtd] = *item;
    lista->qtd++;
    return 0;
}

int lista_remover(ListaLancamentos *lista, int indice)
{
    if (indice < 0 || indice >= lista->qtd) {
        return -1;
    }

    int restantes = lista->qtd - indice - 1;
    if (restantes > 0) {
        memmove(&lista->itens[indice],
                &lista->itens[indice + 1],
                (size_t)restantes * sizeof(Lancamento));
    }

    lista->qtd--;
    return 0;
}

int lista_indice_por_id(const ListaLancamentos *lista, int id)
{
    for (int i = 0; i < lista->qtd; i++) {
        if (lista->itens[i].id == id) {
            return i;
        }
    }
    return -1;
}

int lista_proximo_id(const ListaLancamentos *lista)
{
    int maior = 0;
    for (int i = 0; i < lista->qtd; i++) {
        if (lista->itens[i].id > maior) {
            maior = lista->itens[i].id;
        }
    }
    return maior + 1;
}

/* ------------------------------------------------------------------ */
/* Validacao                                                           */
/* ------------------------------------------------------------------ */

int data_valida(const char *data)
{
    if (data == NULL || strlen(data) != 10) {
        return 0;
    }
    if (data[2] != '/' || data[5] != '/') {
        return 0;
    }
    for (int i = 0; i < 10; i++) {
        if (i == 2 || i == 5) {
            continue;
        }
        if (!isdigit((unsigned char)data[i])) {
            return 0;
        }
    }

    int dia = (data[0] - '0') * 10 + (data[1] - '0');
    int mes = (data[3] - '0') * 10 + (data[4] - '0');
    int ano = (data[6] - '0') * 1000 + (data[7] - '0') * 100
            + (data[8] - '0') * 10   + (data[9] - '0');

    if (mes < 1 || mes > 12 || ano < 1900 || ano > 2999) {
        return 0;
    }

    int dias_por_mes[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int bissexto = (ano % 4 == 0 && ano % 100 != 0) || (ano % 400 == 0);
    if (bissexto) {
        dias_por_mes[1] = 29;
    }

    return dia >= 1 && dia <= dias_por_mes[mes - 1];
}

void extrair_mes_ano(const char *data, char *saida)
{
    if (data == NULL || strlen(data) < 10) {
        saida[0] = '\0';
        return;
    }
    saida[0] = data[3];
    saida[1] = data[4];
    saida[2] = '/';
    saida[3] = data[6];
    saida[4] = data[7];
    saida[5] = data[8];
    saida[6] = data[9];
    saida[7] = '\0';
}

const char *tipo_nome(TipoLancamento tipo)
{
    return (tipo == TIPO_RECEITA) ? "Receita" : "Despesa";
}

void sanitizar_texto(char *texto)
{
    /* o CSV usa ';' como separador: o campo nao pode conter esse caractere */
    for (char *p = texto; *p != '\0'; p++) {
        if (*p == ';' || *p == '\r' || *p == '\n' || *p == '\t') {
            *p = ' ';
        }
    }

    size_t len = strlen(texto);
    while (len > 0 && isspace((unsigned char)texto[len - 1])) {
        texto[--len] = '\0';
    }

    size_t inicio = 0;
    while (texto[inicio] != '\0' && isspace((unsigned char)texto[inicio])) {
        inicio++;
    }
    if (inicio > 0) {
        memmove(texto, texto + inicio, strlen(texto + inicio) + 1);
    }
}

void formatar_moeda(double valor, char *saida, size_t tamanho)
{
    snprintf(saida, tamanho, "%.2f", valor);
    for (char *p = saida; *p != '\0'; p++) {
        if (*p == '.') {
            *p = ',';
        }
    }
}

/* ------------------------------------------------------------------ */
/* Consultas                                                           */
/* ------------------------------------------------------------------ */

Resumo calcular_resumo(const ListaLancamentos *lista)
{
    Resumo resumo = {0.0, 0.0, 0, 0};

    for (int i = 0; i < lista->qtd; i++) {
        const Lancamento *l = &lista->itens[i];
        if (l->tipo == TIPO_RECEITA) {
            resumo.total_receitas += l->valor;
            resumo.qtd_receitas++;
        } else {
            resumo.total_despesas += l->valor;
            resumo.qtd_despesas++;
        }
    }

    return resumo;
}

double calcular_saldo(const Resumo *resumo)
{
    return resumo->total_receitas - resumo->total_despesas;
}

static int comparar_categoria(const void *a, const void *b)
{
    const CategoriaTotal *x = (const CategoriaTotal *)a;
    const CategoriaTotal *y = (const CategoriaTotal *)b;

    if (x->total > y->total) return -1;   /* maior gasto primeiro */
    if (x->total < y->total) return  1;
    return strcmp(x->categoria, y->categoria);
}

int agrupar_despesas_por_categoria(const ListaLancamentos *lista,
                                   CategoriaTotal **saida,
                                   int *qtd_saida)
{
    *saida = NULL;
    *qtd_saida = 0;

    CategoriaTotal *grupos = NULL;
    int qtd = 0;
    int capacidade = 0;

    for (int i = 0; i < lista->qtd; i++) {
        const Lancamento *l = &lista->itens[i];
        if (l->tipo != TIPO_DESPESA) {
            continue;
        }

        int pos = -1;
        for (int j = 0; j < qtd; j++) {
            if (strcmp(grupos[j].categoria, l->categoria) == 0) {
                pos = j;
                break;
            }
        }

        if (pos < 0) {
            if (qtd == capacidade) {
                int nova = (capacidade == 0) ? 8 : capacidade * 2;
                CategoriaTotal *novo = realloc(grupos,
                                               (size_t)nova * sizeof(CategoriaTotal));
                if (novo == NULL) {
                    free(grupos);
                    return -1;
                }
                grupos = novo;
                capacidade = nova;
            }
            pos = qtd++;
            snprintf(grupos[pos].categoria, TAM_CATEGORIA, "%s", l->categoria);
            grupos[pos].total = 0.0;
            grupos[pos].qtd = 0;
        }

        grupos[pos].total += l->valor;
        grupos[pos].qtd++;
    }

    if (qtd > 0) {
        qsort(grupos, (size_t)qtd, sizeof(CategoriaTotal), comparar_categoria);
    }

    *saida = grupos;
    *qtd_saida = qtd;
    return 0;
}

static int iguais_sem_caixa(const char *a, const char *b)
{
    while (*a != '\0' && *b != '\0') {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) {
            return 0;
        }
        a++;
        b++;
    }
    return *a == '\0' && *b == '\0';
}

int lancamento_corresponde(const Lancamento *lancamento,
                           int filtro_tipo,
                           const char *filtro_categoria,
                           const char *filtro_mes_ano)
{
    if (filtro_tipo != 0 && (int)lancamento->tipo != filtro_tipo) {
        return 0;
    }

    if (filtro_categoria != NULL && filtro_categoria[0] != '\0'
        && !iguais_sem_caixa(lancamento->categoria, filtro_categoria)) {
        return 0;
    }

    if (filtro_mes_ano != NULL && filtro_mes_ano[0] != '\0') {
        char mes_ano[TAM_MES_ANO];
        extrair_mes_ano(lancamento->data, mes_ano);
        if (strcmp(mes_ano, filtro_mes_ano) != 0) {
            return 0;
        }
    }

    return 1;
}