//Intermediate Code (Three-Address Code) generation from AST
#include "ic.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_INSTRUCTIONS 4096
#define MAX_TEMPS 1024
#define TEMP_BUF_SIZE 32

static IcProgram g_ic_program = {0};
static int g_temp_count = 0;
static int g_label_count = 0;

// Helper: generate unique temp variable name
static char *new_temp(void) {
    static char buf[TEMP_BUF_SIZE];
    snprintf(buf, sizeof(buf), "t%d", g_temp_count++);
    char *result = (char *)malloc(strlen(buf) + 1);
    strcpy(result, buf);
    return result;
}

// Helper: generate unique label
static char *new_label(void) {
    static char buf[TEMP_BUF_SIZE];
    snprintf(buf, sizeof(buf), "L%d", g_label_count++);
    char *result = (char *)malloc(strlen(buf) + 1);
    strcpy(result, buf);
    return result;
}

// Helper: duplicate string
static char *dup_str(const char *s) {
    if (!s) return NULL;
    char *result = (char *)malloc(strlen(s) + 1);
    strcpy(result, s);
    return result;
}

// Helper: emit instruction
static void ic_emit(IcOpType op, const char *result, const char *arg1, const char *arg2, const char *label) {
    if (g_ic_program.count >= MAX_INSTRUCTIONS) {
        fprintf(stderr, "warning: too many TAC instructions\n");
        return;
    }
    
    IcInstr *instr = &g_ic_program.instrs[g_ic_program.count++];
    instr->op = op;
    instr->result = result ? dup_str(result) : NULL;
    instr->arg1 = arg1 ? dup_str(arg1) : NULL;
    instr->arg2 = arg2 ? dup_str(arg2) : NULL;
    instr->label = label ? dup_str(label) : NULL;
    instr->arg_count = 0;
    instr->args = NULL;
}

// Forward declaration
static char *ic_gen_expr(const AstNode *node);

// Generate code for statement
static void ic_gen_stmt(const AstNode *node) {
    if (!node) return;
    
    if (strcmp(node->kind, "VarDeclInit") == 0) {
        // let x: int <- expr;
        AstNode *expr_node = node->first_child ? node->first_child->next_sibling : NULL;
        if (expr_node) {
            char *temp = ic_gen_expr(expr_node);
            ic_emit(IC_ASSIGN, node->value, temp, NULL, NULL);
            free(temp);
        }
    }
    else if (strcmp(node->kind, "VarDecl") == 0) {
        // let x: int; (no initialization)
        // No code needed
    }
    else if (strcmp(node->kind, "Assign") == 0) {
        // x <- expr;
        AstNode *expr_node = node->first_child;
        if (expr_node) {
            char *temp = ic_gen_expr(expr_node);
            ic_emit(IC_ASSIGN, node->value, temp, NULL, NULL);
            free(temp);
        }
    }
    else if (strcmp(node->kind, "PlusAssign") == 0) {
        // x += expr;
        AstNode *expr_node = node->first_child;
        if (expr_node) {
            char *temp = ic_gen_expr(expr_node);
            char *sum_temp = new_temp();
            ic_emit(IC_BINOP, sum_temp, node->value, temp, "+");
            ic_emit(IC_ASSIGN, node->value, sum_temp, NULL, NULL);
            free(temp);
            free(sum_temp);
        }
    }
    else if (strcmp(node->kind, "MinusAssign") == 0) {
        // x -= expr;
        AstNode *expr_node = node->first_child;
        if (expr_node) {
            char *temp = ic_gen_expr(expr_node);
            char *diff_temp = new_temp();
            ic_emit(IC_BINOP, diff_temp, node->value, temp, "-");
            ic_emit(IC_ASSIGN, node->value, diff_temp, NULL, NULL);
            free(temp);
            free(diff_temp);
        }
    }
    else if (strcmp(node->kind, "Say") == 0) {
        // say(arg1, arg2, ...);
        AstNode *arg = node->first_child;
        int count = 0;
        while (arg) {
            count++;
            arg = arg->next_sibling;
        }
        
        char **args = (char **)malloc(sizeof(char *) * count);
        arg = node->first_child;
        int idx = 0;
        while (arg) {
            args[idx++] = ic_gen_expr(arg);
            arg = arg->next_sibling;
        }
        
        IcInstr *instr = &g_ic_program.instrs[g_ic_program.count++];
        instr->op = IC_PRINT;
        instr->result = NULL;
        instr->arg1 = NULL;
        instr->arg2 = NULL;
        instr->label = NULL;
        instr->arg_count = count;
        instr->args = args;
    }
    else if (strcmp(node->kind, "Scan") == 0) {
        // scan(x);
        AstNode *arg = node->first_child;
        if (arg && strcmp(arg->kind, "Identifier") == 0) {
            ic_emit(IC_SCAN, arg->value, NULL, NULL, NULL);
        }
    }
    else if (strcmp(node->kind, "If") == 0) {
        // if cond block [else block]
        AstNode *cond_node = node->first_child;
        AstNode *then_block = cond_node->next_sibling;
        AstNode *else_block = then_block->next_sibling;
        
        char *cond_temp = ic_gen_expr(cond_node);
        char *else_label = new_label();
        char *end_label = new_label();
        
        ic_emit(IC_IF_GOTO, NULL, cond_temp, NULL, else_label);
        
        AstNode *stmt = then_block->first_child;
        while (stmt) {
            ic_gen_stmt(stmt);
            stmt = stmt->next_sibling;
        }
        
        ic_emit(IC_GOTO, NULL, NULL, NULL, end_label);
        ic_emit(IC_LABEL, NULL, NULL, NULL, else_label);
        
        if (else_block) {
            stmt = else_block->first_child;
            while (stmt) {
                ic_gen_stmt(stmt);
                stmt = stmt->next_sibling;
            }
        }
        
        ic_emit(IC_LABEL, NULL, NULL, NULL, end_label);
        
        free(cond_temp);
        free(else_label);
        free(end_label);
    }
    else if (strcmp(node->kind, "While") == 0) {
        // while cond block
        AstNode *cond_node = node->first_child;
        AstNode *body_block = cond_node->next_sibling;
        
        char *loop_label = new_label();
        char *end_label = new_label();
        
        ic_emit(IC_LABEL, NULL, NULL, NULL, loop_label);
        
        char *cond_temp = ic_gen_expr(cond_node);
        ic_emit(IC_IF_GOTO, NULL, cond_temp, NULL, end_label);
        
        AstNode *stmt = body_block->first_child;
        while (stmt) {
            ic_gen_stmt(stmt);
            stmt = stmt->next_sibling;
        }
        
        ic_emit(IC_GOTO, NULL, NULL, NULL, loop_label);
        ic_emit(IC_LABEL, NULL, NULL, NULL, end_label);
        
        free(cond_temp);
        free(loop_label);
        free(end_label);
    }
    else if (strcmp(node->kind, "For") == 0) {
        // for i from start to end block
        AstNode *start_node = node->first_child;
        AstNode *end_node = start_node->next_sibling;
        AstNode *body_block = end_node->next_sibling;
        
        char *start_temp = ic_gen_expr(start_node);
        char *end_temp = ic_gen_expr(end_node);
        
        ic_emit(IC_ASSIGN, node->value, start_temp, NULL, NULL);
        
        char *loop_label = new_label();
        char *end_label = new_label();
        
        ic_emit(IC_LABEL, NULL, NULL, NULL, loop_label);
        
        char *cond_temp = new_temp();
        ic_emit(IC_BINOP, cond_temp, node->value, end_temp, "<=");
        ic_emit(IC_IF_GOTO, NULL, cond_temp, NULL, end_label);
        
        AstNode *stmt = body_block->first_child;
        while (stmt) {
            ic_gen_stmt(stmt);
            stmt = stmt->next_sibling;
        }
        
        char *inc_temp = new_temp();
        ic_emit(IC_BINOP, inc_temp, node->value, "1", "+");
        ic_emit(IC_ASSIGN, node->value, inc_temp, NULL, NULL);
        
        ic_emit(IC_GOTO, NULL, NULL, NULL, loop_label);
        ic_emit(IC_LABEL, NULL, NULL, NULL, end_label);
        
        free(start_temp);
        free(end_temp);
        free(cond_temp);
        free(inc_temp);
        free(loop_label);
        free(end_label);
    }
    else if (strcmp(node->kind, "Block") == 0) {
        // block_items
        AstNode *stmt = node->first_child;
        while (stmt) {
            ic_gen_stmt(stmt);
            stmt = stmt->next_sibling;
        }
    }
    else if (strcmp(node->kind, "Return") == 0) {
        // return [expr];
        AstNode *expr_node = node->first_child;
        if (expr_node) {
            char *temp = ic_gen_expr(expr_node);
            ic_emit(IC_RETURN, temp, NULL, NULL, NULL);
            free(temp);
        } else {
            ic_emit(IC_RETURN_VOID, NULL, NULL, NULL, NULL);
        }
    }
    else if (strcmp(node->kind, "CallStmt") == 0) {
        // func_call;
        AstNode *call_node = node->first_child;
        if (call_node) {
            ic_gen_expr(call_node);
        }
    }
}

// Generate code for expression, return temp variable holding result
static char *ic_gen_expr(const AstNode *node) {
    if (!node) return NULL;
    
    if (strcmp(node->kind, "IntLiteral") == 0 ||
        strcmp(node->kind, "DecLiteral") == 0 ||
        strcmp(node->kind, "StringLiteral") == 0 ||
        strcmp(node->kind, "CharLiteral") == 0 ||
        strcmp(node->kind, "BoolLiteral") == 0) {
        return dup_str(node->value);
    }
    else if (strcmp(node->kind, "Identifier") == 0) {
        return dup_str(node->value);
    }
    else if (strcmp(node->kind, "BinaryOp") == 0) {
        // t1 = left op right
        AstNode *left = node->first_child;
        AstNode *right = left->next_sibling;
        
        char *left_temp = ic_gen_expr(left);
        char *right_temp = ic_gen_expr(right);
        char *result_temp = new_temp();
        
        ic_emit(IC_BINOP, result_temp, left_temp, right_temp, node->value);
        
        free(left_temp);
        free(right_temp);
        return result_temp;
    }
    else if (strcmp(node->kind, "UnaryOp") == 0) {
        // t1 = op operand
        AstNode *operand = node->first_child;
        
        char *operand_temp = ic_gen_expr(operand);
        char *result_temp = new_temp();
        
        ic_emit(IC_UNOP, result_temp, operand_temp, NULL, node->value);
        
        free(operand_temp);
        return result_temp;
    }
    else if (strcmp(node->kind, "Call") == 0) {
        // t1 = func(arg1, arg2, ...)
        AstNode *arg = node->first_child;
        int count = 0;
        while (arg) {
            count++;
            arg = arg->next_sibling;
        }
        
        char **args = (char **)malloc(sizeof(char *) * count);
        arg = node->first_child;
        int idx = 0;
        while (arg) {
            args[idx++] = ic_gen_expr(arg);
            arg = arg->next_sibling;
        }
        
        char *result_temp = new_temp();
        
        IcInstr *instr = &g_ic_program.instrs[g_ic_program.count++];
        instr->op = IC_FUNC_CALL;
        instr->result = dup_str(result_temp);
        instr->arg1 = NULL;
        instr->arg2 = NULL;
        instr->label = dup_str(node->value);
        instr->arg_count = count;
        instr->args = args;
        
        return result_temp;
    }
    
    return NULL;
}

// Process program node
static void ic_gen_program(const AstNode *root) {
    if (!root || strcmp(root->kind, "Program") != 0) return;
    
    AstNode *item = root->first_child;
    while (item) {
        if (strcmp(item->kind, "Function") == 0) {
            // Skip function definitions in TAC (for now)
        } else {
            ic_gen_stmt(item);
        }
        item = item->next_sibling;
    }
}

// Public API
void ic_reset(void) {
    if (g_ic_program.instrs) {
        for (int i = 0; i < g_ic_program.count; ++i) {
            IcInstr *instr = &g_ic_program.instrs[i];
            free(instr->result);
            free(instr->arg1);
            free(instr->arg2);
            free(instr->label);
            if (instr->args) {
                for (int j = 0; j < instr->arg_count; ++j) {
                    free(instr->args[j]);
                }
                free(instr->args);
            }
        }
        free(g_ic_program.instrs);
    }
    
    g_ic_program.count = 0;
    g_ic_program.capacity = MAX_INSTRUCTIONS;
    g_ic_program.instrs = (IcInstr *)malloc(sizeof(IcInstr) * MAX_INSTRUCTIONS);
    g_temp_count = 0;
    g_label_count = 0;
}

IcProgram *ic_get_program(void) {
    return &g_ic_program;
}

void ic_generate(const AstNode *root) {
    ic_reset();
    ic_gen_program(root);
}

void ic_print(void) {
    printf("\n=== THREE-ADDRESS CODE ===\n");
    
    for (int i = 0; i < g_ic_program.count; ++i) {
        IcInstr *instr = &g_ic_program.instrs[i];
        
        printf("%3d: ", i);
        
        switch (instr->op) {
            case IC_BINOP:
                printf("%s = %s %s %s\n", instr->result, instr->arg1, instr->label, instr->arg2);
                break;
            case IC_UNOP:
                printf("%s = %s %s\n", instr->result, instr->label, instr->arg1);
                break;
            case IC_ASSIGN:
                printf("%s = %s\n", instr->result, instr->arg1);
                break;
            case IC_FUNC_CALL:
                printf("%s = call %s(", instr->result, instr->label);
                for (int j = 0; j < instr->arg_count; ++j) {
                    printf("%s%s", instr->args[j], j < instr->arg_count - 1 ? ", " : "");
                }
                printf(")\n");
                break;
            case IC_PRINT:
                printf("print(");
                for (int j = 0; j < instr->arg_count; ++j) {
                    printf("%s%s", instr->args[j], j < instr->arg_count - 1 ? ", " : "");
                }
                printf(")\n");
                break;
            case IC_SCAN:
                printf("scan(%s)\n", instr->result);
                break;
            case IC_LABEL:
                printf("%s:\n", instr->label);
                break;
            case IC_GOTO:
                printf("goto %s\n", instr->label);
                break;
            case IC_IF_GOTO:
                printf("if_not %s goto %s\n", instr->arg1, instr->label);
                break;
            case IC_RETURN:
                printf("return %s\n", instr->result);
                break;
            case IC_RETURN_VOID:
                printf("return\n");
                break;
        }
    }
}

void ic_free(void) {
    ic_reset();
}
