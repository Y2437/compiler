#ifndef COMPILER_SYMBOLMANAGER_H
#define COMPILER_SYMBOLMANAGER_H

#include "../config/enums.h"
#include "../config/structs.h"
#include "../error/errorController.h"
#include <memory>

class SymbolManager{
    public:
        class ScopeManager{
            public:
                ScopeManager();
                bool is_Global();
                void reset_Scope();
                void push_Scope();
                Scope * top_Scope();
                Scope * get_Spoce(int num);
                void pop_Scope();
                SymToken * find_SymToken(const string & ident);
            private:
                int num;
                vector<int > scopeStack;
                vector<unique_ptr<Scope>> scopePool;
                Scope * make_Scope();
        };
        SymbolManager(ErrorController * errorController);
        SymToken * insert_SymToken(SymTokenKind kind,const LexToken * ident,variant<monostate,FuncInfo *> exInfo);
        SymToken * find_SymToken(const string & ident);
        FuncInfo * make_FuncInfo();
        vector<SymToken> & get_symTokenList();
        void insert_builtins();
        bool is_Global();
        void reset_Scope();
        void push_Scope();
        Scope * top_Scope();
        Scope * get_Spoce(int num);
        void pop_Scope();
    private:
        ErrorController * errorController;
        ScopeManager scopeManager;
        vector<unique_ptr<SymToken>> SymTokenPool;
        vector<unique_ptr<FuncInfo>> funcInfoPool;
        vector<SymToken> symTokenList;
        SymToken * make_SymToken(SymTokenKind kind);
};

#endif
