#ifndef COMPILER_SEMANTIC_H
#define COMPILER_SEMANTIC_H

#include "../config/enums.h"
#include "../config/structs.h"
#include "../error/errorController.h"
#include <memory>
#include <set>

struct DeclCtx{
    bool isConst;
    bool isStatic;
    bool isArray;
    LexTokenKind base;
};

struct SemanticCtx{
    int caseDepth;
    int forDepth;
    SymTokenKind returnVal;
    SymTokenKind switchType;
};

struct ExprInfo{
    SymTokenKind type;
    bool isConst;
};

class ScopeManager{
    public:
        ScopeManager(ErrorController * errorController);
        SymToken * insert_SymToken(SymTokenKind kind,const LexToken * ident,LexTokenKind baseType,variant<monostate,FuncInfo *> exInfo);
        SymToken * find_SymToken(const string & ident);
        FuncInfo * make_FuncInfo();
        bool is_Global();
        void push_Scope();
        Scope * top_Scope();
        Scope * get_Spoce(int num);
        void pop_Scope();
    private:
        ErrorController * errorController;
        int num;
        vector<int > scopeStack;
        vector<unique_ptr<Scope>> scopePool;
        vector<unique_ptr<SymToken>> SymTokenPool;
        vector<unique_ptr<FuncInfo>> funcInfoPool;
        SymToken * make_SymToken(SymTokenKind kind);
        Scope * make_Scope();
};

class Semantic{
    public:
        Semantic(ParToken *& parTreeRoot,vector<SymToken> & symTokenList,ErrorController * errorController);
        void scan_semantic(const ParToken * parTreeRoot);
    private:
        ParToken *& parTreeRoot;
        vector<SymToken> & symTokenList;
        ErrorController * errorController;
        ScopeManager scopeManager;
        const void visit_node(const ParToken * node,SemanticCtx ctx);
        const void visit_Decl(const ParToken * node,SemanticCtx ctx);
        const void visit_VarDef(const ParToken * node,SemanticCtx ctx,const DeclCtx & declCtx);
        const void visit_InitVal(const ParToken * node,SemanticCtx ctx,const DeclCtx & declCtx,int lineNum);
        const void visit_FuncDef(const ParToken * node,SemanticCtx ctx,bool isMain);
        const void visit_Block(const ParToken * node,SemanticCtx ctx);
        const void visit_Block_Inside(const ParToken * node,SemanticCtx ctx);
        const void visit_Stmt(const ParToken * node,SemanticCtx ctx);
        const void visit_AssignStmt(const ParToken * node,SemanticCtx ctx);
        const void visit_ExpStmt(const ParToken * node,SemanticCtx ctx);
        const void visit_IfStmt(const ParToken * node,SemanticCtx ctx);
        const void visit_WhileStmt(const ParToken * node,SemanticCtx ctx);
        const void visit_SwitchStmt(const ParToken * node,SemanticCtx ctx);
        const void visit_BreakStmt(const ParToken * node,SemanticCtx ctx);
        const void visit_ContinueStmt(const ParToken * node,SemanticCtx ctx);
        const void visit_ReturnStmt(const ParToken * node,SemanticCtx ctx);
        const void visit_PrintfStmt(const ParToken * node,SemanticCtx ctx);
        const void visit_CaseStmt(const ParToken * node,SemanticCtx ctx,set<int> & caseValues,bool & hasDefault);
        ExprInfo visit_FuncCall(const ParToken * node,SemanticCtx ctx);
        ExprInfo visit_Exp(const ParToken * node,SemanticCtx ctx);
        ExprInfo visit_BinaryExp(const ParToken * node,SemanticCtx ctx);
        ExprInfo visit_LVal(const ParToken * node,SemanticCtx ctx);
        int get_NumberValue(const LexToken * token);
        int get_Line(const ParToken * node);
        bool is_Base(SymTokenKind type);
        bool is_Const(SymTokenKind type);
        bool is_Func(SymTokenKind type);
        SymTokenKind get_ValueType(SymTokenKind type);
        SymTokenKind make_VarDecl_SymKind(const DeclCtx & ctx);
        SymTokenKind make_FuncDecl_SymKind(const DeclCtx & ctx);
        const LexToken * find_leaf(const ParToken * node,LexTokenKind type);
        const ParToken * find_child(const ParToken * node,ParTokenKind type);
};

#endif // COMPILER_SEMANTIC_H
