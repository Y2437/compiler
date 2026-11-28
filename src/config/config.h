#ifndef COMPILER_CONFIG_H
#define COMPILER_CONFIG_H
#define ONLINE_JUDGE 1
#define OUTPUT_PARSER "parser.txt"
#define OUTPUT_LEXER "lexer.txt"
#define OUTPUT_SYMBOL "symbol.txt"
#define OUTPUT_TREE "tree.txt"
#define OUTPUT_IR "ir.txt"
#define OUTPUT_MIPS "mips.txt"
#include <cstdio>
inline FILE* in = ONLINE_JUDGE ? fopen("testfile.txt", "r") : stdin;


#endif