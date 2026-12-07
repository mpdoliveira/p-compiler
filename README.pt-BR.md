🌐 [English](README.md) | **Português**

# Front-End de Compilador — Linguagem P

Trabalho prático da disciplina de **Compiladores** (UFSJ — Prof. Guilherme Silva), implementado em **C (C11)**, contemplando todas as fases do front-end de um compilador para a linguagem didática **P**.

## Fases Implementadas

1. **Análise Léxica (`src/lexer.c`, `src/token.c`):** lê o arquivo-fonte em linguagem P, reconhece palavras reservadas, identificadores, constantes (`int`, `float`, `char`), strings de formatação, operadores e delimitadores, gera o vetor de tokens (`lexema`, `tipo`, `linha`) e registra erros léxicos.
2. **Análise Sintática (`src/parser.c`):** parser descendente recursivo guiado pela gramática da linguagem P, consumindo o vetor de tokens e registrando erros sintáticos com recuperação.
3. **Tabela de Símbolos (`src/symbol_table.c`):** cria uma tabela de símbolos por função/escopo armazenando `name`, `datatype`, `is_param`, `pos_param`, `call_refs`, `ret_type` e registros de chamadas (`FunctionRegister`).
4. **Árvore de Sintaxe Abstrata — ASA (`src/ast.c`):** construída durante a análise sintática (uma ASA por função em estrutura global) com todos os 14 tipos de nós obrigatórios e relações pai/filho especificadas.
5. **Análise Semântica (`src/semantic.c`):** percorre a ASA de cada função após sua construção, verificando redeclarações (variáveis, parâmetros e funções), variáveis e funções não declaradas, declaração antes do uso e compatibilidade estrita de tipos (`int` com `int`, `float` com `float`, `char` com `char`) em expressões e comandos.

## Dependências

O projeto utiliza **apenas a biblioteca padrão C (C11)** — não há bibliotecas externas. É necessário apenas um compilador C (`gcc`) e `make`.

## Instalação e Execução no EndeavourOS (Arch Linux)

### 1. Instalar dependências

```bash
sudo pacman -Syu
sudo pacman -S --needed base-devel gcc make
```

### 2. Compilar o projeto

A partir da raiz do repositório, usando `make`:

```bash
make
```

O executável será gerado em `build/compiler`.

Alternativamente, é possível compilar diretamente com `gcc`:

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -Iinclude src/*.c -o build/compiler
```

Para limpar os arquivos compilados:

```bash
make clean
```

### 3. Executar o compilador

Passe o caminho do arquivo-fonte em linguagem P como argumento:

```bash
./build/compiler tests/test1.txt
```

## Saídas Geradas

A cada execução, o compilador gera cinco arquivos no diretório atual:

| Arquivo | Conteúdo |
| :--- | :--- |
| `tokens_saida.txt` | Vetor de tokens reconhecidos (na ordem de reconhecimento) e erros léxicos encontrados. |
| `erros_sintaticos.txt` | Erros sintáticos identificados pelo parser (vazio se não houver erros). |
| `erros_semanticos.txt` | Erros semânticos (redeclarações, variáveis/funções não declaradas, uso antes da declaração e incompatibilidade de tipos). |
| `tabelas_simbolos.txt` | Conteúdo completo da tabela de símbolos e `ret_type` de cada função, incluindo `FunctionRegister` em `call_refs`. |
| `asa_saida.txt` | Representação hierárquica e tipada da Árvore de Sintaxe Abstrata (ASA) de cada função. |

## Estrutura do Projeto

```text
.
├── include/          # Cabeçalhos (.h) das fases do compilador
├── src/              # Código-fonte (.c) do compilador
├── tests/            # Arquivos de entrada dos testes
│   └── outputs/      # Saídas geradas correspondentes a cada teste
├── Makefile
├── README.md
└── README.pt-BR.md
```

## Testes e Evidências de Funcionamento

Todos os testes realizados estão em `tests/` e suas respectivas saídas em `tests/outputs/<nome_do_teste>/`:

| Teste | O que exercita |
| :--- | :--- |
| `tests/test1.txt` | Exemplo 1 da especificação: função `soma`, parâmetros, retorno `int`, atribuição, chamada de função e `println`. |
| `tests/test2.txt` | Exemplo 2 da especificação: `calculadora`, `char`, `float`, `if`/`else if`, divisão e chamada com literal `char`. |
| `tests/test3.txt` | Exemplo 3 da especificação: `while`, operador relacional `<`, incremento e impressão. |
| `tests/test4_completo_valido.txt` | Cobertura completa de recursos válidos: `{}`, todos os operadores (`==`, `!=`, `<`, `<=`, `>`, `>=`, `+`, `-`, `*`, `/`), parênteses, `else`, múltiplas chamadas em `call_refs`, função `void` e chamada antecipada (forward call). |
| `tests/test5_erros_lexicos.txt` | Erros léxicos: símbolos inválidos (`@`, `#`, `!`), notação científica (`1e5`), `float` mal formado (`3.14.15`) e string não fechada. |
| `tests/test6_erros_sintaticos.txt` | Erros sintáticos: falta de `;`, tipo inválido, token inesperado no bloco (com recuperação), falta de `}` e código fora de função. |
| `tests/test7_erros_semanticos_declaracoes.txt` | Erros semânticos de escopo/declaração: redeclaração de variável, parâmetro e função; uso antes da declaração; variável/função não declarada; uso de nome de função como variável. |
| `tests/test8_erros_semanticos_tipos.txt` | Erros semânticos de tipos: operações aritméticas/relacionais incompatíveis, `char` em operador aritmético, atribuição incompatível, condição inválida em `if`/`while`, retorno incompatível ou em função `void`, aridade/tipo de argumentos em chamadas e `void` em `println`. |

Para reexecutar todos os testes no EndeavourOS/Linux:

```bash
make
for f in tests/test*.txt; do
    name=$(basename "$f" .txt)
    mkdir -p "tests/outputs/$name"
    (cd "tests/outputs/$name" && ../../../build/compiler "../../../$f")
done
```
