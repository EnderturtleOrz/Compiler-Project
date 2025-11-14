/**
 * --------------------------------------
 * CUHK-SZ CSC4180: Compiler Construction
 * Assignment 2: Oat v.1 Scanner
 * --------------------------------------
 * Author: Mr.Liu Yuxuan
 * Position: Teaching Assisant
 * Date: February 27th, 2024
 * Email: yuxuanliu1@link.cuhk.edu.cn
 * 
 * File: lexer.l
 * -----------------------------
 * This file implements some lexical analysis rules to scan the input file 
 * and return the tokens which will be used later for parser
 */

%{
/* C/C++ Stuff (headers, declarations, variables, etc.) */
#include <cstdio>
#include <string>
#include <vector>
#include <iostream>
#include "tokens.hpp"

int yyerror (char *s);
int yylex();
extern FILE *yyin;
%}

integer [0-9]+
id [a-zA-Z][a-zA-Z0-9_]*
comment \/\*([^*]|\*+[^*/])*\*+\/
string \"([^\\"]|\\.)*\"

%%

"null"     { printf("NUL %s\n", yytext); return NUL; }
"true"     { printf("TRUE %s\n", yytext); return TRUE; }
"false"    { printf("FALSE %s\n", yytext); return FALSE; }
"void"     { printf("TVOID %s\n", yytext); return TVOID; }
"int"      { printf("TINT %s\n", yytext); return TINT; }
"string"   { printf("TSTRING %s\n", yytext); return TSTRING; }
"bool"     { printf("TBOOL %s\n", yytext); return TBOOL; }
"if"       { printf("IF %s\n", yytext); return IF; }
"else"     { printf("ELSE %s\n", yytext); return ELSE; }
"while"    { printf("WHILE %s\n", yytext); return WHILE; }
"for"      { printf("FOR %s\n", yytext); return FOR; }
"return"   { printf("RETURN %s\n", yytext); return RETURN; }
"new"      { printf("NEW %s\n", yytext); return NEW; }
"var"      { printf("VAR %s\n", yytext); return VAR; }
"global"   { printf("GLOBAL %s\n", yytext); return GLOBAL; }

";"        { printf("SEMICOLON %s\n", yytext); return SEMICOLON; }
","        { printf("COMMA %s\n", yytext); return COMMA; }
"{"        { printf("LBRACE %s\n", yytext); return LBRACE; }
"}"        { printf("RBRACE %s\n", yytext); return RBRACE; }
"("        { printf("LPAREN %s\n", yytext); return LPAREN; }
")"        { printf("RPAREN %s\n", yytext); return RPAREN; }
"["        { printf("LBRACKET %s\n", yytext); return LBRACKET; }
"]"        { printf("RBRACKET %s\n", yytext); return RBRACKET; }

"*"        { printf("STAR %s\n", yytext); return STAR; }
"+"        { printf("PLUS %s\n", yytext); return PLUS; }
"-"        { printf("MINUS %s\n", yytext); return MINUS; }
"<<"       { printf("LSHIFT %s\n", yytext); return LSHIFT; }
">>"       { printf("RLSHIFT %s\n", yytext); return RLSHIFT; }
">>>"      { printf("RASHIFT %s\n", yytext); return RASHIFT; }
"<"        { printf("LESS %s\n", yytext); return LESS; }
"<="       { printf("LESSEQ %s\n", yytext); return LESSEQ; }
">"        { printf("GREAT %s\n", yytext); return GREAT; }
">="       { printf("GREATEQ %s\n", yytext); return GREATEQ; }
"=="       { printf("EQ %s\n", yytext); return EQ; }
"!="       { printf("NEQ %s\n", yytext); return NEQ; }
"&"       { printf("LAND %s\n", yytext); return LAND; }
"|"       { printf("LOR %s\n", yytext); return LOR; }
"[&]"        { printf("BAND %s\n", yytext); return BAND; }
"[|]"        { printf("BOR %s\n", yytext); return BOR; }

"!"        { printf("NOT %s\n", yytext); return NOT; }
"~"        { printf("TILDE %s\n", yytext); return TILDE; }

"="        { printf("ASSIGN %s\n", yytext); return ASSIGN; }
{id}       { printf("ID %s\n", yytext); return ID; }
{integer}  { printf("INTLITERAL %s\n", yytext); return INTLITERAL; }
{string}   { printf("STRINGLITERAL %s\n", yytext); return STRINGLITERAL; }
{comment}  { printf("COMMENT %s\n", yytext); return COMMENT; }

[ \t\r\n]+ { /* Ignore whitespace */ }

.          { printf("NONE %s\n", yytext); return NONE; }

<<EOF>>    { yyterminate(); }

%%

int yywrap (void) { return 1; }

int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <input_file>\n", argv[0]);
        return 1;
    }

    FILE *file = fopen(argv[1], "r");
    if (!file) {
        fprintf(stderr, "Error: Could not open file %s\n", argv[1]);
        return 1;
    }

    yyin = file;
    while(int token = yylex()) { }
    fclose(file);
    return 0;
}