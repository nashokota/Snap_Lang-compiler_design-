#ifndef AST_H
#define AST_H

typedef struct AstNode {
    char *kind;
    char *value;
    struct AstNode *first_child;
    struct AstNode *next_sibling;
} AstNode;

AstNode *ast_new(const char *kind, const char *value);
void ast_add_child(AstNode *parent, AstNode *child);
AstNode *ast_append_sibling(AstNode *head, AstNode *node);
void ast_print(const AstNode *node, int indent);
void ast_free(AstNode *node);

void ast_set_root(AstNode *root);
AstNode *ast_get_root(void);
void ast_reset(void);

#endif
