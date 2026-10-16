#include "manager/manager.h"
#define ONLINE_JUDGE 1
#define OUTPUT_PARSER "parser.txt"
#define OUTPUT_LEXER "lexer.txt"
#define OUTPUT_SYMBOL "symbol.txt"
using namespace std;

int main() {      //优雅,永不过时
    FILE* in = stdin;
    FILE* err = stderr;
    FILE* lexer_out = stdout;
    FILE* parser_out = stdout;
    FILE* symbol_out = stdout;
    if(ONLINE_JUDGE){
        in = fopen("testfile.txt", "r");
        err = fopen("error.txt", "w");
        lexer_out = fopen(OUTPUT_LEXER, "w");
        parser_out =fopen(OUTPUT_PARSER,"w");
        symbol_out = fopen(OUTPUT_SYMBOL,"w");
    }
    CompilerManager manager=CompilerManager(in,lexer_out,parser_out,symbol_out,err);
    manager.scan_source();
    manager.scan_lexer();
    manager.scan_parser();
    manager.debug_report_lexer();
    manager.debug_report_parser();
    return 0;
}
