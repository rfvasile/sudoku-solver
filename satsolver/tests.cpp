#include "gtest/gtest.h"
#include "gmock/gmock.h"
#include "core/literal.h"
#include "core/literal.cpp"
#include "core/clause.h"
#include "core/clause.cpp"
#include "core/formula.h"
#include "core/formula.cpp"
#include "vec.h"
#include <string>
#include "solver.h"
#include "solver.cpp"
#include <vector>
#include <string>

class ClauseTest : public testing::Test {
protected:
  virtual void SetUp() {
    clause.addLiteral(1);
    clause.addLiteral(2);
    clause.addLiteral(3);
  }

  Clause clause;
};

TEST(Literal, sign) {
  Literal l(0, false);
  Literal q = ~l;
  ASSERT_EQ (false, l.sign());
  ASSERT_EQ (true, q.sign());
}

TEST(Literal, var) {
  Literal l(4, true);
  ASSERT_EQ (4, l.var());
}

TEST(Literal, decision) {
  Literal l(0, false);
  l.setDecision(true);
  ASSERT_EQ (true, l.isDecision());
}

TEST(Literal, inverse) {
  Literal l(2, false);
  Literal lneg = ~l;
  ASSERT_EQ (-2, lneg.getVariable());
}

TEST(Literal, getState) {
  Literal l(2, false);
  l.setState(Literal::LState::STATE_TRUE);
  ASSERT_EQ (Literal::LState::STATE_TRUE, l.getState());
}

TEST(Literal, lessThan) {
  Literal l(4, false);
  Literal lneg(4, true);

  ASSERT_TRUE(l < lneg);
}

TEST(Literal, equal) {
  Literal lit(4, true);

  ASSERT_TRUE(lit == lit);
}

TEST(Literal, notEqual) {
  Literal lit(4, true);

  ASSERT_FALSE(lit != lit);
}

TEST(Clause, doesContain) {
  Clause clause;
  clause.addLiteral(Literal(0));
  ASSERT_EQ (true, clause.contains(Literal(0)));
}

TEST(Clause, doesNotContain) {
  Clause clause;
  ASSERT_EQ (false, clause.contains(Literal(0)));
}

TEST(Clause, removeLiteral) {
  Clause clause;
  clause.addLiteral(Literal(0));
  clause.removeLiteral(Literal(0));
  ASSERT_EQ(0, clause.size());
}

TEST(Clause, addLiteral) {
  Clause clause;
  clause.addLiteral(Literal(0));
  ASSERT_EQ(Literal(0), clause[0]);
}

TEST(Clause, getNLiterals) {
  Clause clause;
  for(int i=0; i < 10; ++i)
    clause.addLiteral(Literal(0));
  ASSERT_EQ(10, clause.getNLiterals());
}

TEST(Clause, clear) {
  Clause clause;
  for(int i=0; i < 10; ++i)
    clause.addLiteral(Literal(0));
  clause.clear();
  ASSERT_EQ(0, clause.getNLiterals());
}

TEST(Clause, containsLiteral) {
  Clause clause;
  clause.addLiteral(Literal(1));
  ASSERT_TRUE(clause.contains(Literal(1)));
}

TEST(Clause, doesNotcontainLiteral) {
  Clause clause;
  ASSERT_FALSE(clause.contains(Literal(1)));
}

TEST(Clause, removeLiteralNonExistantLit) {
  Clause clause;
  clause.addLiteral(Literal(2));
  clause.removeLiteral(Literal(1));
  ASSERT_EQ(1, clause.getNLiterals());
}

TEST(Clause, getWatch1) {
  Clause clause;
  clause.setWatch1(Literal(1));
  ASSERT_TRUE(clause.isWatch1Set());
  ASSERT_EQ(Literal(1), clause.getWatch1());
}

TEST(Clause, getWatch2) {
  Clause clause;
  clause.setWatch2(Literal(2));
  ASSERT_TRUE(clause.isWatch2Set());
  ASSERT_EQ(Literal(2), clause.getWatch2());
}

TEST(Clause, getNonsetWatch1) {
  Clause clause;
  ASSERT_FALSE(clause.isWatch1Set());
  ASSERT_EQ(Literal(), clause.getWatch1());
}

TEST(Clause, getNonsetWatch2) {
  Clause clause;
  ASSERT_FALSE(clause.isWatch2Set());
  ASSERT_EQ(Literal(), clause.getWatch2());
}

TEST_F(ClauseTest, getWatch1Pos) {
  clause.setWatch1(clause[2]);
  ASSERT_EQ(2, clause.getWatch1Pos());
}

TEST_F(ClauseTest, getWatch1PosT2) {
  clause.setWatch1(clause[0]);
  ASSERT_EQ(0, clause.getWatch1Pos());
}

TEST_F(ClauseTest, getWatch2Pos) {
  clause.setWatch2(clause[0]);
  ASSERT_EQ(0, clause.getWatch2Pos());
}

TEST_F(ClauseTest, getWatch2PosT2) {
  clause.setWatch2(clause[2]);
  ASSERT_EQ(2, clause.getWatch2Pos());
}

TEST_F(ClauseTest, switchWatch1Pos) {
  clause.setWatch2(clause[2]);
  clause.switchWatch1Pos();
  ASSERT_EQ(clause[0], clause.getWatch1());
}

TEST_F(ClauseTest, switchWatch2Pos) {
  clause.setWatch2(clause[2]);
  clause.switchWatch2Pos();
  ASSERT_EQ(clause[1], clause.getWatch2());
}

TEST(Formula, setNVars) {
  Formula F;
  F.setNVars(100);
  ASSERT_EQ(100, F.getNVars());
}


TEST(Formula, setNClauses) {
  Formula F;
  F.setNClauses(100);
  ASSERT_EQ(100, F.getNClauses());
}


TEST(Formula, getClauses) {
  Formula F;
  F.addClause(Clause());
  std::vector<Clause> clauses = F.getClauses();
  ASSERT_EQ(1, clauses.size());
}

TEST(Vec, contains) {
  Vec<Literal> trail;
  trail.push(Literal(1));
  trail.push(Literal(2));
  ASSERT_EQ(true, trail.satisfies(Literal(1)));
}

TEST(Vec, doesNotContain) {
  Vec<Literal> trail;
  ASSERT_FALSE(trail.satisfies(Literal(1))) << "In an empty trail check for a literal";
}


int main(int argc, char **argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
