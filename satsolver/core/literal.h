#ifndef LITERAL_H
#define LITERAL_H

#include <cstdint>
#include <iostream>

typedef int Var;

class Literal {
public:
  enum LState {
    STATE_UNDEF,
    STATE_ASSERTED,
    STATE_DECISION,
    STATE_TRUE,
    STATE_FALSE,
  };

private:
  int m_index;
  LState m_state;
  bool m_decision;
  int m_variable;
public:
  typedef int Var;
  Literal();
  Literal(int index, bool sign=false);

  bool sign       () const;
  int  var        ();
  void setDecision(bool decision);
  bool isDecision();
  LState getState();
  void setState(LState l);
  int  getIndex();
  int getVariable();
  
  bool operator==(const Literal& other);
  bool operator!=(const Literal& other);

  friend std::ostream& operator<<(std::ostream& os, const Literal& obj);
  friend bool operator==(const Literal &l1, const Literal &l2);
  friend bool operator< (const Literal &l1, const Literal &l2);
  
  Literal operator~();
};

class lbool {
  int value;

public:
  explicit lbool(int v) : value(v) { }

  lbool()       : value(0) { }

  bool  operator == (lbool l) const { return l.value == value;}
  bool  operator != (lbool l) const { return !(*this == l);   }
  lbool operator ^  (bool  b) const { return lbool((uint8_t)(value^(uint8_t)b)); }

  friend std::ostream& operator<<(std::ostream& os, const lbool& obj);
  friend int   toInt  (lbool l);
  friend lbool toLbool(int   v);
};
inline int   toInt  (lbool l) { return l.value; }
inline lbool toLbool(int   v) { return lbool(v); }
inline std::ostream& operator<<(std::ostream& os, const lbool& obj) { os << obj.value; return os; }

const lbool l_False(0);
const lbool l_True (1);
const lbool l_Undef(2);

#endif
