#ifndef COMPILER_STRUCTS_H
#define COMPILER_STRUCTS_H

using namespace std;
#include "enums.h"
#include <vector>
#include <cstdio>
#include <cstring>
#include <variant>
const char * LexTokenKindName(LexTokenKind kind);
const char * ParTokenKindName(int);
const char * IRTokenKindName(IRTokenKind kind);
const char * SymTokenKindTypeName(SymTokenKind kind);
struct Error {
    int lineNum;
    errorKind type;

    bool operator<(const Error & other) const {
        if(lineNum!=other.lineNum) return lineNum < other.lineNum;
        return type < other.type;
    }

    bool operator==(const Error & other) const {
        return lineNum==other.lineNum&&type==other.type;
    }
};

struct LexToken {
    LexTokenKind tokenType;
    string raw_string;
    int line_num;
};

struct ParToken{
    ParTokenKind type;
    const LexToken * lexToken;
    vector <struct ParToken * > childs;

    ParToken * add(ParToken * token){
        this->childs.push_back(token);
        return this;
    }
    int print(FILE * out) const {
        int len=0;
        if(type!=Leaf){
            const char * parName=ParTokenKindName(type);
            fprintf(out,"%s",parName);
            len=strlen(parName);
        }else{
            const char * lexName=LexTokenKindName(lexToken->tokenType);
            fprintf(out,"%s(%s)",lexName,lexToken->raw_string.c_str());
            len=2+strlen(lexName)+lexToken->raw_string.length();
        }
        return len;
    }
};
struct FuncInfo{
    vector<SymTokenKind> params;
};

struct SymToken{
    string ident;
    SymTokenKind type;
    int scopeNum;
    variant<monostate,FuncInfo *> exInfo;
    vector<int> constValues;
    int arrayLength=0;
};

struct Scope{
    int num;
    vector<SymToken *> table;
};

struct ConstExpValue{
    int value;
    SymTokenKind type;
};

enum IROperandKind{
    IROperandEmpty,
    IROperandSymbol,
    IROperandImm
};

struct IROperand{
    IROperandKind kind;
    SymToken * symbol;
    int value;
    SymTokenKind type = STK_COUNT;
};

struct IRCode{
    IRTokenKind op;
    IROperand result;
    IROperand left;
    IROperand right;
};
#endif

