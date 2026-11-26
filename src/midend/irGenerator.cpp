#include "irGenerator.h"

const char * IRTokenKindName(IRTokenKind kind){
    #define X(name,num,str) [num]=str,
    static const char * irTokenName[]={
        #include "../config/ir_token.def"
    };
    #undef X
    if(kind<0||kind>=ITK_COUNT) return "Error";
    return irTokenName[kind];
}
// ### 表达式类
// 对应形式：`Z = X op Y` 与 `Z = op X`
// | 类别               | 字段（result / left / right） | 输出示例        |
// | ------------------ | ----------------------------- | --------------- |
// | `IrAdd` 等五个算术 | 结果 / 左操作数 / 右操作数    | `#t1 = a + b`   |
// | `IrNeg`、`IrNot`   | 结果 / 操作数 / 空            | `#t1 = -a`      |
// | `IrCast`           | 结果 / 被转换值 / 目标类型    | `#t1 = (int) a` |
// | `IrAssign`         | 结果 / 值 / 空                | `c = 10`        |
// `IrCast` 的 `right` 是 `Int` 或 `Char` 的编号，打印时映射为 `(int)`、`(char)`
// ### 函数类
// | 类别        | 字段（result / left / right）  | 输出示例           |
// | ----------- | ------------------------------ | ------------------ |
// | `IrFunc`    | 函数符号 / 空 / 空             | `func int foo`     |
// | `IrPara`    | 形参符号 / 空 / 空             | `para int a`       |
// | `IrPush`    | 空 / 实参 / 空                 | `push #t2`         |
// | `IrCall`    | 空 / 函数符号 / 空             | `call foo`         |
// | `IrLoadRet` | 结果 / 空 / 空                 | `#t3 = RET`        |
// | `IrRet`     | 空 / 返回值 / 空（空返回全空） | `ret #t1` 或 `ret` |
// ### 声明类
// | 类别      | 字段（result / left / right） | 输出示例       |
// | --------- | ----------------------------- | -------------- |
// | `IrVar`   | 变量符号 / 空 / 空            | `var int i`    |
// | `IrConst` | 常量符号 / 空 / 空            | `const int c`  |
// | `IrArr`   | 数组符号 / 长度 / 空          | `arr int a[4]` |
// | `IrStr`   | 字符串编号 / 数组符号 / 空    | `str s1 "abc"` |
// ### 分支和跳转类
// | 类别               | 字段（result / left / right） | 输出示例   |
// | ------------------ | ----------------------------- | ---------- |
// | `IrLabel`          | 标签编号 / 空 / 空            | `L3:`      |
// | `IrCmp`            | 空 / 左操作数 / 右操作数      | `cmp a, 1` |
// | `IrBeq` 到 `IrBge` | 空 / 标签编号 / 空            | `bne L4`   |
// | `IrGoto`           | 空 / 标签编号 / 空            | `goto L2`  |
// ### 数组类
// | 类别         | 字段（result / left / right） | 输出示例       |
// | ------------ | ----------------------------- | -------------- |
// | `IrArrStore` | 数组符号 / 下标 / 值          | `a[2] = #t1`   |
// | `IrArrLoad`  | 结果 / 数组符号 / 下标        | `#t4 = a[#t2]` |


const char * SymTokenKindTypeName(SymTokenKind kind){
    switch(kind){
        case Char:
        case ConstChar:
        case StaticChar:
        case CharArray:
        case ConstCharArray:
        case StaticCharArray:
        case CharFunc:
            return "char";
        case VoidFunc:
            return "void";
        default:
            return "int";
    }
}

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

// struct LexToken {
//     LexTokenKind tokenType;
//     string raw_string;
//     int line_num;
// };

IROperand IRGenerator::new_temp(SymTokenKind type){
    LexToken ident{IDENFR,"#t"+to_string(tempCount),0};
    SymToken * symbol=symbolManager.insert_SymToken(type,&ident,monostate());
    emit(IrVar,make_symbol(symbol),make_empty(),make_empty());
    tempCount++;
    return make_symbol(symbol);
}

IROperand IRGenerator::new_label(){
    return {IROperandImm,nullptr,labelCount++};
}

IROperand IRGenerator::new_str(const string & str){
    strList.push_back(str);
    return {IROperandImm,nullptr,(int)strList.size()-1};
}

IROperand IRGenerator::make_empty(){
    return {IROperandEmpty,nullptr,0,STK_COUNT};
}
IROperand IRGenerator::make_symbol(SymToken * symbol){
    return {IROperandSymbol,symbol,0,get_ValueType(symbol->type)};
}

IROperand IRGenerator::make_imm(int value,SymTokenKind type){
    return {IROperandImm,nullptr,value,type};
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

void IRGenerator::visit_Decl(const ParToken * node){  //注意,这个Decl不是语法中的那个Decl,就是VarDecl和ConstDecl层级了
    for(auto & ch:node->childs){
        if(ch->type==VarDef||ch->type==ConstDef){
            visit_VarDef(ch);
        }
    }
}

void IRGenerator::visit_VarDef(const ParToken * node){
    const LexToken * ident=find_leaf(node,IDENFR);
    SymToken * symbol=symbolManager.find_SymToken(ident->raw_string);
    const ParToken * initVal=find_child(node,ConstInitVal);
    if(initVal==nullptr) initVal=find_child(node,InitVal);
    if(!is_Array(symbol)){
        if(is_Const(symbol)){
            emit(IrConst,make_symbol(symbol),make_empty(),make_empty());
        }else{
            emit(IrVar,make_symbol(symbol),make_empty(),make_empty());
        }
        if(initVal){
            IROperand value=visit_Exp(find_child(initVal,Exp));
            emit(IrAssign,make_symbol(symbol),value,make_empty());
        }
    }else{
        int length =get_ConstExpValue(find_child(node,ConstExp));
        emit(IrArr,make_symbol(symbol),make_imm(length),make_empty());
        if(initVal){
            visit_InitVal(initVal,symbol);   
        }
    }
}

void IRGenerator::visit_InitVal(const ParToken * node,SymToken * symbol){  //字符串或者数组,表达式已经处理了啊
    const LexToken * str=find_leaf(node,STRCON);
    if(str){ //字符串
        IROperand id = new_str(str->raw_string);
        emit(IrStr,id,make_symbol(symbol),make_empty());
    }else{
        int index=0;
        for (auto & ch : node->childs)
        {
            if(node->type==Exp){
                IROperand value=visit_Exp(find_child(node,Exp));
                emit(IrArrStore,make_symbol(symbol),make_imm(index),value);
                index++;
            }
        }
    }
}

void IRGenerator::visit_FuncDef(const ParToken * node,bool isMain){
    string ident=isMain ? "Main": find_leaf(node,IDENFR)->raw_string;
    SymToken * symbol =symbolManager.find_SymToken(ident);
    emit(IrFunc,make_symbol(symbol),make_empty(),make_empty());
    const ParToken * FFPs=find_child(node ,FuncFParams);
    if(FFPs){
        for (auto & FFP : FFPs->childs){
            const LexToken * ident=find_leaf(FFP,IDENFR);
            SymToken * ffp_symbol = symbolManager.find_SymToken(ident->raw_string);
            emit(IrPara,make_symbol(ffp_symbol),make_empty(),make_empty());
        }
    }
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
    const ParToken * lval =  find_child(node,LVal);
    string ident =find_leaf(lval,IDENFR)->raw_string;
    SymToken * symbol =symbolManager.find_SymToken(ident);
    IROperand  result_exp = visit_Exp( find_child(node ,Exp));
    if(is_Array(symbol)){
        const ParToken * exp = find_child(lval,Exp);
        emit(IrArrStore,make_symbol(symbol),make_imm(get_ConstExpValue(exp)),result_exp);
    }else {
        emit(IrAssign,make_symbol(symbol),result_exp,make_empty());
    }
}

void IRGenerator::visit_ExpStmt(const ParToken * node){
    if(node->childs.size()==1) return; //只有分号没有表达式
    visit_Exp(find_child(node,Exp));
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
    switch(node->type){
    case Exp:
    case Cond:
    case ConstExp:
        return visit_Exp(node->childs[0]);
    case PrimaryExp:
        return visit_Exp(node->childs[node->childs[0]->type==Leaf?1:0]);  //可能是括号表达式或者就是Lval和Number
    case Number:{
        const LexToken * token=node->childs[0]->lexToken;
        SymTokenKind type=token->tokenType==INTCON?Int:Char;
        return make_imm(get_NumberValue(token),type);
    }
    case LVal:
        return visit_LVal(node);
    case UnaryExp:{
        if(node->childs[0]->type==PrimaryExp) return visit_Exp(node->childs[0]);  //基本表达式,继续就行
        if(node->childs[0]->type==Leaf&&node->childs[0]->lexToken->tokenType==IDENFR) return visit_FuncCall(node);
        //函数调用
        const ParToken * castType=find_child(node,BType);
        IROperand source = visit_Exp(find_child(node,UnaryExp));
        IROperand result;
        if(castType!=nullptr){   //这是显式类型转换
            SymTokenKind target=castType->childs[0]->lexToken->tokenType==INTTK?Int:Char;
            result=new_temp(target);
            emit(IrCast,result,source,make_imm(target));
            return result;
        }else{     //这是在叠一元运算符,+-!
            IRTokenKind op;
            const ParToken * unaryOp=node->childs[0];
            if(find_leaf(unaryOp,PLUS)!=nullptr){   //+
                return source;
            }else if(find_leaf(unaryOp,MINU)!=nullptr){  // -
                result = new_temp(source.type);
                op=IrNeg;
            }else{   // !
                result = new_temp(Int);
                op=IrNot;
            }
            emit(op,result,source,make_empty());
            return result;
        }
    }
    case MulExp:
    case AddExp:
    case RelExp:
    case EqExp:
    case LAndExp:
    case LOrExp:
        return visit_BinaryExp(node);
    default:
        return make_empty();
}
    return make_empty();
}

IROperand IRGenerator::visit_BinaryExp(const ParToken * node){
    return make_empty();
}

IROperand IRGenerator::visit_LVal(const ParToken * node){
    const LexToken * ident=find_leaf(node,IDENFR);
    SymToken * symbol=symbolManager.find_SymToken(ident->raw_string);
    SymTokenKind type=get_ValueType(symbol->type);
    const ParToken * index=find_child(node,Exp);
    if(index==nullptr) return make_symbol(symbol);

    SymTokenKind elementType=type==IntArray?Int:Char;
    IROperand indexValue=visit_Exp(index);
    IROperand result=new_temp(elementType);
    emit(IrArrLoad,result,make_symbol(symbol),indexValue);
    return result;
}

bool IRGenerator::is_Array(const SymToken * symbol){
    SymTokenKind type=symbol->type;
    return type==IntArray||type==CharArray||type==ConstIntArray||type==ConstCharArray
        ||type==StaticIntArray||type==StaticCharArray;
}

bool IRGenerator::is_Const(const SymToken * symbol){
    SymTokenKind type=symbol->type;
    return type==ConstInt||type==ConstChar||type==ConstIntArray||type==ConstCharArray;
}

bool IRGenerator::is_Static(const SymToken * symbol){
    SymTokenKind type=symbol->type;
    return type==StaticInt||type==StaticChar||type==StaticIntArray||type==StaticCharArray;
}

SymTokenKind IRGenerator::get_ValueType(SymTokenKind type){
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

int IRGenerator::get_ConstExpValue(const ParToken * node){
    return 0;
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
