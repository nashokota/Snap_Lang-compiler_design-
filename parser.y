%define parse.error verbose

%code requires {
#include "sema.h"
#include "snap_types.h"
#include "ic.h"
}

%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ast.h"
#include "sema.h"
#include "snap_types.h"

int yylex(void);
void yyerror(const char *msg);
extern int yylineno;

static char *dup_text(const char *s) {
    size_t n = strlen(s);
    char *p = (char *)malloc(n + 1);
    if (!p) {
        fprintf(stderr, "out of memory\n");
        exit(1);
    }
    memcpy(p, s, n + 1);
    return p;
}

static ExprValue make_expr(Type t, AstNode *node, const char *repr) {
    ExprValue e;
    e.type = t;
    e.node = node;
    e.repr = repr ? dup_text(repr) : NULL;
    return e;
}

static void free_expr(ExprValue e) {
    if (e.repr) {
        free(e.repr);
    }
}

// helper to check if a type is numeric (int or dec), used for semantic checks in for loops and ladder conditions
static int is_numeric(Type t) {
    return t == TYPE_INT || t == TYPE_DEC;
}

//ast construction helpers that also handle semantic checks and memory management for expressions
static ExprValue make_binary_expr(const char *op, ExprValue a, ExprValue b, Type rt) {
    AstNode *n = ast_new("BinaryOp", op);
    ast_add_child(n, a.node);
    ast_add_child(n, b.node);
    free_expr(a);
    free_expr(b);
    return make_expr(rt, n, NULL);
}

static ExprValue make_unary_expr(const char *op, ExprValue a, Type rt) {
    AstNode *n = ast_new("UnaryOp", op);
    ast_add_child(n, a.node);
    free_expr(a);
    return make_expr(rt, n, NULL);
}

static void free_param_list(ParamList p) {
    int i;
    for (i = 0; i < p.count; ++i) {
        free(p.names[i]);
    }
}

static void free_arg_list(ArgList a) {
    int i;
    for (i = 0; i < a.count; ++i) {
        free_expr(a.items[i]);
    }
}

static AstNode *param_list_to_ast(ParamList p) {
    AstNode *head = NULL;
    int i;
    for (i = 0; i < p.count; ++i) {
        AstNode *param = ast_new("Param", p.names[i]);
        ast_add_child(param, ast_new("Type", type_name(p.types[i])));
        head = ast_append_sibling(head, param);
    }
    return head;
}

static AstNode *arg_list_to_ast(ArgList a) {
    AstNode *head = NULL;
    int i;
    for (i = 0; i < a.count; ++i) {
        head = ast_append_sibling(head, a.items[i].node);
    }
    return head;
}

static Type ladder_base_type_stack[256];
static int ladder_sp = 0;
%}

%union {
    int ival;
    double dval;
    char cval;
    char *sval;
    Type type;
    ExprValue expr;
    ParamList plist;
    ArgList alist;
    AstNode *node;
}

%token MODULE BEGIN_K END_K LET FUNC
%token INT_T DEC_T FLAG_T TEXT_T GLYPH_T VOID_T
%token IF ELSE WHILE FOR FROM TO
%token LADDER_CONDITION CHECK ALTERNATE
%token SAY SCAN RETURN_K

%token ASSIGN PLUSEQ MINUSEQ
%token PLUS MINUS STAR SLASH PERCENT
%token EQ NEQ LT GT LE GE
%token AND OR NOT
%token LPAREN RPAREN COLON SEMI COMMA

%token <sval> ID STRING_LIT
%token <ival> INT_LIT BOOL_LIT
%token <dval> DEC_LIT
%token <cval> CHAR_LIT

//type of semantic value each grammar symbol produces

%type <type> type_spec value_type_spec
%type <expr> expr func_call
%type <plist> opt_param_defs param_defs param_def
%type <alist> opt_arg_values arg_values

%type <node> top_list top_item function_def declaration statement
%type <node> block block_items block_item assignment
%type <node> io_stmt print_args read_args if_stmt else_opt while_stmt
%type <node> for_stmt ladder_condition_stmt ladder_cases ladder_case ladder_alternate_opt

%left OR    // lowest precedence, left-associative
%left AND
%left EQ NEQ
%left LT LE GT GE
%left PLUS MINUS
%left STAR SLASH PERCENT
%right NOT
%right UMINUS

%%

program
    : MODULE ID BEGIN_K
      {
          sema_enter_scope(); // global scope for module-level declarations and functions
      }
      top_list END_K    //  → many items (functions, statements, etc.)
      {
          AstNode *root = ast_new("Program", $2);
          sema_exit_scope();
          ast_add_child(root, $5);
          ast_set_root(root);
          if (sema_error_count() == 0) {
              printf("Parse and semantic checks succeeded.\n");
          } else {
              printf("Parse finished with %d semantic error(s).\n", sema_error_count());
          }
          printf("\n=== ABSTRACT SYNTAX TREE ===\n");
          ast_print(ast_get_root(), 0);
          free($2);
      }
    ;

top_list
    : top_list top_item
      {
          $$ = ast_append_sibling($1, $2);      //  Add items as siblings in AST
      }
    | /* empty */
      {
          $$ = NULL;
      }
    ;

top_item
    : declaration { $$ = $1; }
    | statement { $$ = $1; }
    | function_def { $$ = $1; }
    ;

function_def
    : FUNC ID LPAREN opt_param_defs RPAREN COLON type_spec      // → func add(a:int, b:int): int
      {
          int i;
          sema_declare_func($2, $7, $4.count, $4.types, yylineno);      // Store function info (name, return type, params)
          sema_enter_function($2, $7);
          sema_enter_scope();
          for (i = 0; i < $4.count; ++i) {
              sema_declare($4.names[i], $4.types[i], yylineno);     //  Declare parameters as local variables
          }
      }
      block
      {
          AstNode *fn = ast_new("Function", $2);
          AstNode *params = ast_new("Params", NULL);
          ast_add_child(params, param_list_to_ast($4));
          ast_add_child(fn, params);
          ast_add_child(fn, ast_new("ReturnType", type_name($7)));
          ast_add_child(fn, $9);    // attach body
          $$ = fn;
          sema_exit_scope();    // exit function scope
          sema_leave_function();
          free_param_list($4);
          free($2);
      }
    ;

opt_param_defs
    : param_defs { $$ = $1; }
    | /* empty */
      {
          $$.count = 0;
      }
    ;

param_defs
    : param_def
      {
          $$ = $1;
      }
    | param_defs COMMA param_def    // recursive parameter list
      {
          int i;
          $$ = $1;      // start with existing list
          for (i = 0; i < $3.count; ++i) {
              if ($$.count < MAX_PARAMS) {
                  $$.names[$$.count] = $3.names[i];  // pointer
                  $$.types[$$.count] = $3.types[i];
                  $$.count++;
              } else {
                  sema_report("too many function parameters", yylineno);
                  free($3.names[i]);        // avoid memory leak for this parameter name
              }
          }
      }
    ;

// single parameter definition, e.g. "a: int"
param_def
    : ID COLON value_type_spec
      {
          $$.count = 1;
          $$.names[0] = $1;
          $$.types[0] = $3;
      }
    ;

declaration
    : LET ID COLON value_type_spec SEMI
      {
          AstNode *n;
          sema_declare($2, $4, yylineno);       //  Register variable in current scope: name ($2), type ($4), at line yylineno.
          n = ast_new("VarDecl", $2);
          ast_add_child(n, ast_new("Type", type_name($4)));
          $$ = n;
          free($2);
      }
    | LET ID COLON value_type_spec ASSIGN expr SEMI
      {
          AstNode *n;
          sema_declare($2, $4, yylineno);
          // type check
          if (!sema_assignable($4, $6.type)) {
              sema_report("type mismatch in declaration initializer", yylineno);
          }
          n = ast_new("VarDeclInit", $2);
          ast_add_child(n, ast_new("Type", type_name($4)));
          ast_add_child(n, $6.node);
          $$ = n;
          free($2);
          free_expr($6);
      }
    ;

statement
    : assignment { $$ = $1; }
    | io_stmt { $$ = $1; }
    | if_stmt { $$ = $1; }
    | while_stmt { $$ = $1; }
    | for_stmt { $$ = $1; }
    | ladder_condition_stmt { $$ = $1; }
    | block { $$ = $1; }
    | func_call SEMI
      {
          AstNode *n = ast_new("CallStmt", NULL);
          ast_add_child(n, $1.node);
          $$ = n;
          free_expr($1);
      }
    | RETURN_K expr SEMI
      {
          AstNode *n = ast_new("Return", NULL);
          if (!sema_in_function()) {
              sema_report("return used outside function", yylineno);
          } else if (sema_current_return_type() == TYPE_VOID) {
              sema_report("void function cannot return a value", yylineno);
          } else if (!sema_assignable(sema_current_return_type(), $2.type)) {
              sema_report("return type mismatch", yylineno);
          }
          ast_add_child(n, $2.node);
          $$ = n;
          free_expr($2);
      }
    | RETURN_K SEMI
      {
          AstNode *n = ast_new("Return", NULL);
          if (!sema_in_function()) {
              sema_report("return used outside function", yylineno);
          } else if (sema_current_return_type() != TYPE_VOID) {
              sema_report("non-void function must return a value", yylineno);
          }
          $$ = n;
      }
    ;

block
    : BEGIN_K
      {
          sema_enter_scope();
      }
      block_items END_K
      {
          AstNode *n = ast_new("Block", NULL);
          sema_exit_scope();
          ast_add_child(n, $3);
          $$ = n;
      }
    ;

block_items
    : block_items block_item
      {
          $$ = ast_append_sibling($1, $2);
      }
    | /* empty */
      {
          $$ = NULL;
      }
    ;

block_item
    : declaration { $$ = $1; }
    | statement { $$ = $1; }
    ;

assignment
    : ID ASSIGN expr SEMI
      {
          AstNode *n;
          Type lhs = sema_lookup($1, yylineno);
          if (!sema_assignable(lhs, $3.type)) {
              sema_report("type mismatch in assignment", yylineno);
          }
          n = ast_new("Assign", $1);
          ast_add_child(n, $3.node);    //expression subtree.
          $$ = n;
          free($1);
          free_expr($3);
      }
    | ID PLUSEQ expr SEMI
      {
          AstNode *n;
          Type lhs = sema_lookup($1, yylineno);
          //    Arithmetic type check: Can lhs and expr be added.... (e.g., int + int ✓, int + text ✗)
          if (sema_arith_result(lhs, $3.type) == TYPE_ERROR) {
              sema_report("invalid operand types for +=", yylineno);
          }
          n = ast_new("PlusAssign", $1);
          ast_add_child(n, $3.node);
          $$ = n;
          free($1);
          free_expr($3);
      }
    | ID MINUSEQ expr SEMI
      {
          AstNode *n;
          Type lhs = sema_lookup($1, yylineno);
          if (sema_arith_result(lhs, $3.type) == TYPE_ERROR) {
              sema_report("invalid operand types for -=", yylineno);
          }
          n = ast_new("MinusAssign", $1);
          ast_add_child(n, $3.node);
          $$ = n;
          free($1);
          free_expr($3);
      }
    ;

io_stmt
    : SAY LPAREN print_args RPAREN SEMI
      {
          AstNode *n = ast_new("Say", NULL);
          ast_add_child(n, $3);
          $$ = n;
      }
    | SCAN LPAREN read_args RPAREN SEMI
      {
          AstNode *n = ast_new("Scan", NULL);
          ast_add_child(n, $3);
          $$ = n;
      }
    ;

print_args
    : expr
      {
          $$ = $1.node;
          free_expr($1);
      }
    | print_args COMMA expr
      {
          $$ = ast_append_sibling($1, $3.node);
          free_expr($3);
      }
    ;

read_args
    : ID
      {
          sema_lookup($1, yylineno);
          $$ = ast_new("Identifier", $1);
          free($1);
      }
    | read_args COMMA ID
      {
          sema_lookup($3, yylineno);
          $$ = ast_append_sibling($1, ast_new("Identifier", $3));
          free($3);
      }
    ;

if_stmt
    : IF
      {
          $<ival>$ = yylineno;
      }
      LPAREN expr RPAREN block else_opt
      {
          AstNode *n = ast_new("If", NULL);
          // condition must be flag type ( if(x > 0) { ... } is valid, but if(x + 1) { ... } is not)
          if ($4.type != TYPE_FLAG && $4.type != TYPE_ERROR) {
              sema_report("if condition must be flag", $<ival>2);
          }
          ast_add_child(n, $4.node);
          ast_add_child(n, $6);
          if ($7) { // else block is optional
              ast_add_child(n, $7);
          }
          $$ = n;
          free_expr($4);
      }
    ;

else_opt
    : ELSE block
      {
          AstNode *n = ast_new("Else", NULL);
          ast_add_child(n, $2);
          $$ = n;
      }
    | /* empty */
      {
          $$ = NULL;
      }
    ;

while_stmt
    : WHILE LPAREN expr RPAREN block
      {
          AstNode *n = ast_new("While", NULL);
          if ($3.type != TYPE_FLAG && $3.type != TYPE_ERROR) {
              sema_report("while condition must be flag", yylineno);
          }
          ast_add_child(n, $3.node);
          ast_add_child(n, $5);
          $$ = n;
          free_expr($3);
      }
    ;

for_stmt
    : FOR ID FROM expr TO expr block
      {
          AstNode *n;
          Type iter_t = sema_lookup($2, yylineno);  //  Lookup loop variable's declared type ($2 = identifier name)
          if (!is_numeric(iter_t)) {
              sema_report("for loop variable must be numeric", yylineno);
          }
          if (!is_numeric($4.type) || !is_numeric($6.type)) {   //  Start ($4) and end ($6) values must be numeric
              sema_report("for range bounds must be numeric", yylineno);
          }
          if (!sema_assignable(iter_t, $4.type)) {  //  error: for i:int from 3.14 to 10
              sema_report("for start value type mismatch", yylineno);
          }
          n = ast_new("For", $2);
          ast_add_child(n, $4.node);
          ast_add_child(n, $6.node);
          ast_add_child(n, $7); // loop body
          $$ = n;
          free($2);
          free_expr($4);
          free_expr($6);
      }
    ;

ladder_condition_stmt
    : LADDER_CONDITION LPAREN expr RPAREN
      {
          //a stack cz Supports nested ladder_condition statements—each gets its own base type.
          ladder_base_type_stack[ladder_sp] = $3.type;
          ladder_sp++;
      }
      BEGIN_K ladder_cases ladder_alternate_opt END_K
      {
          AstNode *n = ast_new("LadderCondition", NULL);
          ast_add_child(n, $3.node);    // base condition expression
          ast_add_child(n, $7);         // attach list of 'check' cases
          //Attach optional alternate (default) case if it exists
          if ($8) {
              ast_add_child(n, $8);
          }
          $$ = n;
          ladder_sp--;
          free_expr($3);    //Free ExprValue wrapper, but keep the node since it's now part of the AST.
      }
    ;

ladder_cases
    : ladder_cases ladder_case
      {
          $$ = ast_append_sibling($1, $2);
      }
    | ladder_case
      {
          $$ = $1;
      }
    ;

ladder_case
    : CHECK expr COLON block
      {
          AstNode *n = ast_new("Check", NULL);
          if (sema_compare_result(ladder_base_type_stack[ladder_sp - 1], $2.type) == TYPE_ERROR &&
              !(is_numeric(ladder_base_type_stack[ladder_sp - 1]) && is_numeric($2.type))) {
              sema_report("ladder_condition: incompatible case type", yylineno);
          }
          ast_add_child(n, $2.node);    //Case value expr ($2)
          ast_add_child(n, $4);        //Case body block ($4)
          $$ = n;
          free_expr($2);
      }
    ;

ladder_alternate_opt
    : ALTERNATE COLON block
      {
          AstNode *n = ast_new("Alternate", NULL);
          ast_add_child(n, $3);
          $$ = n;
      }
    | /* empty */
      {
          $$ = NULL;
      }
    ;

func_call
    : ID LPAREN opt_arg_values RPAREN
      {
          const FuncInfo *fn = sema_lookup_func($1, yylineno);
          Type rt = TYPE_ERROR;     // default if lookup fails
          AstNode *n = ast_new("Call", $1);
          int i;
          if (fn) {
              rt = fn->return_type;
              if (fn->param_count != $3.count) {
                  sema_report("function argument count mismatch", yylineno);
                  rt = TYPE_ERROR;
              } else {
                  for (i = 0; i < $3.count; ++i) {
                      if (!sema_assignable(fn->param_types[i], $3.items[i].type)) {
                          sema_report("function argument type mismatch", yylineno);
                          rt = TYPE_ERROR;
                      }
                  }
              }
          }
          ast_add_child(n, arg_list_to_ast($3));    // Convert ArgList struct → AST nodes + attach as children to Call node
          $$ = make_expr(rt, n, NULL);
          free_arg_list($3);
          free($1);
      }
    ;

opt_arg_values
    : arg_values { $$ = $1; }
    | /* empty */
      {
          $$.count = 0;
      }
    ;

arg_values
    : expr
      {
          $$.count = 1;
          $$.items[0] = $1;
      }
    | arg_values COMMA expr
      {
          $$ = $1;
          if ($$.count < MAX_PARAMS) {
              $$.items[$$.count] = $3;
              $$.count++;
          } else {
              sema_report("too many function arguments", yylineno);
              free_expr($3);
          }
      }
    ;

// function return type
type_spec
    : INT_T   { $$ = TYPE_INT; }
    | DEC_T   { $$ = TYPE_DEC; }
    | FLAG_T  { $$ = TYPE_FLAG; }
    | TEXT_T  { $$ = TYPE_TEXT; }
    | GLYPH_T { $$ = TYPE_GLYPH; }
    | VOID_T  { $$ = TYPE_VOID; }
    ;
// Value Type Specifications - Excludes VOID since variables and parameters cannot be void type
value_type_spec
    : INT_T   { $$ = TYPE_INT; }
    | DEC_T   { $$ = TYPE_DEC; }
    | FLAG_T  { $$ = TYPE_FLAG; }
    | TEXT_T  { $$ = TYPE_TEXT; }
    | GLYPH_T { $$ = TYPE_GLYPH; }
    ;

expr
    : expr PLUS expr
      {
          Type rt = sema_arith_result($1.type, $3.type);
          if (rt == TYPE_ERROR) {
              sema_report("invalid operands for +", yylineno);
          }
          $$ = make_binary_expr("+", $1, $3, rt);
      }
    | expr MINUS expr
      {
          Type rt = sema_arith_result($1.type, $3.type);
          if (rt == TYPE_ERROR) {
              sema_report("invalid operands for -", yylineno);
          }
          $$ = make_binary_expr("-", $1, $3, rt);
      }
    | expr STAR expr
      {
          Type rt = sema_arith_result($1.type, $3.type);
          if (rt == TYPE_ERROR) {
              sema_report("invalid operands for *", yylineno);
          }
          $$ = make_binary_expr("*", $1, $3, rt);
      }
    | expr SLASH expr
      {
          Type rt = sema_arith_result($1.type, $3.type);
          if (rt == TYPE_ERROR) {
              sema_report("invalid operands for /", yylineno);
          }
          $$ = make_binary_expr("/", $1, $3, rt);
      }
    | expr PERCENT expr
      {
          Type rt = sema_arith_result($1.type, $3.type);
          if (rt == TYPE_ERROR) {
              sema_report("invalid operands for %", yylineno);
          }
          $$ = make_binary_expr("%", $1, $3, rt);
      }
    | expr EQ expr
      {
          Type rt = sema_compare_result($1.type, $3.type);
          if (rt == TYPE_ERROR) {
              sema_report("invalid operands for ==", yylineno);
          }
          $$ = make_binary_expr("==", $1, $3, rt);
      }
    | expr NEQ expr
      {
          Type rt = sema_compare_result($1.type, $3.type);
          if (rt == TYPE_ERROR) {
              sema_report("invalid operands for !=", yylineno);
          }
          $$ = make_binary_expr("!=", $1, $3, rt);
      }
    | expr LT expr
      {
          Type rt = sema_compare_result($1.type, $3.type);
          if (rt == TYPE_ERROR) {
              sema_report("invalid operands for <", yylineno);
          }
          $$ = make_binary_expr("<", $1, $3, rt);
      }
    | expr LE expr
      {
          Type rt = sema_compare_result($1.type, $3.type);
          if (rt == TYPE_ERROR) {
              sema_report("invalid operands for <=", yylineno);
          }
          $$ = make_binary_expr("<=", $1, $3, rt);
      }
    | expr GT expr
      {
          Type rt = sema_compare_result($1.type, $3.type);
          if (rt == TYPE_ERROR) {
              sema_report("invalid operands for >", yylineno);
          }
          $$ = make_binary_expr(">", $1, $3, rt);
      }
    | expr GE expr
      {
          Type rt = sema_compare_result($1.type, $3.type);
          if (rt == TYPE_ERROR) {
              sema_report("invalid operands for >=", yylineno);
          }
          $$ = make_binary_expr(">=", $1, $3, rt);
      }
    | expr AND expr
      {
          Type rt = sema_logic_result($1.type, $3.type);
          if (rt == TYPE_ERROR) {
              sema_report("invalid operands for &&", yylineno);
          }
          $$ = make_binary_expr("&&", $1, $3, rt);
      }
    | expr OR expr
      {
          Type rt = sema_logic_result($1.type, $3.type);
          if (rt == TYPE_ERROR) {
              sema_report("invalid operands for ||", yylineno);
          }
          $$ = make_binary_expr("||", $1, $3, rt);
      }
    | NOT expr
      {
          Type rt = sema_unary_not($2.type);
          if (rt == TYPE_ERROR) {
              sema_report("invalid operand for !", yylineno);
          }
          $$ = make_unary_expr("!", $2, rt);
      }
    | MINUS expr %prec UMINUS       // gives unary ' - ' higher precedence than binary5
      {
          Type rt = sema_unary_minus($2.type);
          if (rt == TYPE_ERROR) {
              sema_report("invalid operand for unary -", yylineno);
          }
          $$ = make_unary_expr("-", $2, rt);
      }
    | LPAREN expr RPAREN
      {
          $$ = $2;
      }
    | func_call
      {
          $$ = $1;
      }
    | ID
      {
          Type t = sema_lookup($1, yylineno);       //  Lookup variable in symbol table → get its declared type
          $$ = make_expr(t, ast_new("Identifier", $1), $1);
          free($1);
      }
    | INT_LIT
      {
          //Convert int to string for AST storage + set type TYPE_INT
          char buf[64];
          snprintf(buf, sizeof(buf), "%d", $1);
          $$ = make_expr(TYPE_INT, ast_new("IntLiteral", buf), buf);
      }
    | DEC_LIT
      {
          char buf[64];
          snprintf(buf, sizeof(buf), "%g", $1);
          $$ = make_expr(TYPE_DEC, ast_new("DecLiteral", buf), buf);
      }
    | STRING_LIT
      {
          $$ = make_expr(TYPE_TEXT, ast_new("StringLiteral", $1), $1);
          free($1);
      }
    | CHAR_LIT
      {
          char buf[16];
          snprintf(buf, sizeof(buf), "'%c'", $1);
          $$ = make_expr(TYPE_GLYPH, ast_new("CharLiteral", buf), buf);
      }
    | BOOL_LIT
      {
          const char *txt = $1 ? "yes" : "no";
          $$ = make_expr(TYPE_FLAG, ast_new("BoolLiteral", txt), txt);
      }
    ;

%%

void yyerror(const char *msg) {
    //Standard Error stream: Ensures error messages appear separately from normal program output.
    fprintf(stderr, "[parse] line %d: %s\n", yylineno, msg);
}
