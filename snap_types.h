#ifndef SNAP_TYPES_H
#define SNAP_TYPES_H

#include "ast.h"
#include "sema.h"

typedef struct {
    Type type;
    char *repr;
    AstNode *node;
} ExprValue;

typedef struct {
    int count;
    char *names[MAX_PARAMS];
    Type types[MAX_PARAMS];
} ParamList;

typedef struct {
    int count;
    ExprValue items[MAX_PARAMS];
} ArgList;

#endif

