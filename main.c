#include <stdio.h>
#include <stdlib.h>

#include "ast.h"
#include "sema.h"
#include "ic.h"

//Bison parser entry point
int yyparse(void);
extern FILE *yyin;  //flex scanner , where lexer reads from

int main(int argc, char **argv) {
    sema_reset();
    ast_reset();
    ic_reset();

    if (argc > 1) {
        yyin = fopen(argv[1], "r");
        if (!yyin) {
            perror("cannot open input file");   //system error message 
            return 1;
        }
    }
    //Parser encountered syntax errors ; Returns 0 on success, 1+ on errors
    if (yyparse() != 0) {
        fprintf(stderr, "Compilation failed.\n");
        if (yyin) fclose(yyin);
        ast_reset();
        ic_free();
        return 1;
    }

    // Generate three-address code from AST
    if (sema_error_count() == 0) {
        ic_generate(ast_get_root());
        ic_print();
    }

    if (yyin) fclose(yyin);
    ast_reset();
    ic_free();
    return 0;
}

