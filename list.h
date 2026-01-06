#ifndef _LIST_H_
#define _LIST_H_
#include <iostream>
#include "cool-io.h"
template <class T>
class List {
private:
  T *head;
  List<T>* tail;
public:
  List(T *h, List<T>* t = NULL) : head(h), tail(t) { }
  T *hd() const { return head; }
  List<T>* tl() const { return tail; }
};
#endif
