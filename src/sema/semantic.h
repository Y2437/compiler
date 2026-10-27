#ifndef COMPILER_SEMANTIC_H
#define COMPILER_SEMANTIC_H

#include "../config/enums.h"
#include "../config/structs.h"
#include "../error/errorController.h"

// int型变量	Int
// int型静态变量数组	StaticIntArray
// char型常量数组	ConstCharArray
// int型常量	ConstInt	
// char型变量	Char	
// char型静态变量数组	StaticCharArray
// int型静态变量	StaticInt
// char型常量	ConstChar
// void型函数  VoidFunc
// int型变量数组   IntArray	
// char型静态变量	StaticChar	
// int型函数   IntFunc
// int型常量数组   ConstIntArray
// char型变量数组	CharArray	
// char型函数	CharFunc

class Semantic{
    public:
        Semantic
        (const ParToken *& parTreeRoot,vector<SymToken> & symTokenList,ErrorController * errorController);
        void scan_semantic();
        void visit_node(const ParToken * node,int level);
    private:
        const ParToken *& parTreeRoot;
        vector<SymToken> & symTokenList;
        ErrorController * errorController;
};


#endif
