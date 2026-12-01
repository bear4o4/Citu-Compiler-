# Citu Compiler

A hand-written compiler front-end for **Citu** — a small, Urdu-keyword programming language. Built as a university Compiler Construction project (Semester 7).

---

## Table of Contents

- [About Citu](#about-citu)
- [Language Reference](#language-reference)
- [Project Structure](#project-structure)
- [Compiler Pipeline](#compiler-pipeline)
- [Building](#building)
- [Usage](#usage)
- [Output Files](#output-files)
- [Sample Programs](#sample-programs)
- [Error Reporting](#error-reporting)
- [Phases](#phases)

---

## About Citu

Citu is a minimal, integer-only imperative language whose keywords are **Urdu transliterations**. It supports variables, integer arrays, while loops, if statements, arithmetic, relational comparisons, and print.

| Keyword  | Meaning              |
|----------|----------------------|
| `shro`   | Begin a block        |
| `khatam` | End a block          |
| `jabtak` | While loop           |
| `agar`   | If statement         |
| `mielo`  | Update / re-assign   |
| `likho`  | Print to output      |

---

## Language Reference

### Lexical Rules

| Token         | Pattern / Lexeme          | Description               |
|---------------|---------------------------|---------------------------|
| `SHRO`        | `shro`                    | Block start               |
| `KHATAM`      | `khatam`                  | Block end                 |
| `JABTAK`      | `jabtak`                  | While keyword             |
| `AGAR`        | `agar`                    | If keyword                |
| `MIELO`       | `mielo`                   | Update keyword            |
| `LIKHO`       | `likho`                   | Print keyword             |
| `ID`          | `[a-zA-Z_][a-zA-Z0-9_]*` | Identifier                |
| `NUMBER`      | `[0-9]+`                  | Integer literal           |
| `RELOP`       | `< > == <= >=`            | Relational operators      |
| `ASSIGN`      | `=`                       | Assignment                |
| `PLUS/MINUS`  | `+ -`                     | Additive operators        |
| `STAR/SLASH`  | `* /`                     | Multiplicative operators  |
| `LPAREN/RPAREN` | `( )`                   | Parentheses               |
| `LBRACKET/RBRACKET` | `[ ]`             | Array subscript           |
| `SEMI`        | `;`                       | Statement terminator      |

> Comments start with `#` and run to end of line. Whitespace is ignored.

### Grammar (CFG)

```
Program        → shro Block khatam EOF
Block          → Statement*
Statement      → AssignStmt ;
               | WhileStmt
               | IfStmt
               | PrintStmt ;
AssignStmt     → ID ( '[' Expr ']' )? '=' ( mielo '(' Expr ')' | Expr )
WhileStmt      → jabtak '(' Condition ')' shro Block khatam
IfStmt         → agar '(' Condition ')' shro Block khatam
PrintStmt      → likho '(' Expr ')'
Condition      → Expr RelOp Expr
Expr           → Term ( ('+' | '-') Term )*
Term           → Factor ( ('*' | '/') Factor )*
Factor         → '(' Expr ')'
               | ID '[' Expr ']'
               | ID
               | NUMBER
```

---

## Project Structure

```
Citu Compiler/
├── src/
│   ├── token.h                   # TokenType enum + Token struct
│   ├── lexer.h / lexer.cpp       # Lexer — hand-written DFA
│   ├── ast.h                     # AST node hierarchy
│   ├── symbol_table.h            # SymbolTable interface
│   ├── symbol_table_impl.cpp     # SymbolTable implementation
│   ├── parser.h / parser.cpp     # Recursive-descent LL parser
│   ├── semantic_analyzer.h       # SemanticAnalyzer interface
│   ├── semantic_analyzer.cpp     # SemanticAnalyzer implementation
│   ├── tac.h                     # Three-Address Code (TAC) structures
│   ├── tac_generator.h / .cpp    # Code Gen 1 (1-1): AST -> TAC
│   ├── tac_optimizer.h / .cpp    # Code Gen 2: TAC local & peephole optimizer
│   └── main.cpp                  # Entry point: full pipeline
│
├── doc/
│   ├── BSCS23177_Project Phase 1.docx
│   └── Citu Language Grammar.txt
│
├── output/
│   ├── Output of Lexer/                # <name>.citu.tokens.json
│   ├── Output of Parser/               # <name>.citu.ast.json
│   ├── Symbol Table File/              # <name>.citu.symtab.json
│   ├── Semantic Analysis/              # <name>.citu.semantic.json
│   ├── Intermediate Code/              # <name>.citu.tac + .tac.json
│   └── Optimized Intermediate Code/    # <name>.citu.opt.tac + .opt.tac.json
│
├── max.citu                      # Sample: find maximum in array
├── sum.citu                      # Sample: sum of array
├── even_numbers.citu             # Sample: count zeros in array
├── build.bat                     # One-click MSVC build script
└── README.md
```

---

## Compiler Pipeline

```
  source.citu
      │
      ▼
  ┌─────────┐    tokens.json
  │  Lexer  │ ──────────────────►  output/Output of Lexer/
  └────┬────┘
       │  token stream
       ▼
  ┌─────────┐    ast.json + symtab.json
  │ Parser  │ ──────────────────►  output/Output of Parser/
  └────┬────┘                      output/Symbol Table File/
       │  AST + SymbolTable
       ▼
  ┌──────────────────┐    semantic.json
  │ Semantic Analyzer│ ──────────────►  output/Semantic Analysis/
  └────┬─────────────┘
       │  validated AST
       ▼
  ┌──────────────────┐    .tac + .tac.json
  │  TAC Generator   │ ──────────────►  output/Intermediate Code/
  └────┬─────────────┘
       │  1-1 TAC
       ▼
  ┌──────────────────┐    .opt.tac + .opt.tac.json
  │  TAC Optimizer   │ ──────────────►  output/Optimized Intermediate Code/
  └──────────────────┘
```

---

## Building

### Requirements

- **Windows** with **Visual Studio 2022** (Community or higher)
- No external dependencies — standard C++17 only

### Build

Double-click `build.bat`, or run from a terminal:

```bat
cd "path\to\Citu Compiler"
build.bat
```

Output: `build\citu_compiler.exe`

> `build.bat` calls `VsDevCmd.bat` automatically — no manual environment setup needed.

---

## Usage

```bat
build\citu_compiler.exe <source.citu>
```

**Example:**

```bat
build\citu_compiler.exe max.citu
```

```
[Lexer]  Tokens written to: output\Output of Lexer\max.citu.tokens.json
[Parser] AST written to:    output\Output of Parser\max.citu.ast.json
[Parser] Symbol table written to: output\Symbol Table File\max.citu.symtab.json
[Semantic] Report written to: output\Semantic Analysis\max.citu.semantic.json
[CodeGen] TAC text written to:  output\Intermediate Code\max.citu.tac
[CodeGen] TAC JSON written to:  output\Intermediate Code\max.citu.tac.json
[CodeGen2] Optimized TAC text written to: output\Optimized Intermediate Code\max.citu.opt.tac
[CodeGen2] Optimized TAC JSON written to: output\Optimized Intermediate Code\max.citu.opt.tac.json

Compilation successful.
```

---

## Output Files

### 1. `tokens.json` — Lexer output

```json
{
  "source": "max.citu",
  "tokens": [
    { "type": "SHRO",   "lexeme": "shro", "line": 1, "column": 1 },
    { "type": "ID",     "lexeme": "max",  "line": 2, "column": 5 },
    { "type": "ASSIGN", "lexeme": "=",    "line": 2, "column": 9 },
    ...
    { "type": "END_OF_FILE", "lexeme": "", "line": 13, "column": 7 }
  ]
}
```

### 2. `ast.json` — Parser output

```json
{
  "source": "max.citu",
  "ast": {
    "node": "Program",
    "block": {
      "node": "Block",
      "statements": [
        {
          "node": "Assignment",
          "target": "max",
          "index": null,
          "value": { "node": "ArrayAccess", "arrayName": "a",
                     "index": { "node": "Number", "value": 0 } },
          "usesMielo": false
        },
        ...
      ]
    }
  }
}
```

### 3. `symtab.json` — Symbol Table output

```json
{
  "scopes": [
    {
      "level": 0,
      "symbols": [
        { "name": "max",  "kind": "VARIABLE", "type": "int",   "location": 0 },
        { "name": "i",    "kind": "VARIABLE", "type": "int",   "location": 1 },
        { "name": "size", "kind": "VARIABLE", "type": "int",   "location": 2 },
        { "name": "a",    "kind": "ARRAY",    "type": "int[]", "location": 3, "arraySize": 0 }
      ]
    }
  ]
}
```

### 4. `semantic.json` — Semantic Analyzer output

```json
{
  "source": "max.citu",
  "status": "PASSED",
  "errorCount": 0,
  "warningCount": 0,
  "errors": [],
  "warnings": []
}
```

**Possible statuses:** `PASSED` · `WARNINGS` · `ERRORS`

---

## Sample Programs

### `max.citu` — Find maximum element

```
shro
    max = a[0];
    i = 1;
    jabtak ( i < size )
    shro
        agar ( a[i] > max )
        shro
            max = a[i];
        khatam
        i = mielo (i + 1);
    khatam
    likho (max);
khatam
```

### `sum.citu` — Sum of array

```
shro
    sum = 0;
    i = 0;
    jabtak ( i < size )
    shro
        sum = mielo (sum + a[i]);
        i = mielo (i + 1);
    khatam
    likho (sum);
khatam
```

### `even_numbers.citu` — Count zeros in array

```
shro
    count = 0;
    i = 0;
    jabtak ( i < size )
    shro
        agar ( a[i] == 0 )
        shro
            count = mielo (count + 1);
        khatam
        i = mielo (i + 1);
    khatam
    likho (count);
khatam
```

---

## Error Reporting

### Lexer errors

```
[Lexer Error] Unexpected character '@' at line 2, col 7
```

### Parser errors

```
[Parser Error] Syntax error at line 4, col 9: expected 'SHRO' in WhileStatement body
               but found 'x' (ID)
```

### Semantic errors & warnings

| Code | Kind | Description |
|------|------|-------------|
| `USE_BEFORE_INIT` | ❌ Error | Variable used in expression before any assignment |
| `TYPE_MISMATCH` | ❌ Error | Array used without `[]`, or scalar used with `[]` |
| `DIV_BY_ZERO` | ⚠️ Warning | Literal `0` as right operand of `/` |
| `UNUSED_VAR` | ⚠️ Warning | Variable assigned but its value is never read |

**Example — USE_BEFORE_INIT:**
```
[Semantic] Report written to: output\Semantic Analysis\bad.citu.semantic.json

Semantic analysis FAILED — 1 error(s).
```
```json
{
  "status": "ERRORS",
  "errors": [
    {
      "code": "USE_BEFORE_INIT",
      "line": 2,
      "message": "Variable 'x' is used before it has been assigned a value"
    }
  ]
}
```

---

## Phases

| Phase | Status | Description |
|-------|--------|-------------|
| Phase 1 | ✅ Complete | Language design, grammar, data structures, intermediate file format spec |
| Phase 2 | ✅ Complete | Lexer + Parser → `tokens.json`, `ast.json`, `symtab.json` |
| Phase 3 | ✅ Complete | Semantic Analyzer → `semantic.json` |
| Phase 4 (Part 1) | ✅ Complete | Code Gen 1 (1-1) → `.tac` and `.tac.json` |
| Phase 4 (Part 2) | ✅ Complete | Code Gen 2 (Slightly Optimized) → `.opt.tac` and `.opt.tac.json` |

---

*Student ID: BSCS23177 · Compiler Construction · Semester 7*
