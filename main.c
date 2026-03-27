#include <stdio.h>
#include <stdlib.h>

#include "ast.h"
#include "sema.h"

int yyparse(void);
extern FILE *yyin;

int main(int argc, char **argv) {
    sema_reset();
    ast_reset();

    if (argc > 1) {
        yyin = fopen(argv[1], "r");
        if (!yyin) {
            perror("cannot open input file");
            return 1;
        }
    }

    if (yyparse() != 0) {
        fprintf(stderr, "Compilation failed.\n");
        if (yyin) fclose(yyin);
        ast_reset();
        return 1;
    }

    if (yyin) fclose(yyin);
    ast_reset();
    return 0;
}

