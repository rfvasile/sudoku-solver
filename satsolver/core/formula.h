#ifndef FORMULA_H
#define FORMULA_H

#include <vector>
#include "clause.h"
#include "literal.h"

class Formula
{
private:
  std::vector<Clause> m_clauses;
  std::vector<Clause> m_learnts;
  int m_nClauses;
  int m_nVars;
  
public:
  Formula();

  void addClause(Clause c);
  void addLearnt(Clause c);
  std::vector<Clause>& getClauses();
  std::vector<Clause>& getLearnts();

  int getNClauses() const;
  int getNSatisfiedClauses() const;
  int getNVars() const;
  int getNLearnts() const;
  void setNVars(int varNo);
  void setNClauses(int clauseNo);

  Clause& operator[](int index);
  friend std::ostream& operator<< (std::ostream& stream, const Formula& obj);
};

#endif
