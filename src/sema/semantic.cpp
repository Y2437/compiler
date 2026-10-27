#include "semantic.h"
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

//level++: 
//FuncFParams 
//Block 
//(这里都是先加后减,因为FuncFParams后面紧接着就是Block,所以无所谓)
Semantic::Semantic(const ParToken *& parTreeRoot,vector<SymToken> & symTokenList,ErrorController * errorController):
    parTreeRoot(parTreeRoot),
    symTokenList(symTokenList),
    errorController(errorController)
{}
void Semantic::scan_semantic(){
    visit_node(parTreeRoot,1);
}
void Semantic::visit_node(const ParToken * node,int level){

    
}
