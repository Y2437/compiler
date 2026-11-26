#include "symbolManager.h"

SymbolManager::ScopeManager::ScopeManager():
    num(0)
{
    push_Scope();
}

bool SymbolManager::ScopeManager::is_Global(){
    return scopeStack.size()==1;
}

void SymbolManager::ScopeManager::reset_Scope(){
    num=1;
}

void SymbolManager::ScopeManager::push_Scope(){
    if(num<(int)scopePool.size()){
        scopeStack.push_back(num++);
        return;
    }
    Scope * scope=make_Scope();
    scopeStack.push_back(num);
    scope->num=num++;
}

Scope * SymbolManager::ScopeManager::top_Scope(){
    return get_Spoce(scopeStack.back());
}

Scope * SymbolManager::ScopeManager::get_Spoce(int num){
    return scopePool[num].get();
}

void SymbolManager::ScopeManager::pop_Scope(){
    scopeStack.pop_back();
}

SymToken * SymbolManager::ScopeManager::find_SymToken(const string & ident){
    for(auto it=scopeStack.rbegin();it!=scopeStack.rend();it++){
        Scope * scope=get_Spoce(*it);
        for(auto & symbol:scope->table){
            if(symbol->ident==ident) return symbol;
        }
    }
    return nullptr;
}

Scope * SymbolManager::ScopeManager::make_Scope(){
    scopePool.push_back(unique_ptr<Scope>(new Scope()));
    Scope * scope=scopePool.back().get();
    return scope;
}

SymbolManager::SymbolManager(ErrorController * errorController):
    errorController(errorController),
    scopeManager()
{
}

SymToken * SymbolManager::insert_SymToken(SymTokenKind kind,const LexToken * ident,variant<monostate,FuncInfo *> exInfo){
    for(auto & symbol:scopeManager.top_Scope()->table){
        if(symbol->ident==ident->raw_string){
            errorController->register_error(SEM_IDENT_REDEF,ident->line_num);
            return nullptr;
        }
    }
    SymToken * node=make_SymToken(kind);
    node->exInfo=exInfo;
    node->ident=ident->raw_string;
    node->scopeNum=scopeManager.top_Scope()->num;
    scopeManager.top_Scope()->table.push_back(node);
    symTokenList.push_back(*node);
    return node;
}

SymToken * SymbolManager::find_SymToken(const string & ident){
    return scopeManager.find_SymToken(ident);
}

FuncInfo * SymbolManager::make_FuncInfo(){
    funcInfoPool.push_back(unique_ptr<FuncInfo>(new FuncInfo()));
    return funcInfoPool.back().get();
}

vector<SymToken> & SymbolManager::get_symTokenList(){
    return symTokenList;
}

void SymbolManager::insert_builtins(){
    struct BuiltinInfo{
        const char * ident;
        SymTokenKind funcKind;
        vector<SymTokenKind> params;
    };
    static const BuiltinInfo builtins[]={
        {"main",      IntFunc,  {}},
        {"get_int",   IntFunc,  {}},
        {"get_char",  CharFunc, {}},
        {"get_string",VoidFunc, {CharArray,Int}},
        {"put_int",   VoidFunc, {Int}},
        {"put_char",  VoidFunc, {Char}},
        {"put_string",VoidFunc, {CharArray}},
        {"printf",    VoidFunc, {}},
    };
    for(auto & builtin:builtins){
        FuncInfo * fi=make_FuncInfo();
        fi->params=builtin.params;
        LexToken ident{IDENFR,builtin.ident,0};
        insert_SymToken(builtin.funcKind,&ident,fi);
    }
}

bool SymbolManager::is_Global(){
    return scopeManager.is_Global();
}

void SymbolManager::reset_Scope(){
    scopeManager.reset_Scope();
}

void SymbolManager::push_Scope(){
    scopeManager.push_Scope();
}

Scope * SymbolManager::top_Scope(){
    return scopeManager.top_Scope();
}

Scope * SymbolManager::get_Spoce(int num){
    return scopeManager.get_Spoce(num);
}

void SymbolManager::pop_Scope(){
    scopeManager.pop_Scope();
}

SymToken * SymbolManager::make_SymToken(SymTokenKind kind){
    SymTokenPool.push_back(unique_ptr<SymToken>(new SymToken()));
    SymToken * node=SymTokenPool.back().get();
    node->type=kind;
    return node;
}
