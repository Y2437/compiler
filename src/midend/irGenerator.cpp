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
    labelCount(0),
    breakStack(),
    continueStack()
{
}

void IRGenerator::scan_ir(const ParToken * parTreeRoot){
    symbolManager.reset_Scope();
    visit_node(parTreeRoot);
}

void IRGenerator::report_ir(FILE * out){
    auto print_operand=[out](const IROperand & operand){
        if(operand.kind==IROperandSymbol) fprintf(out,"%s",operand.symbol->ident.c_str());
        else if(operand.kind==IROperandImm) fprintf(out,"%d",operand.value);
    };
    auto print_type=[out](const SymToken * symbol){
        fprintf(out,"%s",SymTokenKindTypeName(symbol->type));
    };
    for(const auto & code:irCodeList){
        switch(code.op){
            case IrAdd:
            case IrSub:
            case IrMul:
            case IrDiv:
            case IrMod:
                print_operand(code.result);
                fprintf(out," = ");
                print_operand(code.left);
                fprintf(out," %s ",IRTokenKindName(code.op));
                print_operand(code.right);
                fprintf(out,"\n");
                break;
            case IrNeg:
            case IrNot:
                print_operand(code.result);
                fprintf(out," = %s",IRTokenKindName(code.op));
                print_operand(code.left);
                fprintf(out,"\n");
                break;
            case IrCast:
                print_operand(code.result);
                fprintf(out," = (%s) ",code.right.value==Char?"char":"int");
                print_operand(code.left);
                fprintf(out,"\n");
                break;
            case IrAssign:
                print_operand(code.result);
                fprintf(out," = ");
                print_operand(code.left);
                fprintf(out,"\n");
                break;
            case IrFunc:
                fprintf(out,"func ");
                print_type(code.result.symbol);
                fprintf(out," ");
                print_operand(code.result);
                fprintf(out,"\n");
                break;
            case IrPara:
                fprintf(out,"para ");
                print_type(code.result.symbol);
                fprintf(out," ");
                print_operand(code.result);
                fprintf(out,"\n");
                break;
            case IrPush:
                fprintf(out,"push ");
                if(code.left.kind==IROperandImm&&code.left.type==STK_COUNT){
                    fprintf(out,"s%d",code.left.value);
                }else{
                    print_operand(code.left);
                }
                fprintf(out,"\n");
                break;
            case IrCall:
                fprintf(out,"call ");
                print_operand(code.left);
                fprintf(out,"\n");
                break;
            case IrLoadRet:
                print_operand(code.result);
                fprintf(out," = RET\n");
                break;
            case IrRet:
                fprintf(out,"ret");
                if(code.left.kind!=IROperandEmpty){
                    fprintf(out," ");
                    print_operand(code.left);
                }
                fprintf(out,"\n");
                break;
            case IrVar:
            case IrConst:
                fprintf(out,"%s ",code.op==IrVar?"var":"const");
                print_type(code.result.symbol);
                fprintf(out," ");
                print_operand(code.result);
                fprintf(out,"\n");
                break;
            case IrLabel:
                fprintf(out,"L%d:\n",code.result.value);
                break;
            case IrCmp:
                fprintf(out,"cmp ");
                print_operand(code.left);
                fprintf(out,", ");
                print_operand(code.right);
                fprintf(out,"\n");
                break;
            case IrBeq:
            case IrBne:
            case IrBlt:
            case IrBle:
            case IrBgt:
            case IrBge:
            case IrGoto:
                fprintf(out,"%s L%d\n",IRTokenKindName(code.op),code.left.value);
                break;
            case IrArrStore:
                print_operand(code.result);
                fprintf(out,"[");
                print_operand(code.left);
                fprintf(out,"] = ");
                print_operand(code.right);
                fprintf(out,"\n");
                break;
            case IrArr:
                fprintf(out,"arr ");
                print_type(code.result.symbol);
                fprintf(out," ");
                print_operand(code.result);
                fprintf(out,"[%d]\n",code.left.value);
                break;
            case IrArrLoad:
                print_operand(code.result);
                fprintf(out," = ");
                print_operand(code.left);
                fprintf(out,"[");
                print_operand(code.right);
                fprintf(out,"]\n");
                break;
            case IrStr:
                fprintf(out,"str s%d %s\n",code.result.value,strList[code.result.value].c_str());
                break;
            default:
                break;
        }
    }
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
    return {IROperandImm,nullptr,labelCount++,STK_COUNT};
}

IROperand IRGenerator::new_str(const string & str){
    strList.push_back(str);
    return {IROperandImm,nullptr,(int)strList.size()-1,STK_COUNT};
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
            const ParToken * exp=find_child(initVal,Exp);
            if(exp==nullptr) exp=find_child(initVal,ConstExp);
            bool compileTime=is_Const(symbol)||is_Static(symbol)||symbolManager.is_Global();
            IROperand value;
            if(compileTime){
                value=make_imm(get_ConstExpValue(exp).value,get_ValueType(symbol->type));
            }else{
                value=visit_Exp(exp);
            }
            if(is_Const(symbol)) symbol->constValues={value.value};
            emit(IrAssign,make_symbol(symbol),value,make_empty());
        }
    }else{
        int length=get_ConstExpValue(find_child(node,ConstExp)).value;
        symbol->arrayLength=length;
        if(is_Const(symbol)) symbol->constValues.assign(length,0);
        emit(IrArr,make_symbol(symbol),make_imm(length),make_empty());
        if(initVal){
            visit_InitVal(initVal,symbol);
        }
    }
}

void IRGenerator::visit_InitVal(const ParToken * node,SymToken * symbol){  //字符串或者数组,表达式已经处理了啊
    const LexToken * str=find_leaf(node,STRCON);
    if(str){ //字符串
        if(is_Const(symbol)){
            size_t pos=1;
            size_t index=0;
            while(pos+1<str->raw_string.size()&&index<symbol->constValues.size()){
                size_t length=str->raw_string[pos]=='\\'?2:1;
                LexToken token{CHARCON,str->raw_string.substr(pos-1,length+1),0};
                symbol->constValues[index++]=get_NumberValue(&token);
                pos+=length;
            }
        }
        IROperand id = new_str(str->raw_string);
        emit(IrStr,id,make_symbol(symbol),make_empty());
    }else{
        int index=0;
        bool compileTime=is_Const(symbol)||is_Static(symbol)||symbolManager.is_Global();
        for(auto & ch:node->childs){
            if(ch->type!=Exp&&ch->type!=ConstExp) continue;
            IROperand value;
            if(compileTime){
                value=make_imm(get_ConstExpValue(ch).value,get_ValueType(symbol->type)==IntArray?Int:Char);
            }else{
                value=visit_Exp(ch);
            }
            if(is_Const(symbol)&&index<(int)symbol->constValues.size()){
                symbol->constValues[index]=value.value;
            }
            emit(IrArrStore,make_symbol(symbol),make_imm(index),value);
            index++;
        }
        SymTokenKind elementType=get_ValueType(symbol->type)==IntArray?Int:Char;
        while(index<symbol->arrayLength){
            IROperand value=make_imm(0,elementType);
            emit(IrArrStore,make_symbol(symbol),make_imm(index),value);
            index++;
        }
    }
}

void IRGenerator::visit_FuncDef(const ParToken * node,bool isMain){
    string ident=isMain?"main":find_leaf(node,IDENFR)->raw_string;
    SymToken * symbol=symbolManager.find_SymToken(ident);
    emit(IrFunc,make_symbol(symbol),make_empty(),make_empty());
    symbolManager.push_Scope();
    const ParToken * FFPs=find_child(node,FuncFParams);
    if(FFPs){
        for(auto & FFP:FFPs->childs){
            if(FFP->type!=FuncFParam) continue;
            const LexToken * ident=find_leaf(FFP,IDENFR);
            SymToken * ffp_symbol=symbolManager.find_SymToken(ident->raw_string);
            emit(IrPara,make_symbol(ffp_symbol),make_empty(),make_empty());
        }
    }
    visit_Block_Inside(find_child(node,Block));
    symbolManager.pop_Scope();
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
        const ParToken * exp=find_child(lval,Exp);
        IROperand index=visit_Exp(exp);
        emit(IrArrStore,make_symbol(symbol),index,result_exp);
    }else {
        emit(IrAssign,make_symbol(symbol),result_exp,make_empty());
    }
}

void IRGenerator::visit_ExpStmt(const ParToken * node){
    if(node->childs.size()==1) return; //只有分号没有表达式
    visit_Exp(find_child(node,Exp));
}
void IRGenerator::visit_Cond(const ParToken * node,IROperand falseLabel){
    if(node->type==Cond){
        visit_Cond(node->childs[0],falseLabel);
        return;
    }
    if(node->type==LAndExp){
        if(node->childs.size()==1){
            visit_Cond(node->childs[0],falseLabel);
            return;
        }
        visit_Cond(node->childs[0],falseLabel);
        visit_Cond(node->childs[2],falseLabel);
        return;
    }
    if(node->type==LOrExp){
        if(node->childs.size()==1){
            visit_Cond(node->childs[0],falseLabel);
            return;
        }
        IROperand nextLabel=new_label();
        IROperand trueLabel=new_label();
        visit_Cond(node->childs[0],nextLabel);
        emit(IrGoto,make_empty(),trueLabel,make_empty());
        emit(IrLabel,nextLabel,make_empty(),make_empty());
        visit_Cond(node->childs[2],falseLabel);
        emit(IrLabel,trueLabel,make_empty(),make_empty());
        return;
    }
    if((node->type==RelExp||node->type==EqExp)&&node->childs.size()==3){
        IROperand left=visit_Exp(node->childs[0]);
        IROperand right=visit_Exp(node->childs[2]);
        IRTokenKind branch;
        switch(node->childs[1]->lexToken->tokenType){
            case LSS: branch=IrBge; break;
            case GRE: branch=IrBle; break;
            case LEQ: branch=IrBgt; break;
            case GEQ: branch=IrBlt; break;
            case EQL: branch=IrBne; break;
            case NEQ: branch=IrBeq; break;
            default: return;
        }
        emit(IrCmp,make_empty(),left,right);
        emit(branch,make_empty(),falseLabel,make_empty());
        return;
    }
    if((node->type==RelExp||node->type==EqExp)&&node->childs.size()==1){
        visit_Cond(node->childs[0],falseLabel);
        return;
    }
    IROperand value=visit_Exp(node);
    emit(IrCmp,make_empty(),value,make_imm(0,value.type));
    emit(IrBeq,make_empty(),falseLabel,make_empty());
}

void IRGenerator::visit_IfStmt(const ParToken * node){
    IROperand elseLabel=new_label();
    visit_Cond(find_child(node,Cond),elseLabel);
    vector<const ParToken *> statements;
    for(auto & ch:node->childs){
        if(ch->type==Stmt) statements.push_back(ch);
    }
    visit_Stmt(statements[0]);
    if(statements.size()==2){
        IROperand endLabel=new_label();
        emit(IrGoto,make_empty(),endLabel,make_empty());
        emit(IrLabel,elseLabel,make_empty(),make_empty());
        visit_Stmt(statements[1]);
        emit(IrLabel,endLabel,make_empty(),make_empty());
    }else{
        emit(IrLabel,elseLabel,make_empty(),make_empty());
    }
}

void IRGenerator::visit_WhileStmt(const ParToken * node){
    IROperand beginLabel=new_label();
    IROperand endLabel=new_label();
    emit(IrLabel,beginLabel,make_empty(),make_empty());
    visit_Cond(find_child(node,Cond),endLabel);
    breakStack.push_back(endLabel);
    continueStack.push_back(beginLabel);
    for(auto & ch:node->childs){
        if(ch->type==Stmt) visit_Stmt(ch);
    }
    continueStack.pop_back();
    breakStack.pop_back();
    emit(IrGoto,make_empty(),beginLabel,make_empty());
    emit(IrLabel,endLabel,make_empty(),make_empty());
}

void IRGenerator::visit_SwitchStmt(const ParToken * node){
    IROperand value=visit_Exp(find_child(node,Exp));
    IROperand endLabel=new_label();
    IROperand defaultLabel=make_empty();
    vector<const ParToken *> cases;
    vector<IROperand> caseLabels;
    bool hasDefault=false;
    for(auto & ch:node->childs){
        if(ch->type!=CaseStmt) continue;
        cases.push_back(ch);
        caseLabels.push_back(new_label());
        const ParToken * number=find_child(ch,Number);
        if(number==nullptr){
            defaultLabel=caseLabels.back();
            hasDefault=true;
            continue;
        }
        const LexToken * token=number->childs[0]->lexToken;
        SymTokenKind type=token->tokenType==INTCON?Int:Char;
        emit(IrCmp,make_empty(),value,make_imm(get_NumberValue(token),type));
        emit(IrBeq,make_empty(),caseLabels.back(),make_empty());
    }
    emit(IrGoto,make_empty(),hasDefault?defaultLabel:endLabel,make_empty());
    breakStack.push_back(endLabel);
    for(size_t i=0;i<cases.size();i++){
        emit(IrLabel,caseLabels[i],make_empty(),make_empty());
        visit_CaseStmt(cases[i]);
    }
    breakStack.pop_back();
    emit(IrLabel,endLabel,make_empty(),make_empty());
}

void IRGenerator::visit_CaseStmt(const ParToken * node){
    for(auto & ch:node->childs){
        if(ch->type==Stmt) visit_Stmt(ch);
    }
}

void IRGenerator::visit_BreakStmt(const ParToken *){
    if(!breakStack.empty()){
        emit(IrGoto,make_empty(),breakStack.back(),make_empty());
    }
}

void IRGenerator::visit_ContinueStmt(const ParToken *){
    if(!continueStack.empty()){
        emit(IrGoto,make_empty(),continueStack.back(),make_empty());
    }
}

void IRGenerator::visit_ReturnStmt(const ParToken * node){
    const ParToken * exp=find_child(node,Exp);
    if(exp==nullptr){
        emit(IrRet,make_empty(),make_empty(),make_empty());
        return;
    }
    IROperand value=visit_Exp(exp);
    emit(IrRet,make_empty(),value,make_empty());
}

void IRGenerator::visit_PrintfStmt(const ParToken * node){
    vector<IROperand> params;
    for(auto & ch:node->childs){
        if(ch->type==Exp) params.push_back(visit_Exp(ch));
    }
    IROperand format=new_str(find_leaf(node,STRCON)->raw_string);
    emit(IrPush,make_empty(),format,make_empty());
    for(auto & param:params){
        emit(IrPush,make_empty(),param,make_empty());
    }
    SymToken * symbol=symbolManager.find_SymToken("printf");
    emit(IrCall,make_empty(),make_symbol(symbol),make_empty());
}

IROperand IRGenerator::visit_FuncCall(const ParToken * node){
    const LexToken * ident=find_leaf(node,IDENFR);
    SymToken * symbol=symbolManager.find_SymToken(ident->raw_string);
    const ParToken * params=find_child(node,FuncRParams);
    if(params!=nullptr){
        for(auto & ch:params->childs){
            if(ch->type!=Exp) continue;
            IROperand param=visit_Exp(ch);
            emit(IrPush,make_empty(),param,make_empty());
        }
    }
    emit(IrCall,make_empty(),make_symbol(symbol),make_empty());
    SymTokenKind returnType=get_ValueType(symbol->type);
    if(returnType==VoidFunc) return make_empty();
    IROperand result=new_temp(returnType);
    emit(IrLoadRet,result,make_empty(),make_empty());
    return result;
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
            SymTokenKind target=castType->childs[0]->lexToken->tokenType==INTTK?Int:Char;  //直接拿到!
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
    if(node->childs.size()==1) return visit_Exp(node->childs[0]);
    if(node->type==RelExp||node->type==EqExp||node->type==LAndExp||node->type==LOrExp){
        IROperand result=new_temp(Int);
        IROperand falseLabel=new_label();
        IROperand endLabel=new_label();
        visit_Cond(node,falseLabel);
        emit(IrAssign,result,make_imm(1,Int),make_empty());
        emit(IrGoto,make_empty(),endLabel,make_empty());
        emit(IrLabel,falseLabel,make_empty(),make_empty());
        emit(IrAssign,result,make_imm(0,Int),make_empty());
        emit(IrLabel,endLabel,make_empty(),make_empty());
        return result;
    }
    IROperand left=visit_Exp(node->childs[0]);
    IROperand right=visit_Exp(node->childs[2]);
    IRTokenKind op;
    switch(node->childs[1]->lexToken->tokenType){
        case PLUS: op=IrAdd; break;
        case MINU: op=IrSub; break;
        case MULT: op=IrMul; break;
        case DIV: op=IrDiv; break;
        case MOD: op=IrMod; break;
        default: return make_empty();
    }
    IROperand result=new_temp(left.type);
    emit(op,result,left,right);
    return result;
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

ConstExpValue IRGenerator::get_ConstExpValue(const ParToken * node){
    if(node==nullptr) return {0,Int};
    switch(node->type){
        case Exp:
        case Cond:
        case ConstExp:
            return get_ConstExpValue(node->childs[0]);
        case PrimaryExp:
            return get_ConstExpValue(node->childs[node->childs[0]->type==Leaf?1:0]);
        case Number:{
            const LexToken * token=node->childs[0]->lexToken;
            SymTokenKind type=token->tokenType==CHARCON?Char:Int;
            return {get_NumberValue(token),type};
        }
        case LVal:{
            const LexToken * ident=find_leaf(node,IDENFR);
            SymToken * symbol=ident==nullptr?nullptr:symbolManager.find_SymToken(ident->raw_string);
            if(symbol==nullptr) return {0,Int};
            SymTokenKind valueType=get_ValueType(symbol->type);
            const ParToken * index=find_child(node,Exp);
            if(index==nullptr){   //不是数组元素,取整个符号
                SymTokenKind type=valueType==Char?Char:Int;
                if(symbol->constValues.empty()) return {0,type};
                return {symbol->constValues[0],type};
            }
            SymTokenKind elementType=valueType==CharArray?Char:Int;
            int i=get_ConstExpValue(index).value;
            if(symbol->constValues.empty()||i<0||i>=(int)symbol->constValues.size()) return {0,elementType};
            return {symbol->constValues[i],elementType};
        }
        case UnaryExp:{
            if(node->childs[0]->type==PrimaryExp) return get_ConstExpValue(node->childs[0]);
            if(node->childs[0]->type==Leaf&&node->childs[0]->lexToken->tokenType==IDENFR){   //函数调用
                SymToken * symbol=symbolManager.find_SymToken(node->childs[0]->lexToken->raw_string);
                return {0,(symbol!=nullptr&&symbol->type==CharFunc)?Char:Int};
            }
            const ParToken * castType=find_child(node,BType);
            ConstExpValue source=get_ConstExpValue(find_child(node,UnaryExp));
            if(castType!=nullptr){   //这是显式类型转换
                if(castType->childs[0]->lexToken->tokenType==CHARTK) return {source.value&255,Char};
                return {source.value,Int};
            }
            const ParToken * unaryOp=node->childs[0];
            if(find_leaf(unaryOp,MINU)!=nullptr){   //负号,char的运算结果取低8位
                int result=-source.value;
                if(source.type==Char) result&=255;
                return {result,source.type==Char?Char:Int};
            }
            if(find_leaf(unaryOp,NOT)!=nullptr) return {!source.value?1:0,Int};
            return {source.value,source.type==Char?Char:Int};
        }
        case MulExp:
        case AddExp:
        case RelExp:
        case EqExp:
        case LAndExp:
        case LOrExp:{
            if(node->childs.size()==1) return get_ConstExpValue(node->childs[0]);
            ConstExpValue left=get_ConstExpValue(node->childs[0]);
            ConstExpValue right=get_ConstExpValue(node->childs[2]);
            int result=0;
            switch(node->childs[1]->lexToken->tokenType){
                case PLUS: result=left.value+right.value; break;
                case MINU: result=left.value-right.value; break;
                case MULT: result=left.value*right.value; break;
                case DIV: result=right.value==0?0:left.value/right.value; break;
                case MOD: result=right.value==0?0:left.value%right.value; break;
                case LSS: return {left.value<right.value?1:0,Int};
                case GRE: return {left.value>right.value?1:0,Int};
                case LEQ: return {left.value<=right.value?1:0,Int};
                case GEQ: return {left.value>=right.value?1:0,Int};
                case EQL: return {left.value==right.value?1:0,Int};
                case NEQ: return {left.value!=right.value?1:0,Int};
                case AND: return {(left.value!=0&&right.value!=0)?1:0,Int};
                case OR: return {(left.value!=0||right.value!=0)?1:0,Int};
                default: return {0,Int};
            }
            if(node->type==MulExp||node->type==AddExp){   //char的算术结果取低8位,类型跟左操作数
                if(left.type==Char) result&=255;
                return {result,left.type==Char?Char:Int};
            }
            return {result,Int};
        }
        default:
            return {0,Int};
    }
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
        case '"': return '"';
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
