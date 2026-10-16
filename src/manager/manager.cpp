#include "manager.h"

CompilerManager::CompilerManager(FILE * in, FILE * lexer_out,FILE * parser_out,FILE * symbol_out, FILE * err):
         errorController(),
         lexer(&errorController, lexTokenList),
         parser(lexTokenList,&errorController),
         in(in),
         lexer_out(lexer_out),
         parser_out(parser_out),
         symbol_out(symbol_out),
         err(err),
         parTreeRoot(nullptr)
{}
void CompilerManager::report_error(){
    errorController.report_error(err);
}
void CompilerManager::report_token_list(){
    lexer.report_token_list(lexer_out);
}
void CompilerManager::scan_source(){
    lexer.read_source(in);
}
void CompilerManager::scan_lexer(){
    lexer.scan();
}
void CompilerManager::debug_report_lexer(){
    if(errorController.has_error()){
        report_error();
    }
    report_token_list();
}
void CompilerManager::debug_report_parser(){
    if(errorController.has_error()){
        report_error();
    }
    report_parser_tool(parTreeRoot);
}

void CompilerManager::report_parser_tool(ParToken * node){
    
    if(node->type!=Leaf) {
        for (auto & child : node->childs)
        {
            report_parser_tool(child);   
        }
        //除了<BlockItem>, <Decl>, <BType> 之外
        if(node->type!=BlockItem&&node->type!=Decl&&node->type!=BType)
            fprintf(parser_out,"%s\n",ParTokenKindName(node->type));
    }else{

        fprintf(parser_out,"%s %s\n",LexTokenKindName(node->lexToken->tokenType)
        ,node->lexToken->raw_string.c_str());
    }

}
void CompilerManager::scan_parser(){
    parTreeRoot=parser.scan_parser();
}
void CompilerManager::debug_draw_AST(){
    
}
