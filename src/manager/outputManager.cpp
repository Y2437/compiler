#include "outputManager.h"
#include "../config/config.h"

OutputManager::OutputManager(const string & outputPrefix):
    err(stderr),
    lexer_out(stdout),
    parser_out(stdout),
    symbol_out(stdout),
    tree_out(stdout),
    ir_out(stdout),
    mips_out(stdout)
{
    if(!outputPrefix.empty()){
        err=fopen((outputPrefix+"error.txt").c_str(),"w");
        lexer_out=fopen((outputPrefix+"lexer.txt").c_str(),"w");
        parser_out=fopen((outputPrefix+"parser.txt").c_str(),"w");
        symbol_out=fopen((outputPrefix+"symbol.txt").c_str(),"w");
        tree_out=fopen((outputPrefix+"tree.txt").c_str(),"w");
        ir_out=fopen((outputPrefix+"ir.txt").c_str(),"w");
        mips_out=fopen((outputPrefix+"mips.txt").c_str(),"w");
    }else if(ONLINE_JUDGE){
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
    if(err&&err!=stderr) fclose(err);
    if(lexer_out&&lexer_out!=stdout) fclose(lexer_out);
    if(parser_out&&parser_out!=stdout) fclose(parser_out);
    if(symbol_out&&symbol_out!=stdout) fclose(symbol_out);
    if(tree_out&&tree_out!=stdout) fclose(tree_out);
    if(ir_out&&ir_out!=stdout) fclose(ir_out);
    if(mips_out&&mips_out!=stdout) fclose(mips_out);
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
