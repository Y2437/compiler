#ifndef COMPILER_IRGENERATOR_H
#define COMPILER_IRGENERATOR_H

#include "../config/enums.h"
#include "../config/structs.h"
#include "symbolManager.h"

class IRGenerator{
    public:
        IRGenerator(ParToken *& parTreeRoot,SymbolManager & symbolManager,vector<IRCode> & irCodeList,vector<string> & strList);
        void scan_ir(const ParToken * parTreeRoot);
        void report_ir(FILE * out);
    private:
        ParToken *& parTreeRoot;
        SymbolManager & symbolManager;
        vector<IRCode> & irCodeList;
        vector<string> & strList;
        int tempCount;
        int labelCount;
        vector<IROperand> breakStack;
        vector<IROperand> continueStack;

        void emit(IRTokenKind op,IROperand result,IROperand left,IROperand right);
        IROperand new_temp(SymTokenKind type);
        IROperand new_label();
        IROperand new_str(const string & str);
        IROperand make_empty();
        IROperand make_symbol(SymToken * symbol);
        IROperand make_imm(int value,SymTokenKind type=STK_COUNT);

        void visit_node(const ParToken * node);
        void visit_Decl(const ParToken * node);
        void visit_VarDef(const ParToken * node);
        void visit_InitVal(const ParToken * node,SymToken * symbol);
        void visit_FuncDef(const ParToken * node,bool isMain);
        void visit_Block(const ParToken * node);
        void visit_Block_Inside(const ParToken * node);
        void visit_Stmt(const ParToken * node);
        void visit_AssignStmt(const ParToken * node);
        void visit_ExpStmt(const ParToken * node);
        void visit_Cond(const ParToken * node,IROperand falseLabel);
        void visit_IfStmt(const ParToken * node);
        void visit_WhileStmt(const ParToken * node);
        void visit_SwitchStmt(const ParToken * node);
        void visit_CaseStmt(const ParToken * node);
        void visit_BreakStmt(const ParToken * node);
        void visit_ContinueStmt(const ParToken * node);
        void visit_ReturnStmt(const ParToken * node);
        void visit_PrintfStmt(const ParToken * node);
        IROperand visit_FuncCall(const ParToken * node);
        IROperand visit_Exp(const ParToken * node);
        IROperand visit_BinaryExp(const ParToken * node);
        IROperand visit_LVal(const ParToken * node);
        bool is_Array(const SymToken * symbol);
        bool is_Const(const SymToken * symbol);
        bool is_Static(const SymToken * symbol);
        SymTokenKind get_ValueType(SymTokenKind type);
        ConstExpValue get_ConstExpValue(const ParToken * node);
        int get_NumberValue(const LexToken * token);
        const LexToken * find_leaf(const ParToken * node,LexTokenKind type);
        const ParToken * find_child(const ParToken * node,ParTokenKind type);
};

#endif
