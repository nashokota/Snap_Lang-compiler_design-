# SnapLang Compiler Project Guide

## Quick Start: Running Your Compiler

### Step 1: Build
```powershell
cd e:\Coding\compiler
.\build.bat
```
This generates `snapc.exe` (the compiler executable).

### Step 2: Run a Sample
```powershell
.\snapc.exe samples\ok.snap
```

### Step 3: Read the Output
The compiler outputs:
1. **Parse status**: `Parse and semantic checks succeeded.` or errors
2. **Abstract Syntax Tree (AST)**: Tree structure showing your program's structure

Example output:
```
Program(demo)
  Function(add)
    Param(a)
    Param(b)
    Return
      BinaryOp(+)
        Identifier(a)
        Identifier(b)
```

---

## Architecture Overview

### The Three Phases

```
Source Code (.snap)
    ↓
[1] LEXER (lexer.l)        → Tokenizes: if, while, func, <-, etc.
    ↓
[2] PARSER (parser.y)      → Builds AST + runs semantic analysis
    ↓
[3] SEMANTIC (sema.c)      → Type checking, symbol table, scope validation
    ↓
Output: AST Tree
```

### Key Files & Their Jobs

| File | Purpose |
|------|---------|
| `lexer.l` | **Tokenizer**: Converts text → tokens (IF, WHILE, IDENTIFIER, etc.) |
| `parser.y` | **Grammar + AST Builder**: Defines SnapLang syntax and builds tree |
| `sema.c/sema.h` | **Type Checker**: Validates types, manages scope, stores symbols |
| `ast.c/ast.h` | **AST Node Printer**: Represents and prints the syntax tree |
| `main.c` | **Driver**: Reads file, calls lexer/parser, prints output |
| `build.bat` | **Build Script**: Runs win_bison, flex, gcc in sequence |

---

## Sample Programs Explained

### 1. `ok.snap` — The Baseline
```snap
module demo begin
  func add(a: int, b: int): int begin
    return a + b;
  end

  let result: int <- add(2, 3);
  say(result);
end
```
**What it shows**: Functions, parameters, return statements, variable declarations, function calls

**Run it**: `.\snapc.exe samples\ok.snap`

### 2. `void_functions.snap` — Functions That Don't Return
```snap
func greet(name: text): void begin
  say(name);
end
```
**What it shows**: `void` return type, omitted return statements

### 3. `while_loops.snap` — Looping
```snap
let i: int <- 0;
while (i < 5) begin
  say(i);
  i += 1;
end
```
**What it shows**: While loops, compound assignment (`+=`), conditions

### 4. `ladder_condition.snap` — Switch-Case Style
```snap
ladder_condition (x) begin
  check 1: begin
    say("one");
  end
  check 2: begin
    say("two");
  end
  alternate: begin
    say("other");
  end
end
```
**What it shows**: Multi-branch conditionals (custom syntax, not traditional switch)

---

## How to Add a New Feature

### Recipe: 4-Step Process

This is the workflow for any new language feature (operator, statement, type, keyword, etc.).

#### **STEP 1: Add Lexer Token (lexer.l)**
If your feature needs a new keyword or symbol, add it to the lexer.

**Example**: Adding a `min()` built-in function keyword

In `lexer.l`, find the keywords section and add:
```bison
"min"                { return MIN; }
```

At the top, add to the token declarations:
```bison
%token MIN
```

#### **STEP 2: Add Parser Grammar (parser.y)**
Define how your feature is used syntactically.

**Example**: `min(a, b)` as a built-in expression

In `parser.y`, find the `expr` rule and add:
```bison
| MIN LPAREN expr COMMA expr RPAREN
    {
      AstNode *call = ast_new("FunctionCall", "min");
      ast_add_child(call, $3);  // first arg
      ast_add_child(call, $5);  // second arg
      $$ = (ExprValue) { TYPE_INT, call, "min(...)" };
    }
```

#### **STEP 3: Add Semantic Validation (sema.c)**
If your feature has type rules or scope checks, implement them.

**Example**: Validate that both args to `min()` are INT

In `sema.c`, add a helper function:
```c
void check_min_args(ExprValue arg1, ExprValue arg2) {
  if (arg1.type != TYPE_INT || arg2.type != TYPE_INT) {
    printf("Error: min() requires two int arguments\n");
  }
}
```

Call it from parser.y after creating the node.

#### **STEP 4: Test It**
Create a `.snap` file in `samples/` and run it.

**Example**: `samples\min_test.snap`
```snap
module mintest begin
  let a: int <- 5;
  let b: int <- 3;
  let result: int <- min(a, b);
  say(result);
end
```

**Run**: `.\snapc.exe samples\min_test.snap`

---

## Real Example: Adding `ABS` (Absolute Value)

Here's a complete walkthrough of adding a unary operator:

### 1️⃣ Lexer (lexer.l)
Add to keywords section:
```bison
"abs"                { return ABS; }
```

Add token declaration at top:
```bison
%token ABS
```

### 2️⃣ Parser (parser.y)
In the `unary_expr` rule, add:
```bison
| ABS expr
    {
      AstNode *call = ast_new("UnaryOp", "abs");
      ast_add_child(call, $2);
      $$ = (ExprValue) { TYPE_INT, call, "abs(...)" };
    }
```

### 3️⃣ Semantic (sema.c)
In `check_expr()`, add:
```c
if (expr->value && strcmp(expr->value, "abs") == 0) {
  // abs() requires int or dec
  if (child_expr.type != TYPE_INT && child_expr.type != TYPE_DEC) {
    printf("Error: abs() requires numeric type\n");
  }
}
```

### 4️⃣ Test File
Create `samples\abs_test.snap`:
```snap
module abstest begin
  let x: int <- -10;
  say(abs(x));
end
```

### 5️⃣ Build & Run
```powershell
.\build.bat
.\snapc.exe samples\abs_test.snap
```

---

## Showcase Ideas

### Basic Showcase
```powershell
# Show simple calculation
.\snapc.exe samples\ok.snap

# Show void functions
.\snapc.exe samples\void_functions.snap

# Show loops
.\snapc.exe samples\while_loops.snap

# Show switch-like logic
.\snapc.exe samples\ladder_condition.snap
```

### Advanced Showcase
Show error detection:
```powershell
# Show semantic error handling
.\snapc.exe samples\type_error.snap
.\snapc.exe samples\semantic_errors.snap
```

### Custom Showcase
Create `samples\showcase.snap`:
```snap
module showcase begin
  func fibonacci(n: int): int begin
    if (n <= 1) begin
      return n;
    end
    return fibonacci(n - 1) + fibonacci(n - 2);
  end

  let i: int <- 0;
  while (i < 10) begin
    say(fibonacci(i));
    i += 1;
  end
end
```

Then: `.\snapc.exe samples\showcase.snap`

---

## Adding a New Data Type

### Example: Add `char` type

1. **snap_types.h**: Add to `Type` enum
   ```c
   TYPE_CHAR,
   ```

2. **lexer.l**: Add keyword
   ```bison
   "char"               { return CHAR_T; }
   %token CHAR_T
   ```

3. **parser.y**: Add to type rule
   ```bison
   | CHAR_T { $$ = TYPE_CHAR; }
   ```

4. **sema.c**: Handle in type operations (if needed)

5. **Test**: Create sample using `char` variables

---

## Debugging Tips

### 1. Syntax Error?
Check the error message and look in `parser.y` for the rule that failed.

### 2. Type Error?
The error comes from `sema.c`. Find the `check_*` function and add debug output.

### 3. Crash on Build?
Usually a Bison grammar conflict. Run:
```powershell
win_bison -v parser.y
cat parser.output  # Shows conflicts
```

### 4. Want to see Parse Details?
Add `yydebug = 1;` in `main.c` before parsing (requires Bison debug mode recompile).

---

## File Organization

```
compiler/
├── lexer.l              ← Tokenizer rules
├── parser.y             ← Grammar + AST construction
├── sema.c/h             ← Type checker + symbol table
├── ast.c/h              ← AST node structure
├── main.c               ← Compiler driver
├── snap_types.h         ← Shared type definitions
├── build.bat            ← Windows build script
└── samples/
    ├── ok.snap
    ├── void_functions.snap
    ├── while_loops.snap
    ├── ladder_condition.snap
    └── ... (6 more test files)
```

---

## Common Tasks

| Task | How |
|------|-----|
| Add new keyword | Add to lexer.l (token + keyword) + parser.y (grammar rule) |
| Add new operator | Add to lexer.l + parser.y expression rules + sema.c type checks |
| Add new statement | Add keyword + grammar in parser.y + AST node for it |
| Add new type | Add to `Type` enum in snap_types.h + lexer keyword + parser rule |
| Check syntax of file | `.\snapc.exe yourfile.snap` |
| See AST structure | AST is printed automatically |
| Test type checking | Create `.snap` file with type mismatches, run compiler |

---

## Next Steps for Learning

1. **Run all samples**: `for ($f in ls samples\*.snap) { .\snapc.exe $f }`
2. **Add `max()` function**: Follow the min() example above
3. **Add `print_int()` built-in**: Like `say()` but type-specific
4. **Extend ladder_condition**: Allow default case without explicit `alternate:`
5. **Add array support**: Requires lexer token, parser grammar, semantic tracking, AST nodes

Good luck building! 🚀
