#ifndef CLAUSE_H
#define CLAUSE_H

#include <vector>
#include "literal.h"


class Clause
{
private:
  bool m_learnt;
  bool m_satisfied;
  std::vector<Literal> m_literals;
  Literal m_watch1;
  Literal m_watch2;
  int m_size;
public:
  Clause();
  Clause(Literal l);
  Clause(bool learnt, std::vector<Literal> literals, Literal watch1, Literal watch2);
  Clause(std::vector<Literal> literals);

  using iterator = std::vector<Literal>::iterator;
  using const_iterator = std::vector<Literal>::const_iterator;
  
  int getNLiterals() const;
  std::vector<Literal> getLiterals();
  int size();
  void addLiteral(Literal l);
  void clear();
  void removeLiteral(Literal l);
  bool contains(Literal l);
  bool isSatisfied() const;
  void setSatisfied(bool state);
  Literal getWatch1();
  Literal getWatch2();
  int     getWatch1Pos();
  int     getWatch2Pos();
  void    switchWatch1Pos();
  void    switchWatch2Pos();
  bool    isWatch1Set();
  bool    isWatch2Set();
  void setWatch1(Literal watch1);
  void setWatch2(Literal watch2);

  iterator begin();
  iterator end();
  const_iterator begin() const;
  const_iterator end() const;

  Literal& operator[](int index);
  Clause operator~();
  friend std::ostream& operator<<(std::ostream& os, const Clause& obj);

  bool locked();
};

const Clause C_Undef(Literal(-1));

#endif
