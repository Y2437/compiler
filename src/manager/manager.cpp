#include "manager.h"
#include "../frontend/visualize_parser_tree.h"

const char * SymTokenKindName(SymTokenKind kind){
    #define X(name,num) [num]=#name,
    static const char * symTokenName[]={
        #include "../config/symbol_token.def"
    };
    #undef X
    if(kind<0||kind>=STK_COUNT) return "Error";
    return symTokenName[kind];
}

CompilerManager::CompilerManager(FILE * in,const string & outputPrefix):
         errorController(),
         lexer(&errorController, lexTokenList),
         parser(lexTokenList,&errorController),
         outputManager(outputPrefix),
         in(in),
         parTreeRoot(nullptr),
         symbolManager(&errorController),
         semantic(parTreeRoot,&errorController,symbolManager),
         irCodeList(),
         strList(),
         irGenerator(parTreeRoot,symbolManager,irCodeList,strList),
         mipsGenerator(irCodeList,strList)
{}
void CompilerManager::report_error(){
    errorController.report_error(outputManager.get_error_out());
}
void CompilerManager::report_token_list(){
    lexer.report_token_list(outputManager.get_lexer_out());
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
            fprintf(outputManager.get_parser_out(),"%s\n",ParTokenKindName(node->type));
    }else{

        fprintf(outputManager.get_parser_out(),"%s %s\n",LexTokenKindName(node->lexToken->tokenType)
        ,node->lexToken->raw_string.c_str());
    }

}
void CompilerManager::scan_parser(){
    parTreeRoot=parser.scan_parser();
}
void CompilerManager::scan_semantic(){
    semantic.scan_semantic(parTreeRoot);
}
void CompilerManager::scan_ir(){
    if(errorController.has_error()){
        report_error();
        return;
    }
    symbolManager.insert_builtins();
    irGenerator.scan_ir(parTreeRoot);
}

void CompilerManager::report_ir(){
    irGenerator.report_ir(outputManager.get_ir_out());
}

void CompilerManager::scan_mips(){
    mipsGenerator.scan_mips();
}

void CompilerManager::report_mips(){
    mipsGenerator.report_mips(outputManager.get_mips_out());
}

void CompilerManager::debug_report_semantic(){
    if(errorController.has_error()){
        report_error();
        return;
    }
    stable_sort(symbolManager.get_symTokenList().begin(),symbolManager.get_symTokenList().end(),[](const SymToken & left,const SymToken & right){
        return left.scopeNum<right.scopeNum;
    });
    for(auto & symbol:symbolManager.get_symTokenList()){
        fprintf(outputManager.get_symbol_out(),"%d %s %s\n",symbol.scopeNum+1,
        symbol.ident.c_str(),SymTokenKindName(symbol.type));
    }
}
void CompilerManager::debug_draw_AST(){
    TreeDrawer treeDrawer(parTreeRoot,outputManager.get_tree_out());
    treeDrawer.draw();
}
