#ifndef COOL_TREE_HANDCODE_H
#define COOL_TREE_HANDCODE_H

 #include <iostream>
 #include "tree.h"
 #include "cool.h"
 #include "stringtab.h"
 #include "symtab.h"
 
 // 引入 std 命名空间，解决 ostream 报错
 using namespace std;
 
 class CgenNode;
 class Environment;

#define Program_EXTRAS \
    virtual void cgen(ostream&) = 0; \
    virtual void dump_with_types(ostream&, int) = 0;

#define program_EXTRAS \
    void cgen(ostream&); \
    void dump_with_types(ostream&, int);

#define Class__EXTRAS \
    virtual Symbol get_name() = 0; \
    virtual Symbol get_parent() = 0; \
    virtual Symbol get_filename() = 0; \
    virtual void dump_with_types(ostream&,int) = 0;

#define class__EXTRAS \
    Symbol get_name() { return name; } \
    Symbol get_parent() { return parent; } \
    Symbol get_filename() { return filename; } \
    void dump_with_types(ostream&,int);

// Feature：方法 / 属性 公共接口
#define Feature_EXTRAS \
    virtual void dump_with_types(ostream&,int) = 0; \
    /* 用于区分 method / attr */ \
    virtual bool IsMethod() = 0;

#define Feature_SHARED_EXTRAS \
    void dump_with_types(ostream&,int);

#define Formal_EXTRAS \
    virtual void dump_with_types(ostream&,int) = 0;

// 形参：提供名字访问
#define formal_EXTRAS \
    void dump_with_types(ostream&,int); \
    Symbol GetName() { return name; }

#define Case_EXTRAS \
    virtual void dump_with_types(ostream& ,int) = 0;

// case 分支
#define branch_EXTRAS \
    void dump_with_types(ostream& ,int);

// 重点：Expression 扩展
 #define Expression_EXTRAS \
     virtual void code(ostream&, Environment) = 0; \
     virtual void dump_with_types(ostream&,int) = 0; \
     Symbol type; \
     Symbol get_type() { return type; } \
     Expression set_type(Symbol s) { type = s; return this; } \
     virtual void dump_type(ostream&, int); \
     Expression_class() { type = (Symbol) NULL; }

 #define Expression_SHARED_EXTRAS \
     void code(ostream&, Environment); \
     void dump_with_types(ostream&,int);

// method / attr 的补充接口
#define method_EXTRAS \
    bool IsMethod() { return true; } \
    /* 统计形参个数 */ \
    int GetArgNum() { \
        int n = 0; \
        for (int i = formals->first(); formals->more(i); i = formals->next(i)) ++n; \
        return n; \
    }

#define attr_EXTRAS \
    bool IsMethod() { return false; }

// 静态 / 动态分发：获取实参列表
#define static_dispatch_EXTRAS \
    std::vector<Expression> GetActuals() { \
        std::vector<Expression> ret; \
        for (int i = actual->first(); actual->more(i); i = actual->next(i)) { \
            ret.push_back(actual->nth(i)); \
        } \
        return ret; \
    }

#define dispatch_EXTRAS \
    std::vector<Expression> GetActuals() { \
        std::vector<Expression> ret; \
        for (int i = actual->first(); actual->more(i); i = actual->next(i)) { \
            ret.push_back(actual->nth(i)); \
        } \
        return ret; \
    }

// typcase：获取所有分支
#define typcase_EXTRAS \
    std::vector<Case> GetCases() { \
        std::vector<Case> ret; \
        for (int i = cases->first(); cases->more(i); i = cases->next(i)) { \
            ret.push_back(cases->nth(i)); \
        } \
        return ret; \
    }

#endif