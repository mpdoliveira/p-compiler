🌐 **English** | [Português](README.pt-BR.md)

# Compiler Front-End — P Language

Compiler course project (UFSJ — Prof. Guilherme Silva) implemented in **C (C11)**, covering all front-end phases for the educational programming language **P**.

## Implemented Phases

1. **Lexical Analysis (`src/lexer.c`, `src/token.c`):** reads a P source file, recognizes reserved words, identifiers, literals (`int`, `float`, `char`), format strings, operators, and delimiters, builds the token vector (`lexeme`, `type`, `line`), and records lexical errors.
2. **Syntax Analysis (`src/parser.c`):** recursive-descent parser following the P language grammar, consuming the token vector and reporting syntax errors with recovery.
3. **Symbol Table (`src/symbol_table.c`):** builds one symbol table per function scope storing `name`, `datatype`, `is_param`, `pos_param`, `call_refs`, `ret_type`, and call records (`FunctionRegister`).
4. **Abstract Syntax Tree — AST/ASA (`src/ast.c`):** built during parsing (one AST per function in a global map) with all 14 mandatory node types and specified parent/child relationships.
5. **Semantic Analysis (`src/semantic.c`):** traverses each function's AST after construction, checking redeclarations (variables, parameters, and functions), undeclared variables and functions, declaration-before-use, and strict type compatibility (`int` with `int`, `float` with `float`, `char` with `char`) across expressions and statements.

## Dependencies

This project uses **only the standard C11 library** — no external libraries are required. You only need `gcc` and `make`.

## Installation and Execution on EndeavourOS (Arch Linux)

### 1. Install dependencies

```bash
sudo pacman -Syu
sudo pacman -S --needed base-devel gcc make
```

### 2. Build

From the repository root using `make`:

```bash
make
```

The binary will be created at `build/compiler`.

Alternatively, compile directly with `gcc`:

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -Iinclude src/*.c -o build/compiler
```

To remove build artifacts:

```bash
make clean
```

### 3. Run

Pass a P language source file as an argument:

```bash
./build/compiler tests/test1.txt
```

## Output Files

Each run generates five files in the current working directory:

| File | Contents |
| :--- | :--- |
| `tokens_saida.txt` | Vector of recognized tokens (in order) and any lexical errors. |
| `erros_sintaticos.txt` | Syntax errors detected by the parser (empty when valid). |
| `erros_semanticos.txt` | Semantic errors (redeclarations, undeclared symbols, use before declaration, and type incompatibilities). |
| `tabelas_simbolos.txt` | Full symbol table and `ret_type` for each function, including `FunctionRegister` entries in `call_refs`. |
| `asa_saida.txt` | Hierarchical, type-annotated Abstract Syntax Tree (ASA) for each function. |

## Project Layout

```text
.
├── include/          # Header files (.h) for all compiler phases
├── src/              # Source files (.c)
├── tests/            # Test input files
│   └── outputs/      # Generated outputs for each test case
├── Makefile
├── README.md
└── README.pt-BR.md
```

## Tests and Outputs

All test inputs live in `tests/` with their corresponding generated outputs in `tests/outputs/<test_name>/`:

| Test | Coverage |
| :--- | :--- |
| `tests/test1.txt` | Spec Example 1: `soma` function, parameters, `int` return, assignment, function call, and `println`. |
| `tests/test2.txt` | Spec Example 2: `calculadora`, `char`, `float`, `if`/`else if`, division, and `char` literal argument. |
| `tests/test3.txt` | Spec Example 3: `while`, `<` relational operator, increment, and printing. |
| `tests/test4_completo_valido.txt` | Full valid feature coverage: `{}`, all operators (`==`, `!=`, `<`, `<=`, `>`, `>=`, `+`, `-`, `*`, `/`), parentheses, `else`, multiple calls in `call_refs`, `void` function, and forward call. |
| `tests/test5_erros_lexicos.txt` | Lexical errors: invalid symbols (`@`, `#`, `!`), scientific notation (`1e5`), malformed `float` (`3.14.15`), and unclosed string. |
| `tests/test6_erros_sintaticos.txt` | Syntax errors: missing `;`, invalid type, unexpected token inside block (with recovery), missing `}`, and code outside functions. |
| `tests/test7_erros_semanticos_declaracoes.txt` | Scope/declaration semantic errors: redeclared variable/parameter/function, use before declaration, undeclared variable/function, and function name used as variable. |
| `tests/test8_erros_semanticos_tipos.txt` | Type semantic errors: incompatible arithmetic/relational ops, `char` in arithmetic op, incompatible assignment, invalid `if`/`while` condition, incompatible or `void` return, wrong call arity/argument types, and `void` in `println`. |

To re-run all tests on EndeavourOS/Linux:

```bash
make
for f in tests/test*.txt; do
    name=$(basename "$f" .txt)
    mkdir -p "tests/outputs/$name"
    (cd "tests/outputs/$name" && ../../../build/compiler "../../../$f")
done
```
