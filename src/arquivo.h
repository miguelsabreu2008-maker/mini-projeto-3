#ifndef ARQUIVO_H
#define ARQUIVO_H

#include "financas.h"

#define ARQUIVO_PADRAO "dados/financas.csv"

typedef enum {
    ARQ_OK = 0,
    ARQ_ERRO_ABRIR,
    ARQ_ERRO_ESCREVER,
    ARQ_ERRO_MEMORIA
} StatusArquivo;

/* Cria a pasta de destino, se ainda nao existir (ex.: "dados"). */
void arquivo_preparar_diretorio(const char *caminho);

/*
 * Carrega o CSV para a lista.
 * Arquivo inexistente nao e erro: a lista fica vazia e retorna ARQ_OK.
 * *linhas_ignoradas recebe a quantidade de linhas malformadas descartadas.
 */
StatusArquivo arquivo_carregar(const char *caminho,
                               ListaLancamentos *lista,
                               int *linhas_ignoradas);

/* Grava de forma atomica: escreve em .tmp e renomeia no final. */
StatusArquivo arquivo_salvar(const char *caminho,
                             const ListaLancamentos *lista);

const char *arquivo_status_descricao(StatusArquivo status);

#endif /* ARQUIVO_H */