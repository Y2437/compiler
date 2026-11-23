#include "irGenerator.h"

IRGenerator::IRGenerator(ParToken *& parTreeRoot,SymbolManager & symbolManager,vector<IRCode> & irCodeList,vector<string> & strList):
    parTreeRoot(parTreeRoot),
    symbolManager(symbolManager),
    irCodeList(irCodeList),
    strList(strList),
    tempCount(0),
    labelCount(0)
{
}

void IRGenerator::scan_ir(const ParToken * parTreeRoot){
    visit_node(parTreeRoot);
}

void IRGenerator::emit(IRTokenKind op,IROperand result,IROperand left,IROperand right){
    irCodeList.push_back(IRCode{op,result,left,right});
}

IROperand IRGenerator::new_temp(){
    return {IROperandTemp,nullptr,tempCount++};
}

IROperand IRGenerator::new_label(){
    return {IROperandImm,nullptr,labelCount++};
}

IROperand IRGenerator::new_str(const string & str){
    strList.push_back(str);
    return {IROperandImm,nullptr,(int)strList.size()-1};
}

IROperand IRGenerator::make_empty(){
    return {IROperandEmpty,nullptr,0};
}

IROperand IRGenerator::make_symbol(SymToken * symbol){
    return {IROperandSymbol,symbol,0};
}

IROperand IRGenerator::make_imm(int value){
    return {IROperandImm,nullptr,value};
}

void IRGenerator::visit_node(const ParToken * node){
    if(node==nullptr||node->type==Leaf) return;
    switch(node->type)
    {
        case ConstDecl:
        case VarDecl:
            return visit_Decl(node);
        case FuncDef:
            return visit_FuncDef(node,0);
        case MainFuncDef:
            return visit_FuncDef(node,1);
        case Block:
            return visit_Block(node);
        case Stmt:
            return visit_Stmt(node);
        default:
            for(auto & ch:node->childs)
                visit_node(ch);
    }
}

void IRGenerator::visit_Decl(const ParToken * node){
}

void IRGenerator::visit_VarDef(const ParToken * node,LexTokenKind base,bool isConst,bool isStatic){
}

void IRGenerator::visit_InitVal(const ParToken * node,SymToken * symbol){
}

void IRGenerator::visit_FuncDef(const ParToken * node,bool isMain){
}

void IRGenerator::visit_Block(const ParToken * node){
    symbolManager.push_Scope();
    visit_Block_Inside(node);
    symbolManager.pop_Scope();
}

void IRGenerator::visit_Block_Inside(const ParToken * node){
    for(auto ch:node->childs){
        visit_node(ch);
    }
}

void IRGenerator::visit_Stmt(const ParToken * node){
    switch(node->childs[0]->type){
        case LVal:
            visit_AssignStmt(node);
            break;
        case Exp:
            visit_ExpStmt(node);
            break;
        case Block:
            visit_Block(node->childs[0]);
            break;
        case Leaf:
            switch(node->childs[0]->lexToken->tokenType){
                case IFTK:
                    visit_IfStmt(node);
                    break;
                case WHILETK:
                    visit_WhileStmt(node);
                    break;
                case SWITCHTK:
                    visit_SwitchStmt(node);
                    break;
                case BREAKTK:
                    visit_BreakStmt(node);
                    break;
                case CONTINUETK:
                    visit_ContinueStmt(node);
                    break;
                case RETURNTK:
                    visit_ReturnStmt(node);
                    break;
                case PRINTFTK:
                    visit_PrintfStmt(node);
                    break;
                default:
                    break;
            }
            break;
        default:
            break;
    }
}

void IRGenerator::visit_AssignStmt(const ParToken * node){
}

void IRGenerator::visit_ExpStmt(const ParToken * node){
}

void IRGenerator::visit_IfStmt(const ParToken * node){
}

void IRGenerator::visit_WhileStmt(const ParToken * node){
}

void IRGenerator::visit_SwitchStmt(const ParToken * node){
}

void IRGenerator::visit_CaseStmt(const ParToken * node){
}

void IRGenerator::visit_BreakStmt(const ParToken * node){
}

void IRGenerator::visit_ContinueStmt(const ParToken * node){
}

void IRGenerator::visit_ReturnStmt(const ParToken * node){
}

void IRGenerator::visit_PrintfStmt(const ParToken * node){
}

IROperand IRGenerator::visit_FuncCall(const ParToken * node){
    return make_empty();
}

IROperand IRGenerator::visit_Exp(const ParToken * node){
    return make_empty();
}

IROperand IRGenerator::visit_BinaryExp(const ParToken * node){
    return make_empty();
}

IROperand IRGenerator::visit_LVal(const ParToken * node){
    return make_empty();
}

bool IRGenerator::is_Array(SymTokenKind type){
    return type==IntArray||type==CharArray||type==ConstIntArray||type==ConstCharArray
        ||type==StaticIntArray||type==StaticCharArray;
}

int IRGenerator::get_NumberValue(const LexToken * token){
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

const LexToken * IRGenerator::find_leaf(const ParToken * node,LexTokenKind type){
    for(auto ch:node->childs){
        if(ch->type==Leaf){
            if(ch->lexToken->tokenType==type) return ch->lexToken;
        }
    }
    return nullptr;
}

const ParToken * IRGenerator::find_child(const ParToken * node,ParTokenKind type){
    for(auto ch:node->childs){
        if(ch->type==type) return ch;
    }
    return nullptr;
}
