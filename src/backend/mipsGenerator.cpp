#include "mipsGenerator.h"
#include <cctype>

MipsGenerator::MipsGenerator(vector<IRCode> & irCodeList,vector<string> & strList):
    irCodeList(irCodeList),
    strList(strList),
    out(nullptr),
    stackOffsets(),
    frameSizes(),
    dataValues(),
    initializationCodes(),
    parameters(),
    dataSymbolList(),
    pushStack(),
    curFunc(nullptr),
    paramCount(0)
{
}

int MipsGenerator::align_word(int size){
    return (size+3)&~3;
}

bool MipsGenerator::is_Array(const SymToken * symbol){
    SymTokenKind type=get_ValueType(symbol->type);
    return type==IntArray||type==CharArray;
}

bool MipsGenerator::is_Char(const SymToken * symbol){
    return get_ValueType(symbol->type)==Char;
}

bool MipsGenerator::is_CharArray(const SymToken * symbol){
    return get_ValueType(symbol->type)==CharArray;
}

bool MipsGenerator::is_Static(const SymToken * symbol){
    SymTokenKind type=symbol->type;
    return type==StaticInt||type==StaticChar||type==StaticIntArray||type==StaticCharArray;
}

bool MipsGenerator::is_Data(const SymToken * symbol){
    return symbol->scopeNum==0||is_Static(symbol);
}

SymTokenKind MipsGenerator::get_ValueType(SymTokenKind type){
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

string MipsGenerator::get_DataLabel(const SymToken * symbol){
    if(symbol->scopeNum==0) return symbol->ident;
    return symbol->ident+"_"+to_string(symbol->scopeNum);
}

vector<int> MipsGenerator::get_StringBytes(const string & str){
    vector<int> bytes;
    if(str.size()<2) return bytes;
    size_t pos=1;
    while(pos+1<str.size()){
        unsigned char ch=str[pos++];
        if(ch!='\\'||pos+1>str.size()){
            bytes.push_back(ch);
            continue;
        }
        if(pos>=str.size()-1){
            bytes.push_back(ch);
            break;
        }
        char escaped=str[pos++];
        switch(escaped){
            case 'a': bytes.push_back('\a'); break;
            case 'b': bytes.push_back('\b'); break;
            case 'f': bytes.push_back('\f'); break;
            case 'n': bytes.push_back('\n'); break;
            case 'r': bytes.push_back('\r'); break;
            case 't': bytes.push_back('\t'); break;
            case 'v': bytes.push_back('\v'); break;
            case '0': bytes.push_back(0); break;
            case '\\': bytes.push_back('\\'); break;
            case '\'': bytes.push_back('\''); break;
            case '"': bytes.push_back('"'); break;
            default: bytes.push_back((unsigned char)escaped); break;
        }
    }
    return bytes;
}

void MipsGenerator::alloc_Data(SymToken * symbol,int length){
    dataSymbolList.push_back(symbol);
    dataValues[symbol].assign(length,0);
}

void MipsGenerator::scan_mips(){
    SymToken * func=nullptr;
    SymToken * curInitSymbol=nullptr;
    int offset=8;
    for(const auto & code:irCodeList){
        if(code.op==IrFunc){
            scan_Func(code,func,offset);
            curInitSymbol=nullptr;
            continue;
        }else if(code.op!=IrVar&&code.op!=IrConst&&code.op!=IrArr&&code.op!=IrPara){
            scan_Alloc(code,func,offset,curInitSymbol);
        }else 
            scan_Initialization(code,curInitSymbol);
    }
    if(func!=nullptr) frameSizes[func]=align_word(offset);
}

void MipsGenerator::scan_Func(const IRCode & code,SymToken *& func,int & offset){
    if(func!=nullptr) frameSizes[func]=align_word(offset);
    func=code.result.symbol;
    offset=8;
}

void MipsGenerator::scan_Alloc(const IRCode & code,SymToken * func,int & offset,SymToken *& curInitSymbol){
    SymToken * symbol=code.result.symbol;
    curInitSymbol=nullptr;
    if(is_Data(symbol)){
        int length=code.op==IrArr?code.left.value:1;
        alloc_Data(symbol,length);
        curInitSymbol=symbol;
        return;
    }
    if(func==nullptr) return;
    if(code.op==IrPara) parameters[symbol]=true;
    stackOffsets[symbol]=offset;
    if(code.op==IrArr){
        int elementSize=is_CharArray(symbol)?1:4;
        offset+=elementSize*code.left.value;
    }else{
        offset+=4;
    }
    offset=align_word(offset);
}

void MipsGenerator::scan_Initialization(const IRCode & code,SymToken *& curInitSymbol){
    if(curInitSymbol==nullptr) return;
    if(code.op==IrAssign&&code.result.symbol==curInitSymbol){
        scan_AssignInitialization(code,curInitSymbol);
    }else if(code.op==IrArrStore&&code.result.symbol==curInitSymbol){
        scan_ArrInitialization(code,curInitSymbol);
    }else if(code.op==IrStr&&code.left.symbol==curInitSymbol){
        scan_StrInitialization(code,curInitSymbol);
    }else{
        curInitSymbol=nullptr;
    }
}

void MipsGenerator::scan_AssignInitialization(const IRCode & code,SymToken *& curInitSymbol){
    initializationCodes[&code]=true;
    if(code.left.kind==IROperandImm){
        dataValues[curInitSymbol][0]=code.left.value;
    }
    curInitSymbol=nullptr;
}

void MipsGenerator::scan_ArrInitialization(const IRCode & code,SymToken *& curInitSymbol){
    initializationCodes[&code]=true;
    if(code.left.kind!=IROperandImm||code.right.kind!=IROperandImm) return;
    int index=code.left.value;
    if(index>=0&&index<(int)dataValues[curInitSymbol].size()){
        dataValues[curInitSymbol][index]=code.right.value;
    }
}

void MipsGenerator::scan_StrInitialization(const IRCode & code,SymToken *& curInitSymbol){
    initializationCodes[&code]=true;
    vector<int> bytes=get_StringBytes(strList[code.result.value]);
    auto & values=dataValues[curInitSymbol];
    for(size_t i=0;i<values.size();i++){
        values[i]=i<bytes.size()?bytes[i]:0;
    }
    curInitSymbol=nullptr;
}

void MipsGenerator::report_data(){
    fprintf(out,".data\n");
    for(auto symbol:dataSymbolList){
        bool isArray=is_Array(symbol);
        bool isChar=isArray?is_CharArray(symbol):is_Char(symbol);
        if(!isChar) fprintf(out,"    .align 2\n");
        fprintf(out,"%s:\n",get_DataLabel(symbol).c_str());
        const auto & values=dataValues[symbol];
        fprintf(out,"    %s ",isChar?".byte":".word");
        for(size_t i=0;i<values.size();i++){
            if(i!=0) fprintf(out,", ");
            fprintf(out,"%d",isChar?(values[i]&255):values[i]);
        }
        fprintf(out,"\n");
    }
    for(size_t i=0;i<strList.size();i++){
        vector<int> bytes=get_StringBytes(strList[i]);
        fprintf(out,"str_%d:\n    .byte ",(int)i);
        for(size_t j=0;j<bytes.size();j++) fprintf(out,"%d, ",bytes[j]);
        fprintf(out,"0\n");
    }
}

void MipsGenerator::report_mips(FILE * out){
    this->out=out;
    report_data();
    fprintf(out,".text\n    j main\n");
    for(const auto & code:irCodeList){
        report_code(code);
    }
    if(curFunc!=nullptr) report_FuncEnd();
}

void MipsGenerator::report_code(const IRCode & code){
    switch(code.op){
        case IrAdd:
        case IrSub:
        case IrMul:
        case IrDiv:
        case IrMod:
            report_Binary(code);
            break;
        case IrNeg:
        case IrNot:
            report_Unary(code);
            break;
        case IrCast:
            report_Cast(code);
            break;
        case IrAssign:
            report_Assign(code);
            break;
        case IrFunc:
            if(curFunc!=nullptr) report_FuncEnd();
            report_Func(code);
            break;
        case IrPara:
            report_Para(code);
            break;
        case IrPush:
            pushStack.push_back(code.left);
            break;
        case IrCall:
            report_Call(code);
            break;
        case IrLoadRet:
            store_Symbol(code.result.symbol,"$v0");
            break;
        case IrRet:
            if(code.left.kind!=IROperandEmpty){
                load_Operand(code.left,"$t0");
                fprintf(out,"    move $v0, $t0\n");
            }
            fprintf(out,"    j %s_return\n",curFunc->ident.c_str());
            break;
        case IrLabel:
            fprintf(out,"L%d:\n",code.result.value);
            break;
        case IrCmp:
            load_Operand(code.left,"$t0");
            load_Operand(code.right,"$t1");
            break;
        case IrBeq:
        case IrBne:
        case IrBlt:
        case IrBle:
        case IrBgt:
        case IrBge:
        case IrGoto:
            report_Branch(code);
            break;
        case IrArrStore:
            report_ArrStore(code);
            break;
        case IrArrLoad:
            report_ArrLoad(code);
            break;
        case IrStr:
            report_Str(code);
            break;
        default:
            break;
    }
}

void MipsGenerator::report_Func(const IRCode & code){
    curFunc=code.result.symbol;
    paramCount=0;
    int size=frameSizes[curFunc];
    fprintf(out,"%s:\n",curFunc->ident.c_str());
    fprintf(out,"    addiu $sp, $sp, -%d\n",size);
    fprintf(out,"    sw $ra, 0($sp)\n");
    fprintf(out,"    sw $fp, 4($sp)\n");
    fprintf(out,"    move $fp, $sp\n");
}

void MipsGenerator::report_FuncEnd(){
    fprintf(out,"%s_return:\n",curFunc->ident.c_str());
    if(curFunc->ident=="main"){
        fprintf(out,"    li $v0, 10\n    syscall\n");
        curFunc=nullptr;
        return;
    }
    int size=frameSizes[curFunc];
    fprintf(out,"    move $sp, $fp\n");
    fprintf(out,"    lw $ra, 0($sp)\n");
    fprintf(out,"    lw $fp, 4($sp)\n");
    fprintf(out,"    addiu $sp, $sp, %d\n",size);
    fprintf(out,"    jr $ra\n");
    curFunc=nullptr;
}

void MipsGenerator::report_Para(const IRCode & code){
    SymToken * symbol=code.result.symbol;
    int index=paramCount++;
    if(index<4){
        fprintf(out,"    %s $a%d, %d($fp)\n",is_Char(symbol)?"sb":"sw",index,stackOffsets[symbol]);
        return;
    }
    int incoming=frameSizes[curFunc]+(index-4)*4;
    fprintf(out,"    lw $t0, %d($fp)\n",incoming);
    store_Symbol(symbol,"$t0");
}

void MipsGenerator::report_Assign(const IRCode & code){
    if(initializationCodes.count(&code)) return;
    load_Operand(code.left,"$t0");
    store_Symbol(code.result.symbol,"$t0");
}

void MipsGenerator::report_Binary(const IRCode & code){
    load_Operand(code.left,"$t0");
    load_Operand(code.right,"$t1");
    switch(code.op){
        case IrAdd:
            fprintf(out,"    addu $t0, $t0, $t1\n");
            break;
        case IrSub:
            fprintf(out,"    subu $t0, $t0, $t1\n");
            break;
        case IrMul:
            fprintf(out,"    mult $t0, $t1\n    mflo $t0\n");
            break;
        case IrDiv:
            fprintf(out,"    div $t0, $t1\n    mflo $t0\n");
            break;
        case IrMod:
            fprintf(out,"    div $t0, $t1\n    mfhi $t0\n");
            break;
        default:
            break;
    }
    store_Symbol(code.result.symbol,"$t0");
}

void MipsGenerator::report_Unary(const IRCode & code){
    load_Operand(code.left,"$t0");
    if(code.op==IrNeg){
        fprintf(out,"    subu $t0, $zero, $t0\n");
    }else{
        fprintf(out,"    sltiu $t0, $t0, 1\n");
    }
    store_Symbol(code.result.symbol,"$t0");
}

void MipsGenerator::report_Cast(const IRCode & code){
    load_Operand(code.left,"$t0");
    if(code.right.value==Char){
        fprintf(out,"    sll $t0, $t0, 24\n    sra $t0, $t0, 24\n");
    }
    store_Symbol(code.result.symbol,"$t0");
}

vector<IROperand> MipsGenerator::take_Params(int count){
    vector<IROperand> params;
    if(count>(int)pushStack.size()) return params;
    int begin=pushStack.size()-count;
    params.insert(params.end(),pushStack.begin()+begin,pushStack.end());
    pushStack.erase(pushStack.begin()+begin,pushStack.end());
    return params;
}

void MipsGenerator::report_Call(const IRCode & code){
    string ident=code.left.symbol->ident;
    if(ident=="printf"){
        int formatPos=-1;
        for(int i=(int)pushStack.size()-1;i>=0;i--){
            if(pushStack[i].kind==IROperandImm&&pushStack[i].type==STK_COUNT){
                formatPos=i;
                break;
            }
        }
        if(formatPos>=0) report_Printf(formatPos);
        return;
    }
    int count=0;
    if(auto info=get_if<FuncInfo *>(&code.left.symbol->exInfo)){
        count=(*info)->params.size();
    }
    vector<IROperand> params=take_Params(count);
    if(ident=="get_int"||ident=="get_char"){
        fprintf(out,"    li $v0, %d\n    syscall\n",ident=="get_int"?5:12);
        return;
    }
    if(ident=="put_int"||ident=="put_char"||ident=="put_string"){
        if(!params.empty()){
            load_Operand(params[0],"$t0");
            fprintf(out,"    move $a0, $t0\n");
        }
        int syscallNum=ident=="put_int"?1:(ident=="put_char"?11:4);
        fprintf(out,"    li $v0, %d\n    syscall\n",syscallNum);
        return;
    }
    if(ident=="get_string"){
        if(params.size()==2){
            load_Operand(params[0],"$t0");
            fprintf(out,"    move $a0, $t0\n");
            load_Operand(params[1],"$t0");
            fprintf(out,"    move $a1, $t0\n");
        }
        fprintf(out,"    li $v0, 8\n    syscall\n");
        return;
    }
    int extra=count>4?(count-4)*4:0;
    if(extra>0) fprintf(out,"    addiu $sp, $sp, -%d\n",extra);
    for(int i=0;i<count;i++){
        load_Operand(params[i],"$t0");
        if(i<4){
            fprintf(out,"    move $a%d, $t0\n",i);
        }else{
            fprintf(out,"    sw $t0, %d($sp)\n",(i-4)*4);
        }
    }
    fprintf(out,"    jal %s\n",ident.c_str());
    if(extra>0) fprintf(out,"    addiu $sp, $sp, %d\n",extra);
}

void MipsGenerator::report_Printf(int formatPos){
    IROperand format=pushStack[formatPos];
    vector<IROperand> params;
    params.insert(params.end(),pushStack.begin()+formatPos+1,pushStack.end());
    pushStack.erase(pushStack.begin()+formatPos,pushStack.end());
    vector<int> bytes=get_StringBytes(strList[format.value]);
    size_t paramIndex=0;
    for(size_t i=0;i<bytes.size();i++){
        if(bytes[i]=='%'&&i+1<bytes.size()){
            int type=bytes[i+1];
            if((type=='d'||type=='c'||type=='s')&&paramIndex<params.size()){
                load_Operand(params[paramIndex++],"$t0");
                fprintf(out,"    move $a0, $t0\n");
                int syscallNum=type=='d'?1:(type=='c'?11:4);
                fprintf(out,"    li $v0, %d\n    syscall\n",syscallNum);
                i++;
                continue;
            }
            if(type=='%'){
                fprintf(out,"    li $a0, 37\n    li $v0, 11\n    syscall\n");
                i++;
                continue;
            }
        }
        fprintf(out,"    li $a0, %d\n    li $v0, 11\n    syscall\n",bytes[i]);
    }
}

void MipsGenerator::report_Branch(const IRCode & code){
    if(code.op==IrGoto){
        fprintf(out,"    j L%d\n",code.left.value);
        return;
    }
    fprintf(out,"    %s $t0, $t1, L%d\n",IRTokenKindName(code.op),code.left.value);
}

void MipsGenerator::report_ArrLoad(const IRCode & code){
    load_Address(code.left.symbol,"$t0");
    load_Operand(code.right,"$t1");
    if(!is_CharArray(code.left.symbol)) fprintf(out,"    sll $t1, $t1, 2\n");
    fprintf(out,"    addu $t0, $t0, $t1\n");
    fprintf(out,"    %s $t0, 0($t0)\n",is_CharArray(code.left.symbol)?"lb":"lw");
    store_Symbol(code.result.symbol,"$t0");
}

void MipsGenerator::report_ArrStore(const IRCode & code){
    if(initializationCodes.count(&code)) return;
    load_Address(code.result.symbol,"$t0");
    load_Operand(code.left,"$t1");
    load_Operand(code.right,"$t2");
    if(!is_CharArray(code.result.symbol)) fprintf(out,"    sll $t1, $t1, 2\n");
    fprintf(out,"    addu $t0, $t0, $t1\n");
    fprintf(out,"    %s $t2, 0($t0)\n",is_CharArray(code.result.symbol)?"sb":"sw");
}

void MipsGenerator::report_Str(const IRCode & code){
    SymToken * symbol=code.left.symbol;
    if(initializationCodes.count(&code)) return;
    vector<int> bytes=get_StringBytes(strList[code.result.value]);
    load_Address(symbol,"$t0");
    for(int i=0;i<symbol->arrayLength;i++){
        int value=i<(int)bytes.size()?bytes[i]:0;
        fprintf(out,"    li $t1, %d\n",value);
        fprintf(out,"    sb $t1, %d($t0)\n",i);
    }
}

void MipsGenerator::load_Operand(const IROperand & operand,const char * reg){
    if(operand.kind==IROperandImm){
        fprintf(out,"    li %s, %d\n",reg,operand.value);
        return;
    }
    if(operand.kind==IROperandEmpty){
        fprintf(out,"    li %s, 0\n",reg);
        return;
    }
    SymToken * symbol=operand.symbol;
    if(is_Array(symbol)){
        load_Address(symbol,reg);
        return;
    }
    const char * op=is_Char(symbol)?"lb":"lw";
    if(is_Data(symbol)){
        fprintf(out,"    %s %s, %s\n",op,reg,get_DataLabel(symbol).c_str());
    }else{
        fprintf(out,"    %s %s, %d($fp)\n",op,reg,stackOffsets[symbol]);
    }
}

void MipsGenerator::load_Address(SymToken * symbol,const char * reg){
    if(parameters.count(symbol)){
        fprintf(out,"    lw %s, %d($fp)\n",reg,stackOffsets[symbol]);
    }else if(is_Data(symbol)){
        fprintf(out,"    la %s, %s\n",reg,get_DataLabel(symbol).c_str());
    }else{
        fprintf(out,"    addiu %s, $fp, %d\n",reg,stackOffsets[symbol]);
    }
}

void MipsGenerator::store_Symbol(SymToken * symbol,const char * reg){
    const char * op=is_Char(symbol)?"sb":"sw";
    if(is_Data(symbol)){
        fprintf(out,"    %s %s, %s\n",op,reg,get_DataLabel(symbol).c_str());
    }else{
        fprintf(out,"    %s %s, %d($fp)\n",op,reg,stackOffsets[symbol]);
    }
}
