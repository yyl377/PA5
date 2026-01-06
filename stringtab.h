#ifndef _STRINGTAB_H_
#define _STRINGTAB_H_
class Entry;

#include <assert.h>
#include <string.h>
#include "list.h"
#include "cool-io.h"

typedef Entry* Symbol;
typedef int Boolean;

class Entry {
protected:
  char *str; int len; int index;
public:
  Entry(char *s, int l, int i);
  int get_index() const { return index; }
  char *get_string() const { return str; }
  int get_len() const { return len; }
  void code_def(ostream& str, int classtag);
  void code_ref(ostream& str);
};

class StringEntry : public Entry {
public:
  StringEntry(char *s, int l, int i);
  void code_def(ostream& str, int classtag);
  void code_ref(ostream& str);
};

class IntEntry : public Entry {
public:
  IntEntry(char *s, int l, int i);
  void code_def(ostream& str, int classtag);
  void code_ref(ostream& str);
};

class IdEntry : public Entry {
public:
  IdEntry(char *s, int l, int i);
};

typedef StringEntry *StringEntryP;
typedef IntEntry *IntEntryP;
typedef IdEntry *IdEntryP;

// 标准定义，不继承 symtab.h 中的 SymbolTable
template <class Elem>
class StringTable {
protected:
  List<Elem> *tbl;
  int index;
public:
  StringTable() : tbl(NULL), index(0) { }
  Elem *add_string(char *s, int maxlen=1000000);
  Elem *add_int(int i);
  Elem *lookup_string(char *s);
  Elem *lookup(int i);
  void print();
};

class StrTable : public StringTable<StringEntry> {
public:
  void code_string_table(ostream& s, int stringclasstag);
};
class IntTable : public StringTable<IntEntry> {
public:
  void code_string_table(ostream& s, int intclasstag);
};
class IdTable : public StringTable<IdEntry> { };

extern StrTable stringtable;
extern IntTable inttable;
extern IdTable idtable;
#endif