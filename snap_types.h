// core data structure definitions for the SnapLang compiler, including expression values and parameter/argument lists
#ifndef SNAP_TYPES_H
#define SNAP_TYPES_H

#include "ast.h"    // node def
#include "sema.h"   // type def

typedef struct {
    Type type;  //Semantic type of the expression
    char *repr; //String representation
    AstNode *node;
} ExprValue;

//function parameter information
typedef struct {
    int count;
    char *names[MAX_PARAMS];
    Type types[MAX_PARAMS];
} ParamList;

//function call arguments during parsing for type checking
typedef struct {
    int count;
    ExprValue items[MAX_PARAMS];
} ArgList;

#endif

