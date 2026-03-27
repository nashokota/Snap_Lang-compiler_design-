%option noyywrap yylineno
%option nounput noinput

%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "parser.tab.h"

static char *dup_lexeme(const char *s) {
    size_t n = strlen(s);
    char *p = (char *)malloc(n + 1);
    if (!p) {
        fprintf(stderr, "lexer out of memory\n");
        exit(1);
    }
    memcpy(p, s, n + 1);
    return p;
}
%}

DIGIT      [0-9]
LETTER     [A-Za-z]
IDR        {LETTER}({LETTER}|{DIGIT}|_)*
INTL       {DIGIT}+
DECL       ({DIGIT}+\.{DIGIT}+)|({DIGIT}+\.{DIGIT}*)|(\.{DIGIT}+)
WS         [ \t\r]+

%%

{WS}                ;
"//".*              ;
\n                  ;

"module"            { return MODULE; }
"begin"             { return BEGIN_K; }
"end"               { return END_K; }
"let"               { return LET; }
"func"              { return FUNC; }

"int"               { return INT_T; }
"dec"               { return DEC_T; }
"flag"              { return FLAG_T; }
"text"              { return TEXT_T; }
"glyph"             { return GLYPH_T; }
"void"              { return VOID_T; }

"if"                { return IF; }
"else"              { return ELSE; }
"while"             { return WHILE; }
"for"               { return FOR; }
"from"              { return FROM; }
"to"                { return TO; }
"ladder_condition"  { return LADDER_CONDITION; }
"check"             { return CHECK; }
"alternate"         { return ALTERNATE; }
"say"               { return SAY; }
"scan"              { return SCAN; }
"return"            { return RETURN_K; }

"yes"               { yylval.ival = 1; return BOOL_LIT; }
"no"                { yylval.ival = 0; return BOOL_LIT; }

"<-"                { return ASSIGN; }
"+="                { return PLUSEQ; }
"-="                { return MINUSEQ; }

"=="                { return EQ; }
"!="                { return NEQ; }
"<="                { return LE; }
">="                { return GE; }
"<"                 { return LT; }
">"                 { return GT; }
"&&"                { return AND; }
"||"                { return OR; }
"!"                 { return NOT; }

"+"                 { return PLUS; }
"-"                 { return MINUS; }
"*"                 { return STAR; }
"/"                 { return SLASH; }
"%"                 { return PERCENT; }

"("                 { return LPAREN; }
")"                 { return RPAREN; }
":"                 { return COLON; }
";"                 { return SEMI; }
","                 { return COMMA; }

\"([^\\\"\n]|\\.)*\" {
                      yylval.sval = dup_lexeme(yytext);
                      return STRING_LIT;
                    }

\'([^\\\']|\\.)\'     {
                      yylval.cval = yytext[1];
                      return CHAR_LIT;
                    }

{DECL}              {
                      yylval.dval = atof(yytext);
                      return DEC_LIT;
                    }

{INTL}              {
                      yylval.ival = atoi(yytext);
                      return INT_LIT;
                    }

{IDR}               {
                      yylval.sval = dup_lexeme(yytext);
                      return ID;
                    }

.                   {
                      fprintf(stderr, "[lex] line %d: unknown token '%s'\n", yylineno, yytext);
                    }

%%
