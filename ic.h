//Intermediate Code (Three-Address Code) representation and generation
#ifndef IC_H
#define IC_H

#include "ast.h"
#include "snap_types.h"

// TAC instruction types
typedef enum {
    IC_BINOP,           // t = a op b
    IC_UNOP,            // t = op a
    IC_ASSIGN,          // x = y
    IC_FUNC_CALL,       // t = func(arg1, arg2, ...)
    IC_PRINT,           // print arg1, arg2, ...
    IC_SCAN,            // scan x
    IC_LABEL,           // label:
    IC_GOTO,            // goto label
    IC_IF_GOTO,         // if cond goto label
    IC_RETURN,          // return value
    IC_RETURN_VOID,     // return
} IcOpType;

// TAC instruction
typedef struct IcInstr {
    IcOpType op;
    char *result;       // destination (can be temp or var name)
    char *arg1;         // first operand or condition
    char *arg2;         // second operand
    char *label;        // for jumps, function calls
    int arg_count;      // for function calls
    char **args;        // for function calls and print
} IcInstr;

// TAC program (list of instructions)
typedef struct {
    IcInstr *instrs;
    int count;
    int capacity;
} IcProgram;

// Functions
void ic_reset(void);
IcProgram *ic_get_program(void);
void ic_generate(const AstNode *root);
void ic_print(void);
void ic_free(void);

#endif
