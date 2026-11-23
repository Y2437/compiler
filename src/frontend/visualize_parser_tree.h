#ifndef COMPILER_VISUALIZE_H
#define COMPILER_VISUALIZE_H
using namespace std;
#include "../config/enums.h"
#include "../config/structs.h"
#include "../config/config.h"
#define PS putc(' ',tree_out)
#define NL putc('\n',tree_out)
#define PR fputs("\xE2\x94\x80",tree_out)
#define PC fputs("\xE2\x94\x82",tree_out)
#define PT fputs("\xE2\x94\x9C",tree_out)
#define PG fputs("\xE2\x94\x94",tree_out)
//    ┌──────┬──────────────┬────────────────┬────────────┐
//    │ 字符 │ Unicode 码值  │ C/C++ 转义写法  │ UTF-8 字节  │
//    ├──────┼──────────────┼────────────────┼────────────┤
//    │ ─    │ U+2500       │ "\u2500"       │ E2 94 80   │
//    ├──────┼──────────────┼────────────────┼────────────┤
//    │ │    │ U+2502       │ "\u2502"       │ E2 94 82   │
//    ├──────┼──────────────┼────────────────┼────────────┤
//    │ ├    │ U+251C       │ "\u251C"       │ E2 94 9C   │
//    ├──────┼──────────────┼────────────────┼────────────┤
//    │ └    │ U+2514       │ "\u2514"       │ E2 94 94   │
//    └──────┴──────────────┴────────────────┴────────────┘
class TreeDrawer{
    public:
        TreeDrawer(const ParToken * parTreeRoot,FILE * tree_out);
        void draw();
        void draw_node(const ParToken * node,int spaceNum);
    private:
        const ParToken * parTreeRoot;
        FILE * tree_out;
        void out_space(int l);
};

#endif

