#ifndef FINANCAS_H
#define FINANCAS_H

#include <stddef.h>

#define TAM_CATEGORIA 64
#define TAM_DESCRICAO 128
#define TAM_DATA      11   /* "DD/MM/AAAA" + '\0' */
#define TAM_MES_ANO    8   /* "MM/AAAA"    + '\0' */

typedef enum {
    TIPO_RECEITA = 1,
    TIPO_DESPESA = 2
} TipoLancamento;

typedef struct {
    int            id;
    TipoLancamento tipo;
    char           categoria[TAM_CATEGORIA];
    char           descricao[TAM_DESCRICAO];
    double         valor;
    char           data[TAM_DATA];
} Lancamento;

/* Vetor dinamico de lancamentos */
typedef struct {
    Lancamento *itens;
    int         qtd;
    int         capacidade;
} ListaLancamentos;

typedef struct {
    double total_receitas;
    double total_despesas;
    int    qtd_receitas;
    int    qtd_despesas;
} Resumo;

typedef struct {
    char   categoria[TAM_CATEGORIA];
    double total;
    int    qtd;
} CategoriaTotal;

/* --- Vetor dinamico --- */
void lista_iniciar(ListaLancamentos *lista);
void lista_liberar(ListaLancamentos *lista);
int  lista_reservar(ListaLancamentos *lista, int nova_capacidade);
int  lista_adicionar(ListaLancamentos *lista, const Lancamento *item);
int  lista_remover(ListaLancamentos *lista, int indice);
int  lista_indice_por_id(const ListaLancamentos *lista, int id);
int  lista_proximo_id(const ListaLancamentos *lista);

/* --- Regras e utilidades --- */
int         data_valida(const char *data);
void        extrair_mes_ano(const char *data, char *saida);
const char *tipo_nome(TipoLancamento tipo);
void        sanitizar_texto(char *texto);
void        formatar_moeda(double valor, char *saida, size_t tamanho);

/* --- Consultas --- */
Resumo calcular_resumo(const ListaLancamentos *lista);
double calcular_saldo(const Resumo *resumo);
int    agrupar_despesas_por_categoria(const ListaLancamentos *lista,
                                      CategoriaTotal **saida,
                                      int *qtd_saida);
int    lancamento_corresponde(const Lancamento *lancamento,
                              int filtro_tipo,
                              const char *filtro_categoria,
                              const char *filtro_mes_ano);

#endif /* FINANCAS_H */