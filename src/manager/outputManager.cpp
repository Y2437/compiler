#include "outputManager.h"
#include "../config/config.h"

OutputManager::OutputManager():
    err(stderr),
    lexer_out(stdout),
    parser_out(stdout),
    symbol_out(stdout),
    tree_out(stdout),
    ir_out(stdout),
    mips_out(stdout)
{
    if(ONLINE_JUDGE){
        err=fopen("error.txt","w");
        lexer_out=fopen(OUTPUT_LEXER,"w");
        parser_out=fopen(OUTPUT_PARSER,"w");
        symbol_out=fopen(OUTPUT_SYMBOL,"w");
        tree_out=fopen(OUTPUT_TREE,"w");
        ir_out=fopen(OUTPUT_IR,"w");
        mips_out=fopen(OUTPUT_MIPS,"w");
    }
}
OutputManager::~OutputManager(){
    if(ONLINE_JUDGE){
        if(err) fclose(err);
        if(lexer_out) fclose(lexer_out);
        if(parser_out) fclose(parser_out);
        if(symbol_out) fclose(symbol_out);
        if(tree_out) fclose(tree_out);
        if(ir_out) fclose(ir_out);
        if(mips_out) fclose(mips_out);
    }
}
FILE * OutputManager::get_error_out(){
    return err;
}
FILE * OutputManager::get_lexer_out(){
    return lexer_out;
}
FILE * OutputManager::get_parser_out(){
    return parser_out;
}
FILE * OutputManager::get_symbol_out(){
    return symbol_out;
}
FILE * OutputManager::get_tree_out(){
    return tree_out;
}
FILE * OutputManager::get_ir_out(){
    return ir_out;
}
FILE * OutputManager::get_mips_out(){
    return mips_out;
}
