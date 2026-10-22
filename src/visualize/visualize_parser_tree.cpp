#include "visualize_parser_tree.h"

TreeDrawer::TreeDrawer(const ParToken * parTreeRoot,FILE * tree_out):
    parTreeRoot(parTreeRoot),
    tree_out(tree_out)
{}
void TreeDrawer::draw(){
    if(parTreeRoot==nullptr||tree_out==nullptr) return;
    draw_node(parTreeRoot,0);
    NL;
}
void TreeDrawer::draw_node(const ParToken * node,int spaceNum){
    if(node==nullptr) return;
    int width=node->print(tree_out);
    if(node->childs.size()==1){
        PR;
        draw_node(node->childs[0],spaceNum+width+1);
    }else if(node->childs.size()>1){
        for(size_t i=0;i<node->childs.size();i++){
            NL;
            out_space(spaceNum);
            if(i+1==node->childs.size()){
                PG;
            }else{
                PT;
            }
            PR;
            PR;
            draw_node(node->childs[i],spaceNum+3);
        }
    }
}
void TreeDrawer::out_space(int l){
    while (l--) PS;
}
