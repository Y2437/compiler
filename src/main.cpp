#include "manager/manager.h"
#include "config/config.h"
using namespace std;

int main(int argc,char ** argv) {      //优雅,永不过时

    string outputPrefix=argc>1?argv[1]:"";
    CompilerManager manager(in,outputPrefix);
    manager.scan_source();
    manager.scan_lexer();
    manager.scan_parser();
    manager.scan_semantic();
    
    manager.report_token_list();
    manager.debug_report_semantic();
    manager.debug_report_parser();
    manager.debug_draw_AST();

    manager.scan_ir();   //必须得按照这个顺序,因为scan_ir会导致我们的report_Semantic是错的
    manager.report_ir();
    manager.scan_mips();
    manager.report_mips();


    return 0;
}
