#include "stringtab.h"
#include <iostream>
#include <cstring>
#include <cstdio>

extern char *pad(int);

Entry::Entry(char *s, int l, int i) : len(l), index(i) {
  str = new char[len+1];
  strncpy(str, s, len);
  str[len] = '\0';
}
StringEntry::StringEntry(char *s, int l, int i) : Entry(s,l,i) { }
IdEntry::IdEntry(char *s, int l, int i) : Entry(s,l,i) { }
IntEntry::IntEntry(char *s, int l, int i) : Entry(s,l,i) { }

template <class Elem>
Elem *StringTable<Elem>::add_string(char *s, int maxlen) {
  int len = strlen(s);
  for (List<Elem> *l = tbl; l; l = l->tl()) {
    if (len == l->hd()->get_len() && 
        strncmp(s, l->hd()->get_string(), len) == 0) {
      return l->hd();
    }
  }
  Elem *e = new Elem(s, len, index++);
  tbl = new List<Elem>(e, tbl);
  return e;
}

template <class Elem>
Elem *StringTable<Elem>::add_int(int i) {
  // 将整数转成十进制字符串，再复用 add_string 的逻辑
  char buf[32];
  sprintf(buf, "%d", i);
  return add_string(buf);
}

template <class Elem>
Elem *StringTable<Elem>::lookup_string(char *s) {
  int len = strlen(s);
  for (List<Elem> *l = tbl; l; l = l->tl()) {
    if (len == l->hd()->get_len() && 
        strncmp(s, l->hd()->get_string(), len) == 0) {
      return l->hd();
    }
  }
  return NULL;
}

template <class Elem>
Elem *StringTable<Elem>::lookup(int i) {
    for (List<Elem> *l = tbl; l; l = l->tl()) {
        if (l->hd()->get_index() == i) return l->hd();
    }
    return NULL;
}

template <class Elem>
void StringTable<Elem>::print() { }

template class StringTable<StringEntry>;
template class StringTable<IntEntry>;
template class StringTable<IdEntry>;

IdTable idtable;
IntTable inttable;
StrTable stringtable;

// 提供 Symbol 的复制/打印等实用函数
Symbol copy_Symbol(Symbol s) { return s; }
Boolean copy_Boolean(Boolean b) { return b; }

ostream& operator<<(ostream& os, Entry* e) {
  if (e) os << e->get_string();
  return os;
}

void dump_Symbol(ostream& os, int n, Symbol sym) {
  os << pad(n);
  if (sym) os << sym->get_string();
  os << "\n";
}

void dump_Boolean(ostream& os, int n, Boolean b) {
  os << pad(n) << (b ? "1" : "0") << "\n";
}