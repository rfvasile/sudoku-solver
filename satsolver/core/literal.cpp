#include "literal.h"

Literal::Literal() : m_index(-1), m_state(STATE_UNDEF), m_decision(false) {
}

Literal::Literal(int var, bool sign) : m_variable(-1), m_index(-1), m_state(STATE_UNDEF), m_decision(false) {
  m_index = var + var + (int)sign;
  sign ? m_variable = -var : m_variable = var;
}

bool Literal::isDecision() {
  return m_decision;
}


void Literal::setState(LState s) {
  m_state = s;
}

Literal::LState Literal::getState() {
  return m_state;
}

int Literal::getVariable() {
  return m_variable;
}

int Literal::getIndex() {
  return m_index;
}

bool Literal::operator==(const Literal& other) {
  return (m_index == other.m_index);
}

bool Literal::operator!=(const Literal& other) {
  return !(m_index == other.m_index);
}

Literal Literal::operator~() {
  Literal q;
  q.m_index = m_index ^ 1;
  (q.m_index % 2 == 0) ? q.m_variable = (q.m_index >> 1) : q.m_variable = -(q.m_index >> 1);
  return q;
}

std::ostream& operator<<(std::ostream& os, const Literal& obj) {
  //  os << obj.m_index;

  os << obj.m_variable;
  return os;
}


bool operator==(const Literal &l1, const Literal &l2) {
  return (l1.m_index == l2.m_index);
}

bool operator<(const Literal &l1, const Literal &l2) {
  return (l1.m_index < l2.m_index);
}

bool Literal::sign() const {
  return m_index & 1;
}

int Literal::var() {
  return m_index >> 1;
}

void Literal::setDecision(bool decision) {
  m_decision = decision;
}

