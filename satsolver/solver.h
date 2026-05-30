#ifndef SOLVER_H
#define SOLVER_H
#include <map>
#include <deque>
#include <memory>
#include <queue>

#include "core/formula.h"
#include "core/clause.h"
#include "vec.h"
#include "utils/queueutils.h"
#include "../sudoku_decoder.h"
#include "common.h"

#include <mutex>
#include <condition_variable>
#include <string>
#include <thread>

class Solver;
class MainWindow;
enum DecisionHeuristic {
  DLIS=0,
  VSID=1,
};

#include "MainWindow.h"


enum SolverState {
  SSTATE_SAT,
  SSTATE_UNSAT,
  SSTATE_UNDEF,
};


class Solver {
  // TODO: use cref instead of clause for VarData
protected:
  struct VarData { Clause reason; int level; };
  static inline VarData mkLitData(Clause cr, int l){ VarData d = {cr, l}; return d; }

  Formula            F;
  Vec<Literal>       trail;         // Assignment stack
  Vec<int>           trail_lim;     // Separator indices for different decision levels in 'trail'.
  int                decisions;
  int                numLevelsJumped;
  int                conflicts;
  int                propagations;
  
  SolverState        state;
  bool               isConflicting;

  std::deque<Literal>        propQueue;
  std::shared_ptr<Clause>    conflictClause;
  std::map<Literal, VarData> varData;// TODO: use variable to store vardata instead of literal
  std::map<Literal, std::vector<std::shared_ptr<Clause>>> watches;

  // For the decision heuristics (Dynamic largest individual sum DLIS)
public:
  int                getDecisions();
  int                getNumLevelsJumped();
  int                getConflicts();
  int                getPropagations();
  
protected:
  DecisionHeuristic currDecisionRule;
  
  void useDecisionHeurstic(DecisionHeuristic d); 
  DecisionHeuristic decisionRule();


  // VSID decision heuristic
  struct LitOrder {
    const std::map<Literal, double>& activity;
    LitOrder(const std::map<Literal, double>& act) : activity(act) { }
    bool operator () (Literal x, Literal y) const { return activity.at(x) < activity.at(y); }    
  };

  int next_var;
  std::map<Literal, double> activity;
  std::map<Literal, bool> prevSeen;
  std::map<Literal, bool>   decision; // Declares if a variable is eligible for selection in the VSID decision heuristic.
  double lit_decay;
  double lit_inc;
  std::map<Literal, lbool> assigns;
  
  //  std::priority_queue<Literal, std::vector<Literal>, LitOrder> order_heap;
  std::vector<Literal> order_heap;
  void       newVar           (bool b = true);
  void       litDecayActivity ();
  void       litBumpActivity  (Literal v);
  void       litBumpActivity  (Literal v, double inc);
  void       litRescaleActivity();
  //  void reorderHeap();
  void       setDecisionLit   (Literal v, bool b);
  void       insertLitOrder   (Literal x);
  lbool      value            (Var v);
  lbool      value            (Literal p);
  void litEnqueue       (Literal l, Clause reason);

  Literal selectLitUsingVSID();

  // DLIS decision heuristic

  std::map<Literal, double> activity_dlis;
  std::priority_queue<Literal, std::vector<Literal>, LitOrder> order_heap_dlis;
  
  Literal selectLitUsingDLIS();
  std::map<Literal, int> dlis;
  std::multimap<int, Literal> dlisReverse;

  int verb;

  // Efficient data structures used with the conflict clause
  std::map<Literal, bool> Ch; // returns true if l is in C
  Literal                 Cl; // last asserted literal from ~C
  Clause                  Cp; // list of literals from lower decision levels from C
  int                     Cn; // no of literals from highest decision level



  Clause removeDuplicateLiteral(Clause& clause);
  bool containsTrueLiteral(Clause clause);
  
  void   assertLiteral                 (Literal& l, bool decision);
  void   notifyWatches                 (Literal l);
  bool   isNonWatchedUnfalsifiedLiteral(Literal l,Clause& c);
  bool   isUnfalsifiedLiteral          (Literal& l);
  void   swapWatches                   (Clause& clause);
  void   setWatch1                     (std::shared_ptr<Clause>& clause, Literal l);
  void   setWatch2                     (std::shared_ptr<Clause>& clause, Literal l);
  void   assignWatchPositions          (std::shared_ptr<Clause>& clause);

  typedef Literal::LState litState;

  bool   applyUnitPropagate            ();

  bool   isTautological                (Clause clause);

  // While loop
  void         exhaustiveUnitPropagate();
  void         applyConflict();
  void         applyExplainEmpty();
  void         applyLearn();
  void         applyExplainUIP();
  void         applyBackjump();
  void         applyDecide();
  
  void         applyExplain(Literal l);
  void         resolve(Clause c, Literal l);
  bool         isUIP();
  void         buildC();
  int          getBackjumpLevel();
  int          maxLevel(Clause c);
  Literal      selectLiteral();
  

  void updateSatisfiedClauses(Literal& l);
  // Modify the conflict clause
  void         addLiteral(Literal l);
  void         removeLiteral(Literal l);

  void newDecisionLevel();
  void prefixToLevel(int level);
  int  decisionLevel();
  Literal findLastAssertedLiteral(Clause clause);
  void findCl();

  // For the decision heuristic
  void calculateDLIS();
  void updateDLIS(Literal l);
  //  void recalculateDLIS();
  //  std::pair<const int, Literal> findNode(std::pair<Literal, int> l);

  void textAfterSimp();
  void printTrail();
  void printTrailLim();
  void printQueue();
  void printCh();
  void printDLIS();
  void printWatchesListFor(Literal l);

  enum Format {
    LIT,
    VAR,
  };
  Format format;
  void printActivity();
  void printOrderHeap();
  void printOrderHeapDLIS();
  void printAssigns();
  void printFormula(Formula& F);

public:
  Solver(std::mutex& mut, std::condition_variable& cvar, std::string& ready, std::string& processed);
  Solver(MainWindow* app, std::mutex& mut, std::condition_variable& cvar, std::string& ready, std::string& processed, int verbosity);
  Vec<Literal>& solve(Formula& rawF);
  SolverState getState();
  void addClause(Clause& clause);
  void setNVars(int varNo);
  void setNClauses(int clauseNo);
  Formula& getFormula();

  int cnt = 0;

  std::vector<Literal> solve_problem(std::string& fileName, DecisionHeuristic decisionHeuristic, bool is_interactive);

  // GUI related
  MainWindow* gui;
  bool isInteractive;
  void printRelevantRowVars(int col, int row, SudokuDecoder& decoder);
  void printRelevantColumnVars(int col, int row, SudokuDecoder& decoder);
  void printRelevantSquareVars(int col, int row, SudokuDecoder& decoder);

  void setInteractive(bool value);

  std::mutex& m;
  std::condition_variable& cv;
  std::string& ready;
  std::string& processed;

};

inline void Solver::setInteractive(bool value) {
  isInteractive = value;
}

inline int Solver::getNumLevelsJumped() {
  return numLevelsJumped;
}

inline int Solver::getDecisions() {
  return decisions;
}

inline int Solver::getConflicts() {
  return conflicts;
}

inline int Solver::getPropagations() {
  return propagations;
}

inline SolverState Solver::getState() {
  return state;
}

inline void Solver::litDecayActivity()
{ 
  lit_inc *= (1 / lit_decay);
}

inline void Solver::litRescaleActivity() {
  for(auto& pair : activity)
    activity[pair.first] *= 1e-100;
  lit_inc *= 1e-100;

}

inline void Solver::litBumpActivity(Literal v) { litBumpActivity(v, lit_inc); }
inline void Solver::litBumpActivity(Literal v, double inc) {
  activity[v] += lit_inc;
  if(activity[v] > 1e100)
    litRescaleActivity();

  // Update order_heap with respect to new activity:
  reorderHeap(order_heap, LitOrder(activity));
}

inline DecisionHeuristic Solver::decisionRule() { return currDecisionRule; }
inline void Solver::useDecisionHeurstic(DecisionHeuristic d)
{
  if(d == DLIS)
    currDecisionRule = DLIS;
  else if(d == VSID)
    currDecisionRule = VSID;
}

inline void Solver::setDecisionLit(Literal v, bool b)
{
  decision[v] = b;
  insertLitOrder(v);
}
inline void Solver::insertLitOrder(Literal x) {
  if(decisionRule() == VSID) {
    if(!inHeap(order_heap, x) && decision[x]) {
      order_heap.push_back(x);
      std::push_heap(order_heap.begin(), order_heap.end(), LitOrder(activity));
    }
  } else if(decisionRule() == DLIS) {
    if(!inQueue(order_heap_dlis, x)) {
      order_heap_dlis.push(x);
      reorderQueue(order_heap_dlis, LitOrder(activity_dlis));
    }
  }
}
inline lbool Solver::value (Var v) { return assigns[v]; } // this function should be const
inline lbool Solver::value (Literal l) { return assigns[l.var()]; }

#endif
