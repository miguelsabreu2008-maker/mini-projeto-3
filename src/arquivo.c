#include "arquivo.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <sys/stat.h>
#include <sys/types.h>

#ifdef _WIN32
#include <direct.h>
#endif

#define TAM_LINHA  512
#define NUM_CAMPOS    6   /* id;tipo;categoria;descricao;valor;data */
#define TAM_CAMINHO 1024

/* ------------------------------------------------------------------ */
/* Utilitarios internos                                                */
/* ------------------------------------------------------------------ */

static void remover_quebra(char *linha)
{
    size_t len = strlen(linha);
    while (len > 0 && (linha[len - 1] == '\n' || linha[len - 1] == '\r')) {
        linha[--len] = '\0';
    }
}

/*
 * Divide a linha em exatamente NUM_CAMPOS campos, preservando campos vazios
 * (por isso nao usamos strtok, que colapsa separadores consecutivos).
 * Retorna 1 em caso de sucesso.
 */
static int dividir_campos(char *linha, char *campos[NUM_CAMPOS])
{
    char *p = linha;

    for (int i = 0; i < NUM_CAMPOS - 1; i++) {
        char *sep = strchr(p, ';');
        if (sep == NULL) {
            return 0;
        }
        *sep = '\0';
        campos[i] = p;
        p = sep + 1;
    }

    campos[NUM_CAMPOS - 1] = p;

    return strchr(p, ';') == NULL;
}

/* Aceita "1234.56" e "1234,56" (formato que gravamos). */
static int converter_valor(const char *texto, double *saida)
{
    char buffer[64];
    size_t i = 0;

    for (; texto[i] != '\0' && i + 1 < sizeof buffer; i++) {
        buffer[i] = (texto[i] == ',') ? '.' : texto[i];
    }
    buffer[i] = '\0';

    if (i == 0) {
        return 0;
    }

    char *fim = NULL;
    errno = 0;
    double valor = strtod(buffer, &fim);

    if (errno != 0 || fim == buffer || *fim != '\0' || valor <= 0.0) {
        return 0;
    }

    *saida = valor;
    return 1;
}

static int converter_linha(char *linha, Lancamento *saida)
{
    char *campos[NUM_CAMPOS];
    if (!dividir_campos(linha, campos)) {
        return 0;
    }

    char *fim = NULL;

    long id = strtol(campos[0], &fim, 10);
    if (fim == campos[0] || *fim != '\0' || id <= 0) {
        return 0;
    }

    long tipo = strtol(campos[1], &fim, 10);
    if (fim == campos[1] || *fim != '\0') {
        return 0;
    }
    if (tipo != TIPO_RECEITA && tipo != TIPO_DESPESA) {
        return 0;
    }

    double valor = 0.0;
    if (!converter_valor(campos[4], &valor)) {
        return 0;
    }

    if (campos[2][0] == '\0' || !data_valida(campos[5])) {
        return 0;
    }

    saida->id = (int)id;
    saida->tipo = (TipoLancamento)tipo;
    snprintf(saida->categoria, TAM_CATEGORIA, "%s", campos[2]);
    snprintf(saida->descricao, TAM_DESCRICAO, "%s", campos[3]);
    saida->valor = valor;
    snprintf(saida->data, TAM_DATA, "%s", campos[5]);

    return 1;
}

/* ------------------------------------------------------------------ */
/* API publica                                                         */
/* ------------------------------------------------------------------ */

void arquivo_preparar_diretorio(const char *caminho)
{
    char copia[TAM_CAMINHO];
    if (snprintf(copia, sizeof copia, "%s", caminho) >= (int)sizeof copia) {
        return;
    }

    for (char *p = copia + 1; *p != '\0'; p++) {
        if (*p == '/' || *p == '\\') {
            char guardado = *p;
            *p = '\0';
#ifdef _WIN32
            _mkdir(copia);
#else
            mkdir(copia, 0755);
#endif
            *p = guardado;   /* erro (ex.: EEXIST) e ignorado de proposito */
        }
    }
}

StatusArquivo arquivo_carregar(const char *caminho,
                               ListaLancamentos *lista,
                               int *linhas_ignoradas)
{
    if (linhas_ignoradas != NULL) {
        *linhas_ignoradas = 0;
    }

    FILE *arquivo = fopen(caminho, "r");
    if (arquivo == NULL) {
        if (errno == ENOENT) {
            return ARQ_OK;   /* primeira execucao: ainda nao ha arquivo */
        }
        return ARQ_ERRO_ABRIR;
    }

    char linha[TAM_LINHA];
    int numero_linha = 0;

    while (fgets(linha, sizeof linha, arquivo) != NULL) {
        numero_linha++;
        remover_quebra(linha);

        if (linha[0] == '\0') {
            continue;
        }
        if (numero_linha == 1 && strncmp(linha, "id;tipo", 7) == 0) {
            continue;   /* cabecalho */
        }

        Lancamento lancamento;
        if (!converter_linha(linha, &lancamento)) {
            if (linhas_ignoradas != NULL) {
                (*linhas_ignoradas)++;
            }
            fprintf(stderr,
                    "Aviso: linha %d do arquivo e invalida e foi ignorada.\n",
                    numero_linha);
            continue;
        }

        if (lista_adicionar(lista, &lancamento) != 0) {
            fclose(arquivo);
            return ARQ_ERRO_MEMORIA;
        }
    }

    if (ferror(arquivo)) {
        fclose(arquivo);
        return ARQ_ERRO_ABRIR;
    }

    fclose(arquivo);
    return ARQ_OK;
}

StatusArquivo arquivo_salvar(const char *caminho,
                             const ListaLancamentos *lista)
{
    char temporario[TAM_CAMINHO + 4];
    if (snprintf(temporario, sizeof temporario, "%s.tmp", caminho)
        >= (int)sizeof temporario) {
        return ARQ_ERRO_ESCREVER;
    }

    FILE *arquivo = fopen(temporario, "w");
    if (arquivo == NULL) {
        return ARQ_ERRO_ABRIR;
    }

    if (fprintf(arquivo, "id;tipo;categoria;descricao;valor;data\n") < 0) {
        fclose(arquivo);
        remove(temporario);
        return ARQ_ERRO_ESCREVER;
    }

    for (int i = 0; i < lista->qtd; i++) {
        const Lancamento *l = &lista->itens[i];
        char valor[32];
        formatar_moeda(l->valor, valor, sizeof valor);

        int escritos = fprintf(arquivo, "%d;%d;%s;%s;%s;%s\n",
                               l->id,
                               (int)l->tipo,
                               l->categoria,
                               l->descricao,
                               valor,
                               l->data);

        if (escritos < 0) {
            fclose(arquivo);
            remove(temporario);
            return ARQ_ERRO_ESCREVER;
        }
    }

    if (fflush(arquivo) != 0 || fclose(arquivo) != 0) {
        remove(temporario);
        return ARQ_ERRO_ESCREVER;
    }

#ifdef _WIN32
    /* rename() no Windows nao sobrescreve: remove antes (atomicidade parcial) */
    remove(caminho);
#endif
    if (rename(temporario, caminho) != 0) {
        remove(temporario);
        return ARQ_ERRO_ESCREVER;
    }

    return ARQ_OK;
}

const char *arquivo_status_descricao(StatusArquivo status)
{
    switch (status) {
        case ARQ_OK:            return "operacao concluida";
        case ARQ_ERRO_ABRIR:    return "nao foi possivel abrir o arquivo";
        case ARQ_ERRO_ESCREVER: return "falha ao gravar o arquivo";
        case ARQ_ERRO_MEMORIA:  return "memoria insuficiente";
        default:                return "erro desconhecido";
    }
}