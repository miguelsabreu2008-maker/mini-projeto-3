# Gerenciador de Finanças Pessoais

Aplicação de linha de comando, escrita em C, para registrar e acompanhar receitas e
despesas pessoais. Todos os dados são persistidos em arquivo pelo próprio programa,
com validação de entrada, tratamento de erros e gravação atômica.

Repositório: https://github.com/miguelsabreu2008-maker/mini-projeto-3

---

## Integrantes

| Nome | Matrícula | GitHub |
|------|-----------|--------|
| `João Pedro de Paula Ribeiro` | `202603529` | `@Ribeiroyz` |
| `Miguel Silva Abreu` | `202601531` | `@miguelsabreu2008-maker` |

Disciplina: Introdução à Programação — Universidade Federal de Goiás (UFG)
Entrega: 3º Miniprojeto — Projeto Livre com Persistência de Dados em C

---

## Sobre o projeto

Muitas pessoas misturam gastos fixos, compras impulsivas, assinaturas e pagamentos
instantâneos sem enxergar o panorama real no fim do mês. Este projeto parte dessa
dificuldade prática: oferecer uma ferramenta simples, que roda no terminal, permite
registrar cada movimentação e responde rapidamente três perguntas — quanto entrou,
quanto saiu e com o quê.

A motivação para o formato é dupla. Primeiro, o problema é real e cotidiano, o que
torna a demonstração objetiva. Segundo, ele se encaixa com naturalidade nos conteúdos
da disciplina: registros agrupados em `struct`, vetor redimensionado dinamicamente
com `malloc`/`realloc`/`free` e persistência em arquivo com
`fopen`/`fprintf`/`fgets`/`fclose`.

O escopo foi mantido enxuto de propósito. A prioridade foi entregar um núcleo
completo e correto — cadastro, listagem com filtros, edição, exclusão, resumo e
agrupamento por categoria — em vez de muitas funcionalidades incompletas.

---

## Funcionalidades

- **Cadastrar lançamento**: registra uma receita ou despesa com valor, categoria,
  descrição e data. O `id` é gerado automaticamente.
- **Listar e filtrar**: exibe todos os lançamentos ou filtra por tipo
  (receita/despesa), por categoria e por período (`MM/AAAA`), combinando os filtros.
- **Editar lançamento**: localiza pelo `id` e permite alterar valor, categoria,
  descrição e data. Campos deixados em branco mantêm o valor atual.
- **Excluir lançamento**: localiza pelo `id`, mostra o registro e pede confirmação
  antes de remover.
- **Resumo financeiro**: total de receitas, total de despesas, saldo e quantidade de
  registros.
- **Despesas por categoria**: agrupa as despesas, soma cada categoria, calcula o
  percentual sobre o total e ordena do maior gasto para o menor.

### Tratamento de erros implementado

- Arquivo inexistente na primeira execução não é tratado como erro: a lista inicia
  vazia e o arquivo é criado na primeira gravação.
- Falha ao abrir, ler ou gravar o arquivo é reportada com mensagem específica.
- Linhas malformadas no arquivo são ignoradas, contadas e avisadas no terminal, sem
  interromper a execução.
- Entradas inválidas do usuário (número fora da faixa, data impossível, valor
  negativo, texto vazio) são rejeitadas e solicitadas novamente.
- Falha de alocação de memória é verificada em todas as operações com
  `malloc`/`realloc`, e toda a memória é liberada ao encerrar.

---

## Tecnologias

- **Linguagem C** (padrão `gnu11`), sem bibliotecas externas — apenas a biblioteca
  padrão e a chamada POSIX `mkdir`.
- **GCC** como compilador.
- **Make** para automatizar a compilação.
- **CSV** como formato de persistência.

Nenhuma dependência precisa ser instalada além do compilador.

---

## Estrutura do repositório

~~~
.
├── Makefile          Regras de compilação
├── .gitignore        Ignora o binário, objetos e o arquivo de dados local
├── src/
│   ├── main.c        Ponto de entrada: lê o caminho do arquivo e inicia a aplicação
│   ├── ui.c          Interface de terminal: menu, leitura e validação de entrada
│   ├── ui.h
│   ├── financas.c    Regras de negócio: struct, vetor dinâmico e consultas
│   ├── financas.h
│   ├── arquivo.c     Persistência: leitura e gravação do arquivo CSV
│   └── arquivo.h
└── dados/            Criado automaticamente na primeira execução
    └── financas.csv
~~~

A separação é intencional: `arquivo.c` não conhece menus e `ui.c` não abre arquivo
nenhum. A persistência funciona como um módulo independente, que recebe a lista em
memória e devolve o resultado da operação — o que mantém o requisito de persistência
isolado do restante da aplicação.

---

## Como compilar e executar

### Pré-requisitos

- GCC (ou Clang)
- Make (opcional)

No Ubuntu/Debian, caso falte algo:

~~~bash
sudo apt install build-essential
~~~

### Compilação com Make

Na raiz do projeto:

~~~bash
make
./financas
~~~

O binário `financas` é gerado na raiz.

### Compilação sem Make

~~~bash
gcc -std=gnu11 -Wall -Wextra -o financas src/*.c
./financas
~~~

### Limpeza dos artefatos de compilação

~~~bash
make clean
~~~

### Uso

O programa abre um menu numerado no terminal:

~~~
============ GERENCIADOR DE FINANCAS PESSOAIS ============
  1 - Cadastrar lancamento
  2 - Listar e filtrar
  3 - Editar lancamento
  4 - Excluir lancamento
  5 - Resumo financeiro
  6 - Despesas por categoria
  0 - Sair
==========================================================
~~~

O arquivo de dados padrão é `dados/financas.csv`. É possível apontar para outro
caminho, passando-o como argumento:

~~~bash
./financas /caminho/para/meus-dados.csv
~~~

Esse recurso é útil para testar sem alterar os dados principais.

> **Atenção:** execute o programa a partir da raiz do projeto. O caminho padrão é
> relativo ao diretório de execução, então rodar de dentro de `src/` cria
> `src/dados/`.

### Primeira execução

Na primeira execução ainda não existe arquivo. O programa cria a pasta `dados/`,
inicia com zero registros e grava o arquivo na primeira operação:

~~~bash
rm -rf dados
./financas
~~~

Saída esperada:

~~~
Arquivo de dados: dados/financas.csv
0 lancamento(s) carregado(s).
~~~

---

## Como funciona a persistência

### Onde os dados ficam

O arquivo é um **CSV** com separador `;` e vírgula como separador decimal, formato
que abre diretamente em planilhas em português. A primeira linha é o cabeçalho:

~~~
id;tipo;categoria;descricao;valor;data
1;2;Alimentacao;Mercado do mes;185,40;05/03/2026
2;1;Bolsa;Pagamento da monitoria;600,00;10/03/2026
~~~

| Campo | Tipo | Descrição |
|-------|------|-----------|
| `id` | inteiro | Identificador único, gerado automaticamente |
| `tipo` | inteiro | `1` = receita, `2` = despesa |
| `categoria` | texto | Categoria do lançamento |
| `descricao` | texto | Descrição livre |
| `valor` | decimal | Valor positivo, com vírgula decimal e duas casas |
| `data` | texto | Data no formato `DD/MM/AAAA` |

### Leitura

Ao iniciar, `arquivo_carregar` abre o arquivo com `fopen` em modo `"r"` e lê linha a
linha com `fgets`. Se o `fopen` falhar com `ENOENT`, isso significa apenas que é a
primeira execução: a lista permanece vazia e o programa segue normalmente. Qualquer
outro erro de abertura interrompe a inicialização, para não sobrescrever dados
existentes.

Cada linha é dividida em seis campos por uma função própria, que preserva campos
vazios (diferente de `strtok`, que colapsa separadores consecutivos). Em seguida os
campos são convertidos e validados: `id` inteiro positivo, `tipo` igual a 1 ou 2,
valor numérico maior que zero, categoria não vazia e data com dia, mês e ano
realmente válidos — incluindo 29 de fevereiro em ano bissexto. A linha de cabeçalho é
reconhecida e ignorada.

Linhas que não passam na validação são descartadas com aviso:

~~~
Aviso: linha 5 do arquivo e invalida e foi ignorada.
~~~

Um arquivo editado incorretamente, portanto, não derruba o programa.

Os registros válidos são inseridos em um **vetor dinâmico**. A capacidade inicial é
de 8 posições e dobra com `realloc` sempre que o vetor se enche, conforme a
quantidade de registros lidos. Isso evita reservar um limite fixo e permite crescer
conforme a necessidade real.

### Gravação

Toda gravação passa por `arquivo_salvar`, que **não escreve diretamente no arquivo
final**. O programa escreve primeiro em `dados/financas.csv.tmp`, campo a campo com
`fprintf`. Ao terminar, verifica o resultado de `fflush` e `fclose` e, só então,
renomeia o temporário para o nome definitivo com `rename`.

Essa estratégia protege os dados: se o programa for interrompido no meio da escrita,
o arquivo original continua íntegro e apenas o temporário fica órfão. Sem isso, uma
falha durante a gravação poderia deixar o CSV pela metade.

O programa trabalha com os dados em memória e regrava o arquivo completo após cada
operação de escrita (cadastro, edição e exclusão). Para o volume esperado em uso
pessoal isso é imperceptível, e mantém o código simples e previsível.

### Liberação de recursos

Cada função que abre arquivo fecha em todos os caminhos de saída, inclusive nos de
erro. A memória do vetor dinâmico e dos agrupamentos temporários é liberada com
`free`, e `lista_liberar` é chamada ao encerrar o programa pelo menu.

### Sobre a integração com outras linguagens

Nesta versão a aplicação é inteiramente em C, então não há camada externa: o módulo
de persistência é usado diretamente pela interface. A separação em `arquivo.c` foi
feita justamente para permitir a evolução descrita no edital — o módulo já não
depende de nada da interface e poderia ser exposto como executável de linha de
comando ou biblioteca para consumo por outra linguagem, sem reescrever a lógica.

---

## Vídeo de apresentação

`<inserir aqui o link do vídeo>`

Roteiro abordado no vídeo: ideia e motivação; finalidade e funcionalidades;
demonstração prática com cadastro, filtro e resumo; diferenciais e possibilidades de
evolução.

---

## Possíveis evoluções

- Teto de gasto por categoria, com aviso quando o limite é ultrapassado.
- Exportação de relatório consolidado por período.
- Formato binário com `fread`/`fwrite` como alternativa ao CSV.
- Suporte a campos entre aspas, para ida e volta segura pelo Excel.
- Camada gráfica ou web consumindo o módulo de persistência em C.