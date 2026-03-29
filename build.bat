@echo off
setlocal

win_bison -d parser.y
if errorlevel 1 bison -d parser.y
if errorlevel 1 goto :fail

flex lexer.l
if errorlevel 1 goto :fail

gcc -Wall -Wextra -o snapc parser.tab.c lex.yy.c sema.c ast.c ic.c main.c
if errorlevel 1 goto :fail

echo Build success: snapc.exe
exit /b 0

:fail
echo Build failed.
exit /b 1
