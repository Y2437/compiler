#ifndef COMPILER_MIPSGENERATOR_H
#define COMPILER_MIPSGENERATOR_H

#include "../config/enums.h"
#include "../config/structs.h"
#include <map>

class MipsGenerator{
    public:
        MipsGenerator(vector<IRCode> & irCodeList,vector<string> & strList);
        void scan_mips();
        void report_mips(FILE * out);
    private:
        vector<IRCode> & irCodeList;
        vector<string> & strList;
        FILE * out;
        map<SymToken *,int> stackOffsets;
        map<SymToken *,int> frameSizes;
        map<SymToken *,vector<int>> dataValues;
        map<const IRCode *,bool> initializationCodes;
        map<SymToken *,bool> parameters;
        vector<SymToken *> dataSymbolList;
        vector<IROperand> pushStack;
        SymToken * curFunc;
        int paramCount;

        int align_word(int size);
        bool is_Array(const SymToken * symbol);
        bool is_Char(const SymToken * symbol);
        bool is_CharArray(const SymToken * symbol);
        bool is_Static(const SymToken * symbol);
        bool is_Data(const SymToken * symbol);
        SymTokenKind get_ValueType(SymTokenKind type);
        string get_DataLabel(const SymToken * symbol);
        vector<int> get_StringBytes(const string & str);
        void alloc_Data(SymToken * symbol,int length);
        void scan_Func(const IRCode & code,SymToken *& func,int & offset);
        void scan_Alloc(const IRCode & code,SymToken * func,int & offset,SymToken *& curInitSymbol);
        void scan_Initialization(const IRCode & code,SymToken *& curInitSymbol);
        void scan_AssignInitialization(const IRCode & code,SymToken *& curInitSymbol);
        void scan_ArrInitialization(const IRCode & code,SymToken *& curInitSymbol);
        void scan_StrInitialization(const IRCode & code,SymToken *& curInitSymbol);

        void report_data();
        void report_code(const IRCode & code);
        void report_Func(const IRCode & code);
        void report_FuncEnd();
        void report_Para(const IRCode & code);
        void report_Assign(const IRCode & code);
        void report_Binary(const IRCode & code);
        void report_Unary(const IRCode & code);
        void report_Cast(const IRCode & code);
        void report_Call(const IRCode & code);
        void report_Printf(int formatPos);
        void report_Branch(const IRCode & code);
        void report_ArrLoad(const IRCode & code);
        void report_ArrStore(const IRCode & code);
        void report_Str(const IRCode & code);
        void load_Operand(const IROperand & operand,const char * reg);
        void load_Address(SymToken * symbol,const char * reg);
        void store_Symbol(SymToken * symbol,const char * reg);
        vector<IROperand> take_Params(int count);
};

#endif
