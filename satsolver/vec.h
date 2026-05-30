#ifndef VEC_H
#define VEC_H

#include <assert.h>
#include <limits>
#include <iostream>

class OutOfMemoryException { };

template<class T>
class Vec {
private:
  T* m_data;
  int m_size;
  int m_cap;

  // Don't allow copying (error prone)
  Vec<T>& operator=(Vec<T>& other);
          Vec      (Vec<T>& other);

public:
 Vec()                  : m_data(NULL), m_size(0), m_cap(0)    { m_data = new T[2]; }
 explicit Vec(int size) : m_data(NULL), m_size(0), m_cap(0)    { growTo(size); }
  ~Vec()                                                       { clear(true); }

  static inline int max(int x, int y){ return (x > y) ? x : y; }
  
  // Size operations
  int   size      (void) const { return m_size; }
  void  shrink    (int nelems)  { assert(nelems <= m_size); for (int i = 0; i < nelems; i++) m_size--, m_data[m_size].~T(); }
  int   capacity  (void) const { return m_cap; }
  void  capacity  (int min_cap);
  void  growTo    (int size);
  void  clear     (bool dealloc = false);



  // Stack interface
  void push (const T& elem) {
    if(m_size == m_cap) capacity(m_size+1); new (&m_data[m_size]) T(elem); m_size++;
  }
  void pop () {
    m_size--;
    assert(m_size >= 0);
    m_data[m_size].~T();
  }
  T& last (void) { return m_data[m_size-1]; }

  // Vector interface
  T& operator [] (int index) { return m_data[index]; }
  const T& operator [] (int index) const { return m_data[index]; }
  
  friend std::ostream& operator<<(std::ostream& os, const Vec<T>& obj) {
    for (int i=0; i<obj.size(); i++)
      os << obj.m_data[i] << " ";
    return os;
  }

  T operator*() const { return *m_data; }
  void operator++()   { m_data++; }

  bool satisfies(T element);
};

template<class T>
void Vec<T>::capacity(int min_cap) {
    if (m_cap >= min_cap) return;
    int add = max((min_cap - m_cap + 1) & ~1, ((m_cap >> 1) + 2) & ~1);   // NOTE: grow by approximately 3/2
    const int size_max = std::numeric_limits<int>::max();
    if ( ((size_max <= std::numeric_limits<int>::max()) && (add > size_max - m_cap))
    ||   (((m_data = (T*)::realloc(m_data, (m_cap += add) * sizeof(T))) == NULL) && errno == ENOMEM) )
      throw OutOfMemoryException();
 }


template<class T>
bool Vec<T>::satisfies(T element) {
  for(int i=0; i<m_size; i++)
    if(m_data[i] == element)
      return true;
  return false;
}

template<class T>
void Vec<T>::growTo(int size) {
  if (m_size > size) return;
  capacity(size);
  for (int i = m_size; i<size; i++) new (&m_data[i]) T();
  m_size = size;
}

template<class T>
void Vec<T>::clear(bool dealloc) {
  if (m_data != NULL) {
    for (int i=0; i < m_size; i++) m_data[i].~T();
    m_size = 0;
    if (dealloc) {
      delete[] m_data;
      m_data = NULL;
    }
  }
}
#endif
