#include <vector>
#include "formula.h"
#include "clause.h"


Formula::Formula() : m_clauses(), m_learnts(), m_nClauses(0), m_nVars(0)
{
}

void Formula::addClause(Clause c) {
  m_clauses.push_back(c);
}

void Formula::addLearnt(Clause c) {
  m_learnts.push_back(c);
}

std::vector<Clause>& Formula::getClauses() {
  return m_clauses;
}

std::vector<Clause>& Formula::getLearnts() {
  return m_learnts;
}

int Formula::getNClauses() const {
  return m_nClauses;
}

int Formula::getNSatisfiedClauses() const {
  int satisfiedC = 0;
  for(const Clause& c : m_clauses)
    if(c.isSatisfied())
      satisfiedC++;
  return satisfiedC;
}

int Formula::getNVars() const {
  return m_nVars;
}

int Formula::getNLearnts() const {
  return m_learnts.size();
}

void Formula::setNVars(int varNo) {
  m_nVars = varNo;
}

void Formula::setNClauses(int clauseNo) {
  m_nClauses = clauseNo;
}

Clause& Formula::operator[](int index) {
  return m_clauses[index];
}

std::ostream& operator<< (std::ostream& os, const Formula& obj) {
  os << "Number of variables:"<< obj.m_nVars << ". Number of clauses:" << obj.m_nClauses << "\n";
  os << "Formula clauses:\n";
  for (int i=0; i<obj.getNClauses(); i++) {
    os << obj.m_clauses[i];
  }

  os << "Learnt clauses:\n";
  for (int i=0; i<obj.getNLearnts(); i++) {
    os << obj.m_learnts[i];
  }
  return os;
}
