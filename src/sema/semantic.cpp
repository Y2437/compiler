#include "semantic.h"


ScopeManager::ScopeManager(ErrorController * errorController):
    errorController(errorController),
    num(0)
{
    push_Scope();
}

SymToken * ScopeManager::insert_SymToken(SymTokenKind kind,const LexToken * ident,LexTokenKind baseType,variant<monostate,FuncInfo *> exInfo){
    for(auto & symbol:top_Scope()->table){
        if(symbol->ident==ident->raw_string){
            errorController->register_error(SEM_IDENT_REDEF,ident->line_num);
            return nullptr;
        }
    }
    SymToken * node=make_SymToken(kind);
    node->baseType=baseType;
    node->exInfo=exInfo;
    node->ident=ident->raw_string;
    node->scopeNum=top_Scope()->num;
    top_Scope()->table.push_back(node);
    return node;
}

SymToken * ScopeManager::find_SymToken(const string & ident){
    for(auto it=scopeStack.rbegin();it!=scopeStack.rend();it++){
        Scope * scope=get_Spoce(*it);
        for(auto & symbol:scope->table){
            if(symbol->ident==ident) return symbol;
        }
    }
    return nullptr;
}

FuncInfo * ScopeManager::make_FuncInfo(){
    funcInfoPool.push_back(unique_ptr<FuncInfo>(new FuncInfo()));
    return funcInfoPool.back().get();
}

bool ScopeManager::is_Global(){
    return scopeStack.size()==1;
}

void ScopeManager::push_Scope(){
    Scope * scope=make_Scope();
    scopeStack.push_back(num);
    scope->num=num++;
}

Scope * ScopeManager::top_Scope(){
    return get_Spoce(scopeStack.back());
}

Scope * ScopeManager::get_Spoce(int num){
    return scopePool[num].get();
}

void ScopeManager::pop_Scope(){
    scopeStack.pop_back();
}

SymToken * ScopeManager::make_SymToken(SymTokenKind kind){
    SymTokenPool.push_back(unique_ptr<SymToken>(new SymToken()));
    SymToken * node=SymTokenPool.back().get();
    node->type=kind;
    return node;
}

Scope * ScopeManager::make_Scope(){
    scopePool.push_back(unique_ptr<Scope>(new Scope()));
    Scope * scope=scopePool.back().get();
    return scope;
}

Semantic::Semantic(ParToken *& parTreeRoot,vector<SymToken> & symTokenList,ErrorController * errorController):
    parTreeRoot(parTreeRoot),
    symTokenList(symTokenList),
    errorController(errorController),
    scopeManager(errorController)
{
}

void Semantic::scan_semantic(const ParToken * parTreeRoot){
    visit_node(parTreeRoot,SemanticCtx{0,0,Int,Int});
}

const void Semantic::visit_node(const ParToken * node,SemanticCtx ctx){
    if(node==nullptr||node->type==Leaf) return;
    switch(node->type)
    {
        case ConstDecl:
        case VarDecl:
            return visit_Decl(node,ctx);
        case FuncDef:
            return visit_FuncDef(node,ctx,0);
        case MainFuncDef:
            return visit_FuncDef(node,ctx,1);
        case Block:
            return visit_Block(node,ctx);
        case Stmt:
            return visit_Stmt(node,ctx);
        default:
            for(auto & ch:node->childs)
                visit_node(ch,ctx);
    }
}

const void Semantic::visit_Decl(const ParToken * node,SemanticCtx ctx){
    DeclCtx dctx;
    const ParToken * Btp=find_child(node,BType);
    dctx.base=Btp->childs[0]->lexToken->tokenType;
    dctx.isConst=find_leaf(node,CONSTTK)!=nullptr;
    dctx.isStatic=find_leaf(node,STATICTK)!=nullptr;
    for(auto & ch:node->childs){
        if(ch->type==VarDef||ch->type==ConstDef){
            visit_VarDef(ch,ctx,dctx);
        }
    }
}

const void Semantic::visit_VarDef(const ParToken * node,SemanticCtx ctx,const DeclCtx & declCtx){
    DeclCtx dctx=declCtx;
    dctx.isArray=find_leaf(node,LBRACK)!=nullptr;
    const LexToken * ident=find_leaf(node,IDENFR);
    SymTokenKind type=make_VarDecl_SymKind(dctx);
    SymToken * symbol=scopeManager.insert_SymToken(type,ident,dctx.base,monostate());
    if(symbol!=nullptr) symTokenList.push_back(*symbol);
    const ParToken * constExp=find_child(node,ConstExp);
    if(constExp!=nullptr){
        ExprInfo length=visit_Exp(constExp,ctx);
        if(length.type!=STK_COUNT&&(length.type!=Int||!length.isConst)){
            errorController->register_error(SEM_TYPE_MISMATCH,ident->line_num);
        }
    }
    const ParToken * initVal=find_child(node,ConstInitVal);
    if(initVal==nullptr) initVal=find_child(node,InitVal);
    if(initVal!=nullptr) visit_InitVal(initVal,ctx,dctx,ident->line_num);
}

const void Semantic::visit_InitVal(const ParToken * node,SemanticCtx ctx,const DeclCtx & declCtx,int lineNum){
    SymTokenKind base=declCtx.base==CHARTK?Char:Int;
    const LexToken * str=find_leaf(node,STRCON);
    if(str!=nullptr){
        if(!declCtx.isArray||declCtx.base!=CHARTK){
            errorController->register_error(SEM_TYPE_MISMATCH,lineNum);
        }
        return;
    }
    bool hasBrace=find_leaf(node,LBRACE)!=nullptr;
    if(hasBrace!=declCtx.isArray){
        errorController->register_error(SEM_TYPE_MISMATCH,lineNum);
    }
    for(auto & ch:node->childs){
        if(ch->type!=Exp&&ch->type!=ConstExp) continue;
        ExprInfo value=visit_Exp(ch,ctx);
        if(value.type==STK_COUNT) continue;
        if(value.type!=base){
            errorController->register_error(SEM_TYPE_MISMATCH,get_Line(ch));
        }
        if((declCtx.isConst||declCtx.isStatic||scopeManager.is_Global())&&!value.isConst){
            errorController->register_error(SEM_TYPE_MISMATCH,get_Line(ch));
        }
    }
}

const void Semantic::visit_FuncDef(const ParToken * node,SemanticCtx ctx,bool isMain){
    SymTokenKind type=IntFunc;
    FuncInfo * fi=scopeManager.make_FuncInfo();
    if(!isMain){
        DeclCtx dctx;
        const ParToken * Btp=find_child(node,FuncType);
        dctx.base=Btp->childs[0]->lexToken->tokenType;
        type=make_FuncDecl_SymKind(dctx);
        const LexToken * ident=find_leaf(node,IDENFR);
        SymToken * symbol=scopeManager.insert_SymToken(type,ident,dctx.base,fi);
        if(symbol!=nullptr) symTokenList.push_back(*symbol);
    }
    ctx.returnVal=type;
    scopeManager.push_Scope();
    const ParToken * FFPs=find_child(node,FuncFParams);
    if(FFPs!=nullptr){
        for(auto & FFP:FFPs->childs){
            if(FFP->type!=FuncFParam) continue;
            DeclCtx dctx;
            const ParToken * Btp=find_child(FFP,BType);
            dctx.base=Btp->childs[0]->lexToken->tokenType;
            dctx.isConst=false;
            dctx.isStatic=false;
            dctx.isArray=find_leaf(FFP,LBRACK)!=nullptr;
            SymTokenKind paramType=make_VarDecl_SymKind(dctx);
            fi->params.push_back(paramType);
            const LexToken * ident=find_leaf(FFP,IDENFR);
            SymToken * symbol=scopeManager.insert_SymToken(paramType,ident,dctx.base,monostate());
            if(symbol!=nullptr) symTokenList.push_back(*symbol);
        }
    }
    const ParToken * blk=find_child(node,Block);
    visit_Block_Inside(blk,ctx);
    if(type!=VoidFunc){
        bool hasReturn=false;
        const ParToken * lastItem=nullptr;
        for(auto & ch:blk->childs){
            if(ch->type==BlockItem) lastItem=ch;
        }
        if(lastItem!=nullptr&&lastItem->childs[0]->type==Stmt){
            const ParToken * stmt=lastItem->childs[0];
            const LexToken * ret=find_leaf(stmt,RETURNTK);
            if(ret!=nullptr&&find_child(stmt,Exp)!=nullptr) hasReturn=true;
        }
        if(!hasReturn){
            errorController->register_error(SEM_FN_RET_MISS,find_leaf(blk,RBRACE)->line_num);
        }
    }
    scopeManager.pop_Scope();
}

const void Semantic::visit_Block(const ParToken * node,SemanticCtx ctx){
    scopeManager.push_Scope();
    visit_Block_Inside(node,ctx);
    scopeManager.pop_Scope();
}

const void Semantic::visit_Block_Inside(const ParToken * node,SemanticCtx ctx){
    for(auto ch:node->childs){
        visit_node(ch,ctx);
    }
}

const void Semantic::visit_Stmt(const ParToken * node,SemanticCtx ctx){
    switch(node->childs[0]->type){
        case LVal:
            visit_AssignStmt(node,ctx);
            break;
        case Exp:
            visit_ExpStmt(node,ctx);
            break;
        case Block:
            visit_Block(node->childs[0],ctx);
            break;
        case Leaf:
            switch(node->childs[0]->lexToken->tokenType){
                case IFTK:
                    visit_IfStmt(node,ctx);
                    break;
                case WHILETK:
                    visit_WhileStmt(node,ctx);
                    break;
                case SWITCHTK:
                    visit_SwitchStmt(node,ctx);
                    break;
                case BREAKTK:
                    visit_BreakStmt(node,ctx);
                    break;
                case CONTINUETK:
                    visit_ContinueStmt(node,ctx);
                    break;
                case RETURNTK:
                    visit_ReturnStmt(node,ctx);
                    break;
                case PRINTFTK:
                    visit_PrintfStmt(node,ctx);
                    break;
                default:
                    break;
            }
            break;
        default:
            break;
    }
}

const void Semantic::visit_AssignStmt(const ParToken * node,SemanticCtx ctx){
    const ParToken * lval=find_child(node,LVal);
    ExprInfo left=visit_LVal(lval,ctx);
    ExprInfo right=visit_Exp(find_child(node,Exp),ctx);
    const LexToken * ident=find_leaf(lval,IDENFR);
    SymToken * symbol=scopeManager.find_SymToken(ident->raw_string);
    if(symbol!=nullptr&&is_Const(symbol->type)){
        errorController->register_error(SEM_CONST_ASSIGN,ident->line_num);
    }
    if(left.type!=STK_COUNT&&right.type!=STK_COUNT&&
        (!is_Base(left.type)||left.type!=right.type)){
        errorController->register_error(SEM_TYPE_MISMATCH,ident->line_num);
    }
}

const void Semantic::visit_ExpStmt(const ParToken * node,SemanticCtx ctx){
    visit_Exp(find_child(node,Exp),ctx);
}

const void Semantic::visit_IfStmt(const ParToken * node,SemanticCtx ctx){
    visit_Exp(find_child(node,Cond),ctx);
    for(auto & ch:node->childs){
        if(ch->type==Stmt) visit_Stmt(ch,ctx);
    }
}

const void Semantic::visit_WhileStmt(const ParToken * node,SemanticCtx ctx){
    visit_Exp(find_child(node,Cond),ctx);
    ctx.forDepth++;
    for(auto & ch:node->childs){
        if(ch->type==Stmt) visit_Stmt(ch,ctx);
    }
}

const void Semantic::visit_SwitchStmt(const ParToken * node,SemanticCtx ctx){
    const ParToken * exp=find_child(node,Exp);
    ExprInfo value=visit_Exp(exp,ctx);
    if(value.type!=STK_COUNT&&!is_Base(value.type)){
        errorController->register_error(SEM_TYPE_MISMATCH,get_Line(exp));
        value.type=STK_COUNT;
    }
    ctx.switchType=value.type;
    ctx.caseDepth++;
    set<int> caseValues;
    bool hasDefault=false;
    for(auto & ch:node->childs){
        if(ch->type==CaseStmt) visit_CaseStmt(ch,ctx,caseValues,hasDefault);
    }
}

const void Semantic::visit_BreakStmt(const ParToken * node,SemanticCtx ctx){
    if(ctx.caseDepth==0&&ctx.forDepth==0){
        errorController->register_error(SEM_BREAK_CONTINUE,node->childs[0]->lexToken->line_num);
    }
}

const void Semantic::visit_ContinueStmt(const ParToken * node,SemanticCtx ctx){
    if(ctx.forDepth==0){
        errorController->register_error(SEM_BREAK_CONTINUE,node->childs[0]->lexToken->line_num);
    }
}

const void Semantic::visit_ReturnStmt(const ParToken * node,SemanticCtx ctx){
    const ParToken * exp=find_child(node,Exp);
    int lineNum=node->childs[0]->lexToken->line_num;
    if(ctx.returnVal==VoidFunc){
        if(exp!=nullptr) errorController->register_error(SEM_FN_RET_TYPE,lineNum);
        if(exp!=nullptr) visit_Exp(exp,ctx);
        return;
    }
    if(exp==nullptr){
        errorController->register_error(SEM_TYPE_MISMATCH,lineNum);
        return;
    }
    ExprInfo value=visit_Exp(exp,ctx);
    SymTokenKind returnType=get_ValueType(ctx.returnVal);
    if(value.type!=STK_COUNT&&value.type!=returnType){
        errorController->register_error(SEM_TYPE_MISMATCH,lineNum);
    }
}

const void Semantic::visit_PrintfStmt(const ParToken * node,SemanticCtx ctx){
    const LexToken * format=find_leaf(node,STRCON);
    vector<LexTokenKind> formats;
    for(int i=0;i+1<format->raw_string.size();i++){
        if(format->raw_string[i]!='%') continue;
        if(format->raw_string[i+1]=='d') formats.push_back(INTTK);
        if(format->raw_string[i+1]=='c') formats.push_back(CHARTK);
        if(format->raw_string[i+1]=='s') formats.push_back(STRCON);
        i++;
    }
    vector<const ParToken *> exps;
    for(auto & ch:node->childs){
        if(ch->type==Exp) exps.push_back(ch);
    }
    int lineNum=node->childs[0]->lexToken->line_num;
    if(formats.size()!=exps.size()){
        errorController->register_error(SEM_PRINTF_MISMATCH,lineNum);
    }
    for(int i=0;i<exps.size();i++){
        ExprInfo value=visit_Exp(exps[i],ctx);
        if(formats.size()!=exps.size()||value.type==STK_COUNT) continue;
        SymTokenKind target=formats[i]==INTTK?Int:(formats[i]==CHARTK?Char:CharArray);
        if(value.type!=target){
            errorController->register_error(SEM_TYPE_MISMATCH,get_Line(exps[i]));
        }
    }
}

const void Semantic::visit_CaseStmt(const ParToken * node,SemanticCtx ctx,set<int> & caseValues,bool & hasDefault){
    const LexToken * tag=node->childs[0]->lexToken;
    if(tag->tokenType==CASETK){
        const ParToken * number=find_child(node,Number);
        const LexToken * value=number->childs[0]->lexToken;
        SymTokenKind numberType=value->tokenType==INTCON?Int:Char;
        if(ctx.switchType!=STK_COUNT&&numberType!=ctx.switchType){
            errorController->register_error(SEM_TYPE_MISMATCH,tag->line_num);
        }
        int numberValue=get_NumberValue(value);
        if(!caseValues.insert(numberValue).second){
            errorController->register_error(SYN_CASE_DUP,tag->line_num);
        }
    }else{
        if(hasDefault) errorController->register_error(SYN_CASE_DUP,tag->line_num);
        hasDefault=true;
    }
    for(auto & ch:node->childs){
        if(ch->type==Stmt) visit_Stmt(ch,ctx);
    }
}

ExprInfo Semantic::visit_FuncCall(const ParToken * node,SemanticCtx ctx){
    const LexToken * ident=find_leaf(node,IDENFR);
    vector<ExprInfo> params;
    const ParToken * funcRParams=find_child(node,FuncRParams);
    if(funcRParams!=nullptr){
        for(auto & ch:funcRParams->childs){
            if(ch->type==Exp) params.push_back(visit_Exp(ch,ctx));
        }
    }
    FuncInfo runtimeInfo;
    FuncInfo * fi=nullptr;
    SymTokenKind funcType=STK_COUNT;
    if(ident->raw_string=="get_int"){
        funcType=IntFunc;
        fi=&runtimeInfo;
    }else if(ident->raw_string=="get_char"){
        funcType=CharFunc;
        fi=&runtimeInfo;
    }else if(ident->raw_string=="get_string"){
        funcType=VoidFunc;
        runtimeInfo.params={CharArray,Int};
        fi=&runtimeInfo;
    }else if(ident->raw_string=="put_int"){
        funcType=VoidFunc;
        runtimeInfo.params={Int};
        fi=&runtimeInfo;
    }else if(ident->raw_string=="put_char"){
        funcType=VoidFunc;
        runtimeInfo.params={Char};
        fi=&runtimeInfo;
    }else if(ident->raw_string=="put_string"){
        funcType=VoidFunc;
        runtimeInfo.params={CharArray};
        fi=&runtimeInfo;
    }else{
        SymToken * symbol=scopeManager.find_SymToken(ident->raw_string);
        if(symbol==nullptr){
            errorController->register_error(SEM_IDENT_UNDEF,ident->line_num);
            return {STK_COUNT,false};
        }
        if(!is_Func(symbol->type)){
            errorController->register_error(SEM_TYPE_MISMATCH,ident->line_num);
            return {STK_COUNT,false};
        }
        funcType=symbol->type;
        fi=get<FuncInfo *>(symbol->exInfo);
    }
    if(fi->params.size()!=params.size()){
        errorController->register_error(SEM_FN_PARAM_NUM,ident->line_num);
    }else{
        for(int i=0;i<params.size();i++){
            SymTokenKind target=get_ValueType(fi->params[i]);
            if(params[i].type!=STK_COUNT&&params[i].type!=target){
                errorController->register_error(SEM_TYPE_MISMATCH,ident->line_num);
                break;
            }
        }
    }
    return {get_ValueType(funcType),false};
}

ExprInfo Semantic::visit_Exp(const ParToken * node,SemanticCtx ctx){
    switch(node->type){
        case Exp:
        case Cond:
        case ConstExp:
            return visit_Exp(node->childs[0],ctx);
        case PrimaryExp:
            return visit_Exp(node->childs[node->childs[0]->type==Leaf?1:0],ctx);
        case Number:{
            SymTokenKind type=node->childs[0]->lexToken->tokenType==INTCON?Int:Char;
            return {type,true};
        }
        case LVal:
            return visit_LVal(node,ctx);
        case UnaryExp:{
            if(node->childs[0]->type==PrimaryExp) return visit_Exp(node->childs[0],ctx);
            if(node->childs[0]->type==Leaf&&node->childs[0]->lexToken->tokenType==IDENFR) return visit_FuncCall(node,ctx);
            const ParToken * castType=find_child(node,BType);
            if(castType!=nullptr){
                ExprInfo value=visit_Exp(node->childs.back(),ctx);
                SymTokenKind target=castType->childs[0]->lexToken->tokenType==INTTK?Int:Char;
                if(value.type!=STK_COUNT&&!is_Base(value.type)){
                    errorController->register_error(SEM_TYPE_MISMATCH,get_Line(castType));
                    return {STK_COUNT,false};
                }
                return {target,value.isConst};
            }else{
                ExprInfo value=visit_Exp(node->childs[1],ctx);
                const LexToken * op=find_leaf(node->childs[0],PLUS);
                if(op==nullptr) op=find_leaf(node->childs[0],MINU);
                if(op==nullptr) op=find_leaf(node->childs[0],NOT);
                if(value.type!=STK_COUNT&&!is_Base(value.type)){
                    errorController->register_error(SEM_TYPE_MISMATCH,op->line_num);
                    return {STK_COUNT,false};
                }
                return {op->tokenType==NOT?Int:value.type,value.isConst};
            }
        }
        case MulExp:
        case AddExp:
        case RelExp:
        case EqExp:
        case LAndExp:
        case LOrExp:
            return visit_BinaryExp(node,ctx);
        default:
            return {STK_COUNT,false};
    }
}

ExprInfo Semantic::visit_BinaryExp(const ParToken * node,SemanticCtx ctx){
    if(node->childs.size()==1) return visit_Exp(node->childs[0],ctx);
    ExprInfo left=visit_Exp(node->childs[0],ctx);
    ExprInfo right=visit_Exp(node->childs[2],ctx);
    if(left.type==STK_COUNT||right.type==STK_COUNT) return {STK_COUNT,false};
    if(!is_Base(left.type)||!is_Base(right.type)||left.type!=right.type){
        errorController->register_error(SEM_TYPE_MISMATCH,node->childs[1]->lexToken->line_num);
        return {STK_COUNT,false};
    }
    SymTokenKind type=node->type==MulExp||node->type==AddExp?left.type:Int;
    return {type,left.isConst&&right.isConst};
}

ExprInfo Semantic::visit_LVal(const ParToken * node,SemanticCtx ctx){
    const LexToken * ident=find_leaf(node,IDENFR);
    SymToken * symbol=scopeManager.find_SymToken(ident->raw_string);
    const ParToken * index=find_child(node,Exp);
    ExprInfo indexInfo={STK_COUNT,false};
    if(index!=nullptr) indexInfo=visit_Exp(index,ctx);
    if(symbol==nullptr){
        errorController->register_error(SEM_IDENT_UNDEF,ident->line_num);
        return {STK_COUNT,false};
    }
    if(is_Func(symbol->type)){
        errorController->register_error(SEM_TYPE_MISMATCH,ident->line_num);
        return {STK_COUNT,false};
    }
    SymTokenKind type=get_ValueType(symbol->type);
    bool isArray=type==IntArray||type==CharArray;
    if(index==nullptr){
        return {type,is_Const(symbol->type)};
    }
    if(!isArray){
        errorController->register_error(SEM_TYPE_MISMATCH,ident->line_num);
        return {STK_COUNT,false};
    }
    if(indexInfo.type!=STK_COUNT&&indexInfo.type!=Int){
        errorController->register_error(SEM_TYPE_MISMATCH,get_Line(index));
    }
    return {type==IntArray?Int:Char,is_Const(symbol->type)};
}

int Semantic::get_NumberValue(const LexToken * token){
    if(token->tokenType==INTCON) return stoi(token->raw_string);
    if(token->raw_string[1]!='\\') return token->raw_string[1];
    switch(token->raw_string[2]){
        case 'n': return '\n';
        case 't': return '\t';
        case 'r': return '\r';
        case '0': return 0;
        case '\\': return '\\';
        case '\'': return '\'';
    }
    return 0;
}

int Semantic::get_Line(const ParToken * node){
    while(node->type!=Leaf) node=node->childs[0];
    return node->lexToken->line_num;
}

bool Semantic::is_Base(SymTokenKind type){
    return type==Int||type==Char;
}

bool Semantic::is_Const(SymTokenKind type){
    return type==ConstInt||type==ConstChar||type==ConstIntArray||type==ConstCharArray;
}

bool Semantic::is_Func(SymTokenKind type){
    return type==VoidFunc||type==IntFunc||type==CharFunc;
}

SymTokenKind Semantic::get_ValueType(SymTokenKind type){
    switch(type){
        case StaticInt:
        case ConstInt:
        case IntFunc:
            return Int;
        case StaticChar:
        case ConstChar:
        case CharFunc:
            return Char;
        case StaticIntArray:
        case ConstIntArray:
            return IntArray;
        case StaticCharArray:
        case ConstCharArray:
            return CharArray;
        default:
            return type;
    }
}

SymTokenKind Semantic::make_VarDecl_SymKind(const DeclCtx & ctx){
    int cat=ctx.isConst?0:(ctx.isStatic?1:2);
    int base=ctx.base==CHARTK?1:0;
    static const SymTokenKind table[3][2][2]={
        {{ConstInt,ConstChar},{ConstIntArray,ConstCharArray}},
        {{StaticInt,StaticChar},{StaticIntArray,StaticCharArray}},
        {{Int,Char},{IntArray,CharArray}},
    };
    return table[cat][ctx.isArray][base];
}

SymTokenKind Semantic::make_FuncDecl_SymKind(const DeclCtx & ctx){
    int base=ctx.base==VOIDTK?0:(ctx.base==CHARTK?1:2);
    static const SymTokenKind table[3]={
        VoidFunc,CharFunc,IntFunc
    };
    return table[base];
}

const LexToken * Semantic::find_leaf(const ParToken * node,LexTokenKind type){
    for(auto ch:node->childs){
        if(ch->type==Leaf){
            if(ch->lexToken->tokenType==type) return ch->lexToken;
        }
    }
    return nullptr;
}

const ParToken * Semantic::find_child(const ParToken * node,ParTokenKind type){
    for(auto ch:node->childs){
        if(ch->type==type) return ch;
    }
    return nullptr;
}
