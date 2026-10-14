#ifndef COMPILER_STRUCTS_H
#define COMPILER_STRUCTS_H

using namespace std;
#include "enums.h"
#include <vector>
#include <cstdio>
struct Error {
    int lineNum;
    errorKind type;

    bool operator<(const Error & other) const {
        return lineNum < other.lineNum;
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
    
};



#endif
