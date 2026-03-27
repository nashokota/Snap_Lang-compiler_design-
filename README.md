# SnapLang Compiler Project

This is a full baseline compiler for a custom language named **SnapLang**.
The syntax is intentionally easy for a course project.

## Language Identity (custom, not C)
- Program wrapper: `module <name> begin ... end`
- Declaration style: `let x : int <- 10;`
- Types: `int`, `dec`, `flag`, `text`, `glyph`, `void` (function return type)
- Boolean literals: `yes`, `no`
- I/O: `say(...)`, `scan(...)`
- Blocks: `begin ... end`
- Assignment operator: `<-`
- Functions:
  - Definition: `func add(a: int, b: int): int begin ... return ...; end`
  - Void definition: `func log(v: int): void begin ... return; end` (or omit `return;`)
  - Call: `add(1, 2)`
- For loops (custom range form): `for i from 1 to 10 begin ... end`
- While loops: `while (condition) begin ... end`
- If/Else statements: `if (condition) begin ... end else begin ... end`
- Ladder condition (switch-case): `ladder_condition (expr) begin check value: begin ... end alternate: begin ... end end`

## Compiler Components
- [parser.y](/e:/Coding/compiler/parser.y): Bison grammar + semantic actions + AST construction
- [lexer.l](/e:/Coding/compiler/lexer.l): Flex scanner for SnapLang tokens
- [sema.h](/e:/Coding/compiler/sema.h), [sema.c](/e:/Coding/compiler/sema.c): symbol table and type checks
- [ast.h](/e:/Coding/compiler/ast.h), [ast.c](/e:/Coding/compiler/ast.c): abstract syntax tree nodes and printer
- [main.c](/e:/Coding/compiler/main.c): compiler driver

## Build (Windows)
1. Run [build.bat](/e:/Coding/compiler/build.bat)

## Build (manual)
1. `win_bison -d parser.y` (or `bison -d parser.y`)
2. `flex lexer.l`
3. `gcc -Wall -Wextra -o snapc parser.tab.c lex.yy.c sema.c ast.c main.c`

## Architecture
This compiler follows a classic three-phase architecture:
1. **Lexical Analysis** (lexer.l): Tokenizes source text
2. **Syntax Analysis** (parser.y): Builds abstract syntax tree (AST) and performs semantic checks
3. **Semantic Analysis** (sema.c/sema.h): Type checking, scope management, symbol table

The compiler outputs the parsed AST structure for any valid program. Generated files (parser.tab.c, lex.yy.c, *.exe, *.o) are excluded via .gitignore.

## Test Inputs
- Valid baseline: [samples/ok.snap](/e:/Coding/compiler/samples/ok.snap)
- Valid functions+for: [samples/functions_and_for.snap](/e:/Coding/compiler/samples/functions_and_for.snap)
- Valid void functions: [samples/void_functions.snap](/e:/Coding/compiler/samples/void_functions.snap)
- Valid while loops: [samples/while_loops.snap](/e:/Coding/compiler/samples/while_loops.snap)
- Valid ladder_condition: [samples/ladder_condition.snap](/e:/Coding/compiler/samples/ladder_condition.snap)
- Advanced ladder_condition: [samples/ladder_advanced.snap](/e:/Coding/compiler/samples/ladder_advanced.snap)
- Semantic error demo: [samples/type_error.snap](/e:/Coding/compiler/samples/type_error.snap)
- Semantic checks demo: [samples/semantic_errors.snap](/e:/Coding/compiler/samples/semantic_errors.snap)

## Run
- `snapc samples/ok.snap`
- `snapc samples/functions_and_for.snap`
- `snapc samples/void_functions.snap`
- `snapc samples/while_loops.snap`
- `snapc samples/ladder_condition.snap`
- `snapc samples/ladder_advanced.snap`
- `snapc samples/type_error.snap`
- `snapc samples/semantic_errors.snap`
