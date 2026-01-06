#ifndef CGEN_H_
#define CGEN_H_

#include <assert.h>
#include <stdio.h>
#include <vector>
#include <map>
#include <algorithm>

#include "emit.h"
#include "cool-tree.h"
#include "symtab.h"

using namespace std;

// --- 前向声明 ---
class CgenClassTable;
class CgenNode;

typedef CgenClassTable *CgenClassTableP;
typedef CgenNode *CgenNodeP;

// Basic / NotBasic 标记（和课程框架保持一致）
enum Basicness { Basic, NotBasic };

// --- 代码生成时的环境（变量/参数/GC障碍等） ---
class Environment {
public:
  // 当前类节点
  CgenNode *m_class_node;

  Environment()
      : m_class_node(NULL),
        m_var_count(0),
        m_next_offset(0) {
    m_var_table.enterscope();
    m_param_table.enterscope();
  }

  // 作用域：只影响 let / case 变量
  void EnterScope() {
    m_scope_stack.push_back(m_var_count);
    m_var_table.enterscope();
  }

  void ExitScope() {
    if (!m_scope_stack.empty()) {
      m_var_count = m_scope_stack.back();
      m_scope_stack.pop_back();
    }
    m_var_table.exitscope();
  }

  // 新增一个局部变量（let / case 绑定）
  void AddVar(Symbol sym) {
    int idx = m_var_count;
    m_var_table.addid(sym, new int(idx));
    m_var_count++;
    // 每声明一个变量，后面会对应一次 push，占据一个栈槽
    m_next_offset++;
  }

  // 新增一个形式参数（在方法进入时一次性建立，偏移直接由调用者给出）
  void AddParam(Symbol sym, int offset) {
    m_param_table.addid(sym, new int(offset));
  }

  // 查找局部变量在“声明序号”中的索引（0..m_var_count-1），找不到返回 -1
  int LookUpVar(Symbol sym) {
    int *p = m_var_table.lookup(sym);
    return p ? *p : -1;
  }

  // 查找参数位置（AddParam 传入的下标），找不到返回 -1
  int LookUpParam(Symbol sym) {
    int *p = m_param_table.lookup(sym);
    return p ? *p : -1;
  }

  // 属性查找依赖于 CgenNode，在 cgen.cc 中实现
  int LookUpAttrib(Symbol sym);

  // 为 GC 标记在栈上的“障碍对象”（临时对象）：只影响 offset 计算
  void AddObstacle() { m_next_offset++; }
  void RemoveObstacle() { m_next_offset--; }

  // 当前从 SP 到最底部局部变量/障碍的“总槽数”N
  int GetNextVarOffset() const { return m_next_offset; }

private:
  // 局部变量（let / case）序号
  SymbolTable<Symbol, int> m_var_table;
  // 方法参数序号
  SymbolTable<Symbol, int> m_param_table;

  // 当前活跃的局部变量个数
  int m_var_count;
  // 自方法进入以来，栈上占用的“变量/障碍”总槽数（用于动态偏移计算）
  int m_next_offset;

  // 用来在 ExitScope 时恢复 m_var_count
  std::vector<int> m_scope_stack;
};

// --- CgenClassTable 定义 ---
class CgenClassTable : public SymbolTable<Symbol, CgenNode> {
private:
  List<CgenNode> *nds;
  ostream &str;
  int stringclasstag;
  int intclasstag;
  int boolclasstag;

  // 运行时使用的类标签及辅助结构
  std::map<Symbol, int> m_class_tags;
  std::vector<CgenNode *> m_class_nodes;

public:
  CgenClassTable(Classes classes, ostream &s);

  void code();
  CgenNode *root();

  // 顶层代码生成各个阶段
  void code_global_data();
  void code_global_text();
  void code_bools(int);
  void code_select_gc();
  void code_constants();

  void code_class_nameTab();
  void code_class_objTab();
  void code_dispatchTabs();
  void code_protObjs();
  void code_class_inits();
  void code_class_methods();

  // 安装 / 构建继承树
  void install_basic_classes();
  void install_class(CgenNode *nd);
  void install_classes(Classes cs);
  void build_inheritance_tree();
  void set_relations(CgenNode *nd);

  // DFS 分配类标签
  void SetClassTags(CgenNode *node, int &tag);

  // 供表达式等使用的查询接口
  std::vector<CgenNode *> GetClassNodes();
  CgenNode *GetClassNode(Symbol name) { return probe(name); }
  std::map<Symbol, int> &GetClassTags() { return m_class_tags; }

  int get_int_tag() const { return intclasstag; }
  int get_string_tag() const { return stringclasstag; }
  int get_bool_tag() const { return boolclasstag; }
};

// --- CgenNode：每个类在代码生成中的节点 ---
class CgenNode : public class__class {
private:
  CgenNode *parentnd;
  List<CgenNode> *children;
  Basicness basic_status;

  // 继承树上本类及子树的信息
  std::vector<CgenNode *> m_inheritance;
  std::vector<attr_class *> m_full_attribs;
  std::vector<method_class *> m_full_methods;

  std::map<Symbol, int> m_attrib_idx_tab;
  std::map<Symbol, int> m_dispatch_idx_tab;
  std::map<Symbol, Symbol> m_dispatch_class_tab;

public:
  int class_tag;     // 本类的 tag
  int max_child_tag; // 该子树中的最大 tag（给 case 用）

  CgenNode(Class_ nd, Basicness bstatus, CgenClassTableP ct);

  void add_child(CgenNode *child);
  List<CgenNode> *get_children() { return children; }
  void set_parentnd(CgenNode *p);
  CgenNode *get_parentnd() { return parentnd; }
  int basic() { return (basic_status == Basic); }

  // 继承链及属性/方法信息
  std::vector<CgenNode *> GetInheritance();
  std::vector<attr_class *> GetFullAttribs();
  std::vector<method_class *> GetFullMethods();

  // 只包含当前类的属性/方法
  std::vector<attr_class *> GetAttribs();
  std::vector<method_class *> GetMethods();

  // 各类索引表（在 GetFull* 内部初始化）
  std::map<Symbol, int> &GetAttribIdxTab();
  std::map<Symbol, int> &GetDispatchIdxTab();
  std::map<Symbol, Symbol> &GetDispatchClassTab();

  // 具体代码生成
  void code_protObj(ostream &s);
  void code_init(ostream &s);
  void code_methods(ostream &s);
};

// --- Bool 常量封装（接口与 cgen.cc 中实现一致） ---
class BoolConst {
private:
  Boolean val;

public:
  BoolConst(Boolean i);
  void code_def(ostream &, int boolclasstag);
  void code_ref(ostream &) const;
};

#endif // CGEN_H_
