#include "ast.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static AstNode *g_ast_root = NULL;

static char *dup_text(const char *s) {
    size_t n;
    char *out;
    if (!s) {
        return NULL;
    }
    n = strlen(s);
    out = (char *)malloc(n + 1);
    if (!out) {
        fprintf(stderr, "ast: out of memory\n");
        exit(1);
    }
    memcpy(out, s, n + 1);
    return out;
}

AstNode *ast_new(const char *kind, const char *value) {
    AstNode *node = (AstNode *)malloc(sizeof(AstNode));
    if (!node) {
        fprintf(stderr, "ast: out of memory\n");
        exit(1);
    }
    node->kind = dup_text(kind);
    node->value = dup_text(value);
    node->first_child = NULL;
    node->next_sibling = NULL;
    return node;
}

void ast_add_child(AstNode *parent, AstNode *child) {
    AstNode *cur;
    if (!parent || !child) {
        return;
    }
    if (!parent->first_child) {
        parent->first_child = child;
        return;
    }
    cur = parent->first_child;
    while (cur->next_sibling) {
        cur = cur->next_sibling;
    }
    cur->next_sibling = child;
}

AstNode *ast_append_sibling(AstNode *head, AstNode *node) {
    AstNode *cur;
    if (!head) {
        return node;
    }
    if (!node) {
        return head;
    }
    cur = head;
    while (cur->next_sibling) {
        cur = cur->next_sibling;
    }
    cur->next_sibling = node;
    return head;
}

void ast_print(const AstNode *node, int indent) {
    int i;
    const AstNode *cur = node;
    while (cur) {
        for (i = 0; i < indent; ++i) {
            printf("  ");
        }
        if (cur->value) {
            printf("%s(%s)\n", cur->kind, cur->value);
        } else {
            printf("%s\n", cur->kind);
        }
        if (cur->first_child) {
            ast_print(cur->first_child, indent + 1);
        }
        cur = cur->next_sibling;
    }
}

void ast_free(AstNode *node) {
    AstNode *cur = node;
    while (cur) {
        AstNode *next = cur->next_sibling;
        if (cur->first_child) {
            ast_free(cur->first_child);
        }
        free(cur->kind);
        free(cur->value);
        free(cur);
        cur = next;
    }
}

void ast_set_root(AstNode *root) {
    g_ast_root = root;
}

AstNode *ast_get_root(void) {
    return g_ast_root;
}

void ast_reset(void) {
    if (g_ast_root) {
        ast_free(g_ast_root);
        g_ast_root = NULL;
    }
}
