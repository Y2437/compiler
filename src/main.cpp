#include "manager/manager.h"
#include "config/config.h"
using namespace std;

int main() {      //优雅,永不过时

    CompilerManager manager(in);
    manager.scan_source();
    manager.scan_lexer();
    manager.scan_parser();
    manager.scan_semantic();
    
    manager.report_token_list();
    manager.debug_report_semantic();
    manager.debug_report_parser();
    manager.debug_draw_AST();

    manager.scan_ir();
    manager.report_ir();
    return 0;
}
