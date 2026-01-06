#ifndef _SYMTAB_H_
#define _SYMTAB_H_

#include "cool-io.h"
#include <vector>
#include <list>

//
// 通用符号表实现（接近课程提供版本）：
//  - 支持多级作用域（enterscope / exitscope）
//  - addid 在当前作用域加入一个绑定
//  - lookup 从内到外查找
//  - probe 只在当前作用域查找
//

template <class KEY, class DAT>
class SymbolTable {
private:
    typedef std::pair<KEY, DAT *> Binding;
    std::vector< std::list<Binding> > tbl;

public:
    void enterscope() {
        tbl.push_back(std::list<Binding>());
    }

    void exitscope() {
        if (!tbl.empty()) {
            tbl.pop_back();
        }
    }

    void addid(KEY k, DAT *d) {
        if (tbl.empty()) {
            enterscope();
        }
        tbl.back().push_front(Binding(k, d));
    }

    // 从内到外查找
    DAT *lookup(KEY k) {
        for (int i = (int)tbl.size() - 1; i >= 0; --i) {
            for (typename std::list<Binding>::iterator p = tbl[i].begin();
                 p != tbl[i].end(); ++p) {
                if (p->first == k) {
                    return p->second;
                }
            }
        }
        return NULL;
    }

    // 只在当前作用域查找
    DAT *probe(KEY k) {
        if (tbl.empty()) return NULL;
        std::list<Binding> &scope = tbl.back();
        for (typename std::list<Binding>::iterator p = scope.begin();
             p != scope.end(); ++p) {
            if (p->first == k) {
                return p->second;
            }
        }
        return NULL;
    }
};

#endif
