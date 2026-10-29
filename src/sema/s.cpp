#include "../config/enums.h"
#include "../config/structs.h"
#include "../error/errorController.h"
#include <memory>
struct DeclCtx{
    bool isConst;
    bool isStatic;
    bool isArray;
    LexTokenKind base;
};
struct SemanticCtx{
    int scopeNum;
    int caseDepth;
    int forDepth;
};
class ScopeManager{
    public:
        ScopeManager(){
            push_Scope();
        }
        void insert_SymToken(SymTokenKind kind,string ident,LexTokenKind baseType,variant<monostate,FuncInfo,ArrayInfo> exInfo){
            SymToken * node= make_SymToken(kind);
            node->baseType=baseType;
            node->exInfo=exInfo;
            node->ident=ident;
            top_Scope()->table.push_back(node);
        }
        void push_Scope(){
            static int num=0;
            Scope * scope =make_Scope();
            scopeStack.push_back(num);
            scope->num=num++;
            scope->table.clear();
        }
        Scope * top_Scope(){
            int size=scopeStack.size();
            return scopePool.back().get();
        }
        Scope * get_Spoce(int num){
            return scopePool[num].get();
        }
        void pop_Scope(){
            scopeStack.pop_back();
        }
    private:
        vector<int > scopeStack;

        vector<unique_ptr<struct Scope>> scopePool;
        vector<unique_ptr<struct SymToken>> SymTokenPool;
        SymToken * make_SymToken(SymTokenKind kind){
            SymTokenPool.push_back(unique_ptr<struct SymToken>(new struct SymToken()));
            SymToken * node = SymTokenPool.back().get();
            node->type=kind;
            return node;
        } 
        Scope * make_Scope(){
            scopePool.push_back(unique_ptr<struct Scope>(new struct Scope()));
            Scope * scope = scopePool.back().get();
            return scope;
        } 
        
};
class Semantic{
    public:
        Semantic(const ParToken *& parTreeRoot,vector<SymToken> & symTokenList,ErrorController * errorController):
        parTreeRoot(parTreeRoot),
        symTokenList(symTokenList),
        errorController(errorController)
        {}
        void scan_semantic(const ParToken * parTreeRoot){
            visit_node(parTreeRoot,SemanticCtx{0,0,0});   //统一为0..,输出时+1
        }
    private:
        const ParToken *& parTreeRoot;
        vector<SymToken> & symTokenList;
        ErrorController * errorController;
        const void visit_node(const ParToken * node, const SemanticCtx & ctx){
            if(node->type==Leaf||node==nullptr) return;
            switch (node->type)
            {
                case ConstDecl:
                case VarDecl:
                    return visit_Decl(node,ctx);
                case FuncDef:
                    visit_FuncDef(node,ctx,0);
                case MainFuncDef:
                    visit_FuncDef(node,ctx,1);
                case Block:
                    visit_Block(node,ctx);
                case Stmt:
                    visit_Stmt(node,ctx);
                default:
                    for (auto & ch : node->childs)
                        visit_node(ch,ctx);
            }
        }


        const void visit_Decl(const ParToken * node, const SemanticCtx & ctx){
            struct DeclCtx dctx;
            const ParToken * Btp=find_child(node,BType);
            const ParToken * Vdef=(find_child(node,VarDef)==nullptr)?find_child(node,ConstDef):find_child(node,VarDef); 
            dctx.base=Btp->childs[0]->lexToken->tokenType;
            dctx.isConst=find_leaf(node,CONSTTK)!=nullptr;
            dctx.isStatic=find_leaf(node,STATICTK)!=nullptr;
            dctx.isArray=find_leaf(Vdef,LBRACK)!=nullptr;
            SymTokenKind type=make_VarDecl_SymKind(dctx);
            


        }
        const void visit_VarDef(const ParToken * node, const SemanticCtx & ctx, const DeclCtx & declCtx){}
        const void visit_FuncDef(const ParToken * node, const SemanticCtx & ctx,bool isMain){

        }
        const void visit_Block(const ParToken * node, const SemanticCtx & ctx){}
        const void visit_Block_Inside(const ParToken * node, const SemanticCtx & ctx){}
        const void visit_Stmt(const ParToken * node, const SemanticCtx & ctx){}
        const void visit_AssignStmt(const ParToken * node, const SemanticCtx & ctx){}
        const void visit_ExpStmt(const ParToken * node, const SemanticCtx & ctx){}
        const void visit_IfStmt(const ParToken * node, const SemanticCtx & ctx){}
        const void visit_WhileStmt(const ParToken * node, const SemanticCtx & ctx){}
        const void visit_SwitchStmt(const ParToken * node, const SemanticCtx & ctx){}
        const void visit_BreakStmt(const ParToken * node, const SemanticCtx & ctx){}
        const void visit_ContinueStmt(const ParToken * node, const SemanticCtx & ctx){}
        const void visit_ReturnStmt(const ParToken * node, const SemanticCtx & ctx){}
        const void visit_PrintfStmt(const ParToken * node, const SemanticCtx & ctx){}
        const void visit_CaseStmt(const ParToken * node, const SemanticCtx & ctx){}
        const void visit_FuncCall(const ParToken * node, const SemanticCtx & ctx){}


        SymTokenKind make_VarDecl_SymKind(const DeclCtx& ctx) {
            // 类别: 0=常量 1=静态 2=普通变量
            int cat = ctx.isConst ? 0 : (ctx.isStatic ? 1 : 2);
            int base = (ctx.base == CHARTK) ? 1 : 0; //这里可以简写,但是还是展开比较好
            static const SymTokenKind table[3][2][2] = {
                /*常量*/ {{ConstInt,      ConstChar},      {ConstIntArray,  ConstCharArray}},
                /*静态*/ {{StaticInt,     StaticChar},     {StaticIntArray, StaticCharArray}},
                /*变量*/ {{Int,           Char},           {IntArray,       CharArray}},
            };
            return table[cat][base][ctx.isArray];
        }
        SymTokenKind make_FuncDecl_SymKind(const DeclCtx& ctx) {
            int base = (ctx.base == VOIDTK) ? 0 : (ctx.base == CharFunc ? 1 : 2); 
            static const SymTokenKind table[3] = {
                VoidFunc,CharFunc,IntFunc
            };
            return table[base];
        }
        const LexToken * find_leaf(const ParToken * node ,LexTokenKind type){
            for (auto  ch : node->childs)
            {
                if(ch->type==Leaf) {
                    if(ch->lexToken->tokenType==type) return ch->lexToken;
                }
            }
            return nullptr;
        }
        const ParToken * find_child(const ParToken * node ,ParTokenKind type){
            for (auto  ch : node->childs)
            {
                if(ch->type==type) return ch;
            }
            return nullptr;
        }
};
