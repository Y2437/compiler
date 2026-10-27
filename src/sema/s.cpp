#include "../config/enums.h"
#include "../config/structs.h"
#include "../error/errorController.h"


class Semantic{
    public:
        Semantic(const ParToken *& parTreeRoot,vector<SymToken> & symTokenList,ErrorController * errorController):
        parTreeRoot(parTreeRoot),
        symTokenList(symTokenList),
        errorController(errorController)
        {}
        void scan_semantic(){
            visit_node(parTreeRoot,1);
        }
        void visit_node(const ParToken * node,int level){
            
        }
    private:
        const ParToken *& parTreeRoot;
        vector<SymToken> & symTokenList;
        ErrorController * errorController;
        const LexToken * find_leaf(const ParToken * node ,LexTokenKind type){
            for (auto  ch : node->childs)
            {
                if(ch->type==Leaf) {
                    if(ch->lexToken->tokenType==type) return ch->lexToken;
                }
            }
            return nullptr;
        }
        const ParToken * find_child(const ParToken * node ,ParTokenKind type){
            for (auto  ch : node->childs)
            {
                if(ch->type==type) return ch;
            }
            return nullptr;
        }
};
