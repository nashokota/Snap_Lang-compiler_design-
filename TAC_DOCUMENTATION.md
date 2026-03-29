# Three-Address Code (TAC) Generator

## Overview
The SnapLang compiler now includes an Intermediate Code Generator that produces three-address code (TAC) from the Abstract Syntax Tree (AST). TAC is a simplified intermediate representation where complex operations are broken into simple instructions with at most three operands.

## Architecture

### Files Added
- `ic.h` – Header file defining TAC instruction types and API
- `ic.c` – Implementation of TAC generation from AST

### TAC Instruction Types
- **IC_BINOP**: `t1 = a op b` – Binary operations (arithmetic, comparison, logic)
- **IC_UNOP**: `t1 = op a` – Unary operations (negation, logical NOT)
- **IC_ASSIGN**: `x = y` – Variable assignment
- **IC_FUNC_CALL**: `t1 = call func(arg1, arg2, ...)` – Function calls
- **IC_PRINT**: `print(arg1, arg2, ...)` – Output statements
- **IC_SCAN**: `scan(x)` – Input statements
- **IC_LABEL**: `label:` – Jump target labels
- **IC_GOTO**: `goto label` – Unconditional jump
- **IC_IF_GOTO**: `if_not cond goto label` – Conditional jump (negated condition)
- **IC_RETURN**: `return value` – Return with value
- **IC_RETURN_VOID**: `return` – Return void

## How It Works

### Compilation Flow
1. **Lexical Analysis** (lexer.l) – Tokenizes source code
2. **Syntax Analysis** (parser.y) – Builds AST and performs semantic checks
3. **Semantic Analysis** (sema.c) – Type checking, symbol table, scope management
4. **TAC Generation** (ic.c) – Converts AST to three-address code
5. **Output** – Prints both AST and TAC

### TAC Generation Strategy

#### Expression Evaluation
- Each expression is decomposed into temporary variables
- Complex nested expressions use intermediate temps to break them down
- Example: `(a + b) * 2` becomes:
  ```
  t0 = a + b
  t1 = t0 * 2
  ```

#### Control Flow
- Labels are generated for loop and conditional targets
- Both `if` and `while` generate negated jump conditions (if_not)
- `for` loops are converted to while-loop equivalents with auto-increment
- Example for `while (x < 5) { ... }`:
  ```
  L0:
  t0 = x < 5
  if_not t0 goto L1
  ... body ...
  goto L0
  L1:
  ```

#### Statement Translation
- Declarations with initialization: `var = initial_value`
- Compound assignments: `x += expr` becomes `t = x + expr; x = t`
- Print/Scan: Direct translation to IC_PRINT / IC_SCAN

## Example Output

### Input Program
```snaplang
module demo begin
  let x : int <- 10;
  let y : int <- 0;
  y <- x + 5 * 2;
  while (x < 20) begin
    x <- x + 1;
  end
  say(x, y);
end
```

### TAC Output
```
=== THREE-ADDRESS CODE ===
  0: x = 10
  1: y = 0
  2: t0 = 5 * 2
  3: t1 = x + t0
  4: y = t1
  5: L0:
  6: t2 = x < 20
  7: if_not t2 goto L1
  8: t3 = x + 1
  9: x = t3
 10: goto L0
 11: L1:
 12: print(x, y)
```

## Integration with Build

The build script (build.bat) now compiles `ic.c`:
```batch
gcc -Wall -Wextra -o snapc parser.tab.c lex.yy.c sema.c ast.c ic.c main.c
```

TAC is automatically generated after successful parsing and semantic analysis.

## When TAC is Generated

- TAC is generated **only when**:
  - Parsing succeeds (no syntax errors)
  - **AND** semantic checks pass (no type/scope/redeclaration errors)
- TAC is **skipped for**:
  - Programs with syntax errors
  - Programs with semantic errors (but AST is still printed)

## Testing

Run showcase programs to see TAC in action:
```powershell
.\snapc.exe .\samples\showcase_02_operators.snap      # Operators
.\snapc.exe .\samples\showcase_05_control_flow.snap   # Loops
.\snapc.exe .\samples\showcase_06_ladder_condition.snap # Advanced
```

## Future Enhancements

Possible extensions to the TAC generator:
- Function call handling with call stacks
- Ladder_condition conversion (currently skipped)
- Constant folding optimization
- Dead code elimination
- Code backend (assembly or bytecode emission)
