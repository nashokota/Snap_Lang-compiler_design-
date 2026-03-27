#include "sema.h"

#include <stdio.h>
#include <string.h>

#define MAX_SYMBOLS 2048
#define MAX_FUNCTIONS 256
#define NAME_SIZE 64

typedef struct {
    char name[NAME_SIZE];
    Type type;
    int decl_line;
    int used;
    int scope_depth;
} Symbol;

static Symbol g_symbols[MAX_SYMBOLS];
static int g_symbol_count = 0;
static int g_scope_depth = 0;

static FuncInfo g_funcs[MAX_FUNCTIONS];
static int g_func_count = 0;

static int g_errors = 0;
static int g_in_function = 0;
static Type g_current_return_type = TYPE_ERROR;
static char g_current_function_name[NAME_SIZE];

static void sema_error(const char *msg, const char *name, int line) {
    if (name) {
        fprintf(stderr, "[sema] line %d: %s '%s'\n", line, msg, name);
    } else {
        fprintf(stderr, "[sema] line %d: %s\n", line, msg);
    }
    g_errors++;
}

static int find_symbol_any_scope(const char *name) {
    int i;
    for (i = g_symbol_count - 1; i >= 0; --i) {
        if (strcmp(g_symbols[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

static int find_symbol_current_scope(const char *name) {
    int i;
    for (i = g_symbol_count - 1; i >= 0; --i) {
        if (g_symbols[i].scope_depth < g_scope_depth) {
            break;
        }
        if (g_symbols[i].scope_depth == g_scope_depth && strcmp(g_symbols[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

static int find_function(const char *name) {
    int i;
    for (i = 0; i < g_func_count; ++i) {
        if (strcmp(g_funcs[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

void sema_reset(void) {
    g_symbol_count = 0;
    g_scope_depth = 0;
    g_func_count = 0;
    g_errors = 0;
    g_in_function = 0;
    g_current_return_type = TYPE_ERROR;
    g_current_function_name[0] = '\0';
}

void sema_enter_scope(void) {
    g_scope_depth++;
}

void sema_exit_scope(void) {
    while (g_symbol_count > 0 && g_symbols[g_symbol_count - 1].scope_depth == g_scope_depth) {
        g_symbol_count--;
    }
    if (g_scope_depth > 0) {
        g_scope_depth--;
    }
}

int sema_declare(const char *name, Type type, int line) {
    if (type == TYPE_VOID) {
        sema_error("variables cannot have void type", name, line);
        return 0;
    }
    if (find_symbol_current_scope(name) >= 0) {
        sema_error("redeclared identifier", name, line);
        return 0;
    }
    if (g_symbol_count >= MAX_SYMBOLS) {
        sema_error("symbol table overflow", NULL, line);
        return 0;
    }
    strncpy(g_symbols[g_symbol_count].name, name, NAME_SIZE - 1);
    g_symbols[g_symbol_count].name[NAME_SIZE - 1] = '\0';
    g_symbols[g_symbol_count].type = type;
    g_symbols[g_symbol_count].decl_line = line;
    g_symbols[g_symbol_count].used = 0;
    g_symbols[g_symbol_count].scope_depth = g_scope_depth;
    g_symbol_count++;
    return 1;
}

Type sema_lookup(const char *name, int line) {
    int idx = find_symbol_any_scope(name);
    if (idx < 0) {
        sema_error("undeclared identifier", name, line);
        return TYPE_ERROR;
    }
    g_symbols[idx].used = 1;
    return g_symbols[idx].type;
}

int sema_declare_func(const char *name, Type return_type, int param_count, const Type *param_types, int line) {
    int i;
    if (find_function(name) >= 0) {
        sema_error("redeclared function", name, line);
        return 0;
    }
    if (g_func_count >= MAX_FUNCTIONS) {
        sema_error("function table overflow", NULL, line);
        return 0;
    }
    if (param_count < 0 || param_count > MAX_PARAMS) {
        sema_error("invalid function parameter count", name, line);
        return 0;
    }
    strncpy(g_funcs[g_func_count].name, name, NAME_SIZE - 1);
    g_funcs[g_func_count].name[NAME_SIZE - 1] = '\0';
    g_funcs[g_func_count].return_type = return_type;
    g_funcs[g_func_count].param_count = param_count;
    for (i = 0; i < param_count; ++i) {
        g_funcs[g_func_count].param_types[i] = param_types[i];
    }
    g_func_count++;
    return 1;
}

const FuncInfo *sema_lookup_func(const char *name, int line) {
    int idx = find_function(name);
    if (idx < 0) {
        sema_error("undeclared function", name, line);
        return NULL;
    }
    return &g_funcs[idx];
}

void sema_enter_function(const char *name, Type return_type) {
    g_in_function = 1;
    g_current_return_type = return_type;
    strncpy(g_current_function_name, name, NAME_SIZE - 1);
    g_current_function_name[NAME_SIZE - 1] = '\0';
}

void sema_leave_function(void) {
    g_in_function = 0;
    g_current_return_type = TYPE_ERROR;
    g_current_function_name[0] = '\0';
}

int sema_in_function(void) {
    return g_in_function;
}

Type sema_current_return_type(void) {
    return g_current_return_type;
}

const char *sema_current_function_name(void) {
    return g_current_function_name;
}

void sema_report(const char *msg, int line) {
    sema_error(msg, NULL, line);
}

int sema_assignable(Type lhs, Type rhs) {
    if (lhs == TYPE_ERROR || rhs == TYPE_ERROR) {
        return 1;
    }
    if (lhs == rhs) {
        return 1;
    }
    if (lhs == TYPE_DEC && rhs == TYPE_INT) {
        return 1;
    }
    return 0;
}

Type sema_arith_result(Type a, Type b) {
    if (a == TYPE_ERROR || b == TYPE_ERROR) {
        return TYPE_ERROR;
    }
    if ((a == TYPE_INT || a == TYPE_DEC) && (b == TYPE_INT || b == TYPE_DEC)) {
        if (a == TYPE_DEC || b == TYPE_DEC) {
            return TYPE_DEC;
        }
        return TYPE_INT;
    }
    return TYPE_ERROR;
}

Type sema_compare_result(Type a, Type b) {
    if (a == TYPE_ERROR || b == TYPE_ERROR) {
        return TYPE_ERROR;
    }
    if (a == b) {
        return TYPE_FLAG;
    }
    if ((a == TYPE_INT || a == TYPE_DEC) && (b == TYPE_INT || b == TYPE_DEC)) {
        return TYPE_FLAG;
    }
    return TYPE_ERROR;
}

Type sema_logic_result(Type a, Type b) {
    if (a == TYPE_ERROR || b == TYPE_ERROR) {
        return TYPE_ERROR;
    }
    if (a == TYPE_FLAG && b == TYPE_FLAG) {
        return TYPE_FLAG;
    }
    return TYPE_ERROR;
}

Type sema_unary_minus(Type t) {
    if (t == TYPE_ERROR) {
        return TYPE_ERROR;
    }
    if (t == TYPE_INT || t == TYPE_DEC) {
        return t;
    }
    return TYPE_ERROR;
}

Type sema_unary_not(Type t) {
    if (t == TYPE_ERROR) {
        return TYPE_ERROR;
    }
    if (t == TYPE_FLAG) {
        return TYPE_FLAG;
    }
    return TYPE_ERROR;
}

const char *type_name(Type t) {
    switch (t) {
        case TYPE_INT: return "int";
        case TYPE_DEC: return "dec";
        case TYPE_FLAG: return "flag";
        case TYPE_TEXT: return "text";
        case TYPE_GLYPH: return "glyph";
        case TYPE_VOID: return "void";
        case TYPE_ERROR: return "error";
        default: return "unknown";
    }
}

int sema_error_count(void) {
    return g_errors;
}

