#ifndef SEMA_H
#define SEMA_H

#define MAX_PARAMS 16

typedef enum {
    TYPE_INT = 1,
    TYPE_DEC,
    TYPE_FLAG,
    TYPE_TEXT,
    TYPE_GLYPH,
    TYPE_VOID,
    TYPE_ERROR
} Type;

typedef struct {
    char name[64];
    Type return_type;
    int param_count;
    Type param_types[MAX_PARAMS];
} FuncInfo;

void sema_reset(void);
void sema_enter_scope(void);
void sema_exit_scope(void);
int sema_declare(const char *name, Type type, int line);
Type sema_lookup(const char *name, int line);
int sema_declare_func(const char *name, Type return_type, int param_count, const Type *param_types, int line);
const FuncInfo *sema_lookup_func(const char *name, int line);
void sema_enter_function(const char *name, Type return_type);
void sema_leave_function(void);
int sema_in_function(void);
Type sema_current_return_type(void);
const char *sema_current_function_name(void);
void sema_report(const char *msg, int line);
int sema_assignable(Type lhs, Type rhs);
Type sema_arith_result(Type a, Type b);
Type sema_compare_result(Type a, Type b);
Type sema_logic_result(Type a, Type b);
Type sema_unary_minus(Type t);
Type sema_unary_not(Type t);
const char *type_name(Type t);
int sema_error_count(void);

#endif
