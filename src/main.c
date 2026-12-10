#include <stdio.h>

#include "arquivo.h"
#include "ui.h"

int main(int argc, char **argv)
{
    const char *caminho = (argc > 1) ? argv[1] : ARQUIVO_PADRAO;

    ui_executar(caminho);

    return 0;
}