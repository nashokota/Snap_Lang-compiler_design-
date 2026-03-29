//declares types, structures, and functions used by the parser for type checking and symbol management
#ifndef SEMA_H
#define SEMA_H //mark this header as included to prevent multiple inclusion

#define MAX_PARAMS 16 // maximum number of function parameters

typedef enum {
    TYPE_INT = 1, // 
    TYPE_DEC,
    TYPE_FLAG,
    TYPE_TEXT,
    TYPE_GLYPH,
    TYPE_VOID,
    TYPE_ERROR
} Type;

//Used by sema_lookup_func() to validate function calls
typedef struct {
    char name[64];
    Type return_type;
    int param_count;
    Type param_types[MAX_PARAMS];
} FuncInfo;

void sema_reset(void);
void sema_enter_scope(void);
void sema_exit_scope(void);
int sema_declare(const char *name, Type type, int line);    //Returns: 1 on success, 0 on failure
Type sema_lookup(const char *name, int line);       //Variable to find 
int sema_declare_func(const char *name, Type return_type, int param_count, const Type *param_types, int line);
const FuncInfo *sema_lookup_func(const char *name, int line);   // search function by name, return NULL if not found
void sema_enter_function(const char *name, Type return_type);   //Track current function when entering function body (for return validation).
void sema_leave_function(void);
int sema_in_function(void);     // if inside a function (validate return statements)
Type sema_current_return_type(void);        //(validate return value matches function return type)
const char *sema_current_function_name(void);       // for error msg func name
void sema_report(const char *msg, int line);
int sema_assignable(Type lhs, Type rhs);    //Returns: 1 if rhs can be assigned to lhs, 0 otherwise
// returns type_flag or type_error        
Type sema_arith_result(Type a, Type b);
Type sema_compare_result(Type a, Type b);
Type sema_logic_result(Type a, Type b);
Type sema_unary_minus(Type t);
Type sema_unary_not(Type t);
const char *type_name(Type t);
int sema_error_count(void);

#endif  // include guard block
