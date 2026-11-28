#ifndef COMPILER_OUTPUTMANAGER_H
#define COMPILER_OUTPUTMANAGER_H

#include <cstdio>

class OutputManager{
    public:
        OutputManager();
        ~OutputManager();
        OutputManager(const OutputManager &)=delete;
        OutputManager & operator=(const OutputManager &)=delete;
        FILE * get_error_out();
        FILE * get_lexer_out();
        FILE * get_parser_out();
        FILE * get_symbol_out();
        FILE * get_tree_out();
        FILE * get_ir_out();
        FILE * get_mips_out();
    private:
        FILE * err;
        FILE * lexer_out;
        FILE * parser_out;
        FILE * symbol_out;
        FILE * tree_out;
        FILE * ir_out;
        FILE * mips_out;
};

#endif
