#ifndef COMPILER_MANAGER_H
#define COMPILER_MANAGER_H

#include "../error/errorController.h"
#include "../frontend/lexer.h"
#include "../config/enums.h"
#include "../config/structs.h"
#include "../frontend/parser.h"
#include "../midend/semantic.h"
#include "../midend/symbolManager.h"
#include "../midend/irGenerator.h"
#include "../backend/mipsGenerator.h"
#include "outputManager.h"
using namespace std;
class CompilerManager{
    private:
        vector<LexToken> lexTokenList;
        ErrorController  errorController;
        Lexer  lexer;
        Parser parser;
        OutputManager outputManager;
        FILE * in;
        ParToken * parTreeRoot;
        SymbolManager symbolManager;
        Semantic semantic;
        vector<IRCode> irCodeList;
        vector<string> strList;
        IRGenerator irGenerator;
        MipsGenerator mipsGenerator;
        void report_parser_tool(ParToken * node);
    public:
        CompilerManager(FILE * in,const string & outputPrefix="");
        void report_error();
        void report_token_list();
        void scan_source();
        void debug_report_lexer();
        void scan_lexer();
        void scan_parser();
        void scan_semantic();
        void scan_ir();
        void report_ir();
        void scan_mips();
        void report_mips();
        void debug_report_parser();
        void debug_report_semantic();
        void debug_draw_AST();
};

#endif