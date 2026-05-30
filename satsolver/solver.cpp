#include <algorithm>
#include <assert.h>
#include <iomanip>
#include <stdio.h>
#include "solver.h"
#include "core/clause.h"
#include "utils/MapUtils.h"
#include "core/Dimacs.h"

// Change this constructor to turn verbosity on/off: verb(0) for no output
Solver::Solver(std::mutex& mut, std::condition_variable& cvar, std::string& ready, std::string& processed): m(mut), cv(cvar), ready(ready), processed(processed), F(), trail(), state(SSTATE_UNDEF), watches(), propQueue(), isConflicting(), conflictClause(), decisions(0), conflicts(0), propagations(0), Cn(0), Cp(), currDecisionRule(VSID), order_heap(), next_var(1), lit_decay(0.95), lit_inc(1), format(LIT), verb(0), order_heap_dlis(activity_dlis), gui(NULL), isInteractive(false), numLevelsJumped(0) { }

Solver::Solver(MainWindow* app, std::mutex& mut, std::condition_variable& cvar, std::string& ready, std::string& processed, int verbosity): m(mut), cv(cvar), ready(ready), processed(processed), F(), trail(), state(SSTATE_UNDEF), watches(), propQueue(), isConflicting(), conflictClause(), decisions(0), conflicts(0), propagations(0), Cn(0), Cp(), currDecisionRule(VSID), order_heap(), next_var(1), lit_decay(0.95), lit_inc(1), format(LIT), verb(verbosity), order_heap_dlis(activity_dlis),
                                                                                                                                            gui(app), isInteractive(false), numLevelsJumped(0) { }

void Solver::swapWatches(Clause& clause) {
  Literal watch1 = clause.getWatch1();
  clause.setWatch1(clause.getWatch2());
  clause.setWatch2(watch1);
}

void Solver::newDecisionLevel() {
  trail_lim.push(trail.size());
}

int Solver::decisionLevel() {
  return trail_lim.size();
}

void Solver::setWatch1(std::shared_ptr<Clause>& clause, Literal l) { 
  clause->setWatch1(l);
  
  watches[l].push_back(clause);
}

void Solver::setWatch2(std::shared_ptr<Clause>& clause, Literal l) {
  clause->setWatch2(l);
  watches[l].push_back(clause);
}

bool Solver::isNonWatchedUnfalsifiedLiteral(Literal l,Clause& c) {
  return (c.contains(l) && l != c.getWatch1() && l != c.getWatch2() && !(trail.satisfies(~l)));
}

void Solver::printWatchesListFor(Literal l) {
  std::cout<<"Printing watch lists for literal "<<l<<"\n";
  int i = 1;
  for(std::shared_ptr<Clause> clause : watches[l]) {
    std::cout<<"Clause "<<i<<" is: "<<*clause<<"\n";
    i++;
  }
}

void Solver::notifyWatches(Literal l) {
  if(verb > 0)
    std::cout<<"   Watcher list for variable "<<l<<" is being updated\n";

  l.setState(litState::STATE_FALSE);
  
  std::vector<std::shared_ptr<Clause>> newWL;
  Literal watch1;
  Literal watch2;

  if(verb > 0)
    printWatchesListFor(l);
  for(std::shared_ptr<Clause> clause : watches[l]) {
    watch1 = clause->getWatch1();
    watch2 = clause->getWatch2();
    if(watch1 == l) {
      // if(verb > 0)
      //    std::cout<<"    Literal "<<l<<" becomes false and is watch1 for clause: "<<*clause<<" so switch watches.\n";
      swapWatches(*clause);
      Literal aux = watch1;
      watch1 = watch2;
      watch2 = aux;
    }
    if(trail.satisfies(clause->getWatch1())) {
      if(verb > 0)
        std::cout<<"    Watch1("<<watch1<<") is satisfied by the trail. Add: "<<*clause<<" to the watcher list for variable: "<<l<<"\n";
      newWL.push_back(clause);
    }
    else {
      bool skip = false;
      for(int i=0; i<clause->getNLiterals(); i++) {
        if(isNonWatchedUnfalsifiedLiteral((*clause)[i], *clause)) {
          // if(verb > 0)
          //    std::cout<<"    There exists a non watched unfalsified literal in: "<<*clause<<" so set watch2 to "<<(*clause)[i]<<"\n";
          setWatch2(clause, (*clause)[i]);
          skip = true;
          break;
        }
      }
      if(!skip) {
        if(trail.satisfies(~watch1)) {
          if(verb > 0) {
            std::cout<<"    Literals: ";
            for (Literal l : ~(*clause))
              std::cout<<l<<" ";
            std::cout<<"are all in the trail so "<<*clause<<" is a conflict clause. Raise conflict! (watch1="<<watch1<<", watch2="<<watch2<<")\n    ";
            printTrail();
            std::cout<<"\n";
          }
          isConflicting = true;
          conflictClause = clause;
          newWL.push_back(clause);
        }
        else {
          if(verb > 0) {
            std::cout<<"    Clause: "<<*clause<<" becomes a unit clause. Pushing "<<watch1<<" to the propagation queue.\n";
            std::cout<<"    Reason for propagating variable "<<watch1<<" is clause:"<<*clause<<". Decision level is "<<decisionLevel()<<"\n";
          }
          if (std::find(propQueue.begin(), propQueue.end(), watch1) == propQueue.end()) {
            varData[watch1] = mkLitData(*clause, decisionLevel());
            propQueue.push_back(watch1);
            newWL.push_back(clause);
          }
          else {
            varData[watch1] = mkLitData(*clause, decisionLevel());
            newWL.push_back(clause);
            if(verb > 0)
              std::cout<<"    Not adding "<<watch1<<" to the propagation queue because it already exists\n";
          }
        }
      }
    }
  }
  watches[l] = newWL;
}


void Solver::assertLiteral(Literal& l, bool decision) {
  if(decision) {
    newDecisionLevel();
    l.setDecision(decision);
    l.setState(litState::STATE_DECISION);

    varData[l] = mkLitData(Clause(), decisionLevel()); 
  }
  if(decisionRule() == VSID || decisionRule() == DLIS) {
    assigns[l.var()] = lbool(!(l.sign()));
  }

  
  trail.push(l);


  if(verb > 0) {
    std::cout<<"   Variable "<<l<<" was pushed to trail. ";
    printTrail();
    std::cout<<"\n";
  }
  notifyWatches(~l);
}

void Solver::updateDLIS(Literal l) {
  typedef std::multimap<int, Literal>::reverse_iterator reverse_it;
  Literal l_not = ~l;

  for(reverse_it it = dlisReverse.rbegin(); it != dlisReverse.rend(); it++)
    if(l == it->second && it->second.getState() == litState::STATE_UNDEF) {
      it->second.setState(litState::STATE_TRUE);
    }
    else if (l_not == it->second && it->second.getState() == litState::STATE_UNDEF)
      it->second.setState(litState::STATE_FALSE);
}

bool Solver::applyUnitPropagate() {
  if(verb > 0) {
    if(propQueue.empty()) {
      std::cout<<"   There will be no literals propagated\n\n";
    }
  }
  
  if(propQueue.empty()) {
    return false;
  }
  else {
    if(verb > 0)
      std::cout<<"Variable "<<propQueue.front()<<" will be propagated\n";

    if(decisionRule() == DLIS)
      updateDLIS(propQueue.front());

    if(isInteractive) {
      gui->updatePropagatedLit(propQueue.front());
    }

    propagations += 1;
    assertLiteral(propQueue.front(), false);
    propQueue.pop_front();

    if(verb > 0)
      std::cout<<"\n";

    return true;
  }
}

void Solver::exhaustiveUnitPropagate() {
  bool ret;
  if(verb > 0) {
    std::cout<<"In PROPAGATE\n";
    printQueue();
  }
  
  do {
    ret = applyUnitPropagate();
  } while(!isConflicting && ret); 

}

bool Solver::isTautological(Clause clause) {
  std::vector<Literal> literals = clause.getLiterals();
  std::sort(literals.begin(), literals.end());
  int n = literals.size();
  int i;
  for (i=0; i<n-1; i++)
    if ((literals[i].getIndex() % 2 == 0) && literals[i].getIndex() == (literals[i+1].getIndex() - 1))
      return true;
  return false;
}

bool Solver::containsTrueLiteral(Clause clause) {
  for(Literal l : clause)
    if (trail.satisfies(l))
      return true;
  return false;
}

Clause Solver::removeDuplicateLiteral(Clause& clause) {
  Clause ret;
  for(const Literal& literal : clause) {
    if (!(ret.contains(literal)))
      ret.addLiteral(literal);
  }
  return ret;
}

bool Solver::isUnfalsifiedLiteral(Literal& l) {
  return !trail.satisfies(~l);
}

void Solver::assignWatchPositions(std::shared_ptr<Clause>& clause) {
  if(clause->getWatch1Pos() != 0 && clause->isWatch1Set())
    clause->switchWatch1Pos();
  
  if(clause->getWatch2Pos() != 1 && clause->isWatch2Set())
    clause->switchWatch2Pos();
}

void Solver::addClause(Clause& clause) {
  clause = removeDuplicateLiteral(clause);

  if(containsTrueLiteral(clause)) {
    if(verb > 1)
      std::cout<<"Clause: "<<clause<<" is already satisfied by the trail\n";
    return;
  }
  else if(clause.getNLiterals() == 0)
    state = SSTATE_UNSAT;
  else if(clause.getNLiterals() == 1) {
    if(trail.satisfies(~(clause[0]))) {
      if(verb > 1)
        std::cout<<"We have an empty clause at decision level 0: "<<clause<<". Set unsat flag\n";
      state = SSTATE_UNSAT;
    }
    else {
      if(verb > 1)
        std::cout<<"Unit clause:"<<clause<<" will be propagated\n";
      assertLiteral(clause[0], false);
      exhaustiveUnitPropagate();
    }
  }
  else if(isTautological(clause)) {
    if(verb > 1)
      std::cout<<"Clause: "<<clause<<" is tautological\n";
    return;
  }
  else {
    std::shared_ptr<Clause> s_clause = std::make_shared<Clause>(clause);

    for(int i=0; i<s_clause->getNLiterals(); i++) {
      if(isUnfalsifiedLiteral((*s_clause)[i]) && !((*s_clause).isWatch1Set())) {
        if(verb > 1)
          std::cout<<"Setting watch 1 for "<<clause<<" as "<<clause[i]<<"\n";
        setWatch1(s_clause, clause[i]);
        continue;
      }
      if(isUnfalsifiedLiteral((*s_clause)[i]) && (*s_clause).isWatch1Set()) {
        if(verb > 1)
          std::cout<<"   Setting watch 2 for "<<clause<<" as "<<clause[i]<<"\n";
        setWatch2(s_clause, clause[i]);
        break;
      }
    }

    assignWatchPositions(s_clause);
    
    if((*s_clause).isWatch1Set() && (*s_clause).isWatch2Set()) {
      if(verb > 1)
        std::cout<<"   Adding "<<*s_clause<<" to the formula\n";
      F.addClause(clause);
    }
    else if(!(*s_clause).isWatch1Set()) {
      if(verb > 1)
        std::cout<<"Failed to set any watch for "<<clause<<". Set unsat flag\n";
      state = SSTATE_UNSAT;
    }
    else {
      if(verb > 1)
        std::cout<<"   Failed to set watch 2\n";
      assertLiteral((*s_clause)[0], false);
      exhaustiveUnitPropagate();
    }
  }
}
 
void Solver::setNVars(int varNo) {
  F.setNVars(varNo);
}

void Solver::setNClauses(int clauseNo) {
  F.setNClauses(clauseNo);
}

Formula& Solver::getFormula() {
  return F;
}

void Solver::addLiteral(Literal l) {
  if(verb > 0)
    std::cout<<"        In addLiteral("<<l<<")\n";
  if(Ch[l] == false) {
    if(varData[~l].level != 0) {
      Ch[l] = true;
      if(varData[~l].level == decisionLevel()) {
        if(verb > 0)
          std::cout<<"          Cn="<<Cn<<"->"<<Cn+1<<"\n";
        Cn = Cn + 1;
      }
      else {
        if(verb > 0)
          std::cout<<"          Cp="<<Cp;
        Cp.addLiteral(l);

        if(verb > 0)
          std::cout<<"->"<<Cp<<"\n";
      }
    }
    else {
      if(verb > 0)
        std::cout<<"          Not doing anything because level of "<<~l<<" is 0.\n";
    }
  }
  else {
    if(verb > 0)
      std::cout<<"        Ch["<<l<<"]=true so not doing anything.\n";
  }
}


void Solver::findCl() {
  if(verb > 0) {
    std::cout<<"    In findCl. Trail size="<<trail.size()<<"\n    ";
    printTrail();
    std::cout<<"    \n";
    std::cout<<"    ";
    printCh();
  }

  
  int t_size = trail.size();
  do {
    t_size--;
    Cl = trail[t_size];
  } while(Ch[~Cl] == false && t_size>=0);

  if(verb > 0)
    std::cout<<"    Cl="<<Cl<<", Cn="<<Cn<<", Cp="<<Cp<<"\n";
}


Literal Solver::findLastAssertedLiteral(Clause clause) {
  int t_size = trail.size();
  do {
    t_size--;
    assert(t_size >= 0);
    Literal candidate = trail[t_size];
    if(clause.contains(candidate))
      return candidate;
  } while(t_size > 0);

  assert(false && "Expected to find an asserted literal in clause");
  return Literal();
}

void Solver::applyConflict() {
  if(verb > 0) {
    std::cout<<"In applyConflict\n";
    printTrail();
    std::cout<<". Conflict clause is: "<<*conflictClause<<"\n";
    for(Literal& l : *conflictClause) {
      std::cout<<"Decision level for literal "<<~l<<" is "<<varData[~l].level<<". ";
      std::cout<<"Reason for propagation is "<<varData[~l].reason<<"\n";
    }
  }
  
  conflicts += 1;
  Ch.clear();
  Cp.clear();
  Cn = 0;
    
  for(Literal l : *conflictClause) {
    addLiteral(l);
  }
  
  if(decisionLevel() > 0) {
    if(verb > 0)
      std::cout<<"Current decision level is "<<decisionLevel()<<", finding Cl:\n";
    findCl();
  }

  if(verb > 0) {
    std::cout<<"The number of literals in conflicting clause from current decision level is Cn="<<Cn<<"\n";
    std::cout<<"Literals from earlier decision levels are:"<<Cp<<"\n";
    std::cout<<"Last asserted variable is Cl="<<Cl<<"\n";
    printCh();
    std::cout<<"\n";
  }
}

void Solver::removeLiteral(Literal l) {
  if(decisionLevel() > 0) {
    Ch[l] = false;
    if(varData[~l].level == decisionLevel())
      Cn -= 1;
    else
      Cp.removeLiteral(l);
  }
  else {
    if(verb > 0)
      std::cout<<"      In removeLiteral: removing "<<l<<" from the conflict clause\n";
    conflictClause->removeLiteral(l);
  }
}

void Solver::printCh() {
  if(verb > 0)
    std::cout<<"Literals in Ch are: ";
  
  for(auto elem : Ch)
    if(Ch[elem.first])
      std::cout<<elem.first<<" ";

  if(verb > 0)
    std::cout<<"\n";
}

// l is the literal from the trail
// ~l is the literal from the conflict clause
void Solver::resolve(Clause reason, Literal l) {
  if(verb > 0) {
    std::cout<<"    In resolve: reason="<<reason<<", l="<<l<<"\n";
    std::cout<<"      ";
    printCh();
  }

  
  if(decisionRule() == VSID) {
    if(verb > 0)
      std::cout<<"Bumping activity of literal "<<~l<<"\n";
    litBumpActivity(~l);
  }

  removeLiteral(~l);

  for(Literal l_ : reason)
    if(l_ != l) {
      addLiteral(l_);
    }

  if(verb > 0) {
    std::cout<<"      ";
    printCh();
    std::cout<<"      End of resolve: Cn="<<Cn<<"\n";
  }
}

void Solver::applyExplain(Literal l) {
  if(verb > 0)
    if(decisionLevel() > 0)
      std::cout<<"  In applyExplain: Explaining variable "<<~l<<"\n";

  Clause reason = varData[l].reason;
  resolve(reason, l);
  
  findCl();
}

void Solver::applyExplainEmpty() {
  if(verb > 0)
    std::cout<<"In applyExplainEmpty\n";
  while(conflictClause->size() != 0) {
    if(verb > 0)
      std::cout<<"Last asserted variable in the conflict clause"<<*conflictClause<<" is:"<<findLastAssertedLiteral(~(*conflictClause))<<"\n";

    applyExplain(findLastAssertedLiteral(~(*conflictClause)));
  }

}

void Solver::applyLearn() {
  if(conflictClause->size() > 1) {
    F.addClause(*conflictClause);

    if(verb > 0)
      std::cout<<"Learning clause "<<*conflictClause<<"\n";
  }
  else {
    if(verb > 0)
      std::cout<<"Backjumping clause is a unit clause "<<*conflictClause<<". Not learning it.\n\n";
  }
}

bool Solver::isUIP() {
  return (Cn == 1);
}

// Cl is from the trail
// ~Cl is last asserted literal in conflict clause
void Solver::buildC() {
  conflictClause = std::make_shared<Clause>(Cp);
  conflictClause->addLiteral(~Cl);

  if (Cp.size() != 0) {
    setWatch1(conflictClause, ~Cl);
    setWatch2(conflictClause, ~(findLastAssertedLiteral(~Cp)));

    if(verb > 0)
      std::cout<<"Changing watch positions for "<<*conflictClause<<" with watch1="<<conflictClause->getWatch1()<<" and watch2="<<conflictClause->getWatch2()<<"\n";
    assignWatchPositions(conflictClause);

    if(verb > 0)
      std::cout<<"Changed their positions "<<*conflictClause<<", watch1="<<conflictClause->getWatch1()<<" and watch2="<<conflictClause->getWatch2()<<"\n";
  }
  
  
  // Setting the reason for propagating Cl

  if(verb > 0)
    std::cout<<"Watches for the backjumping clause are watch1="<<conflictClause->getWatch1()<<" and watch2="<<conflictClause->getWatch2()<<"\n";
}

// Cl is last asserted literal in the trail
void Solver::applyExplainUIP() {
  while(!isUIP())
    applyExplain(Cl);

  if(verb > 0)
    std::cout<<"Found a UIP="<<Cl<<". Building backjumping clause...\n";
  buildC();

  if(verb > 0)
    std::cout<<"Backjumping clause is: "<<*conflictClause<<"\n\n";
}

int Solver::maxLevel(Clause c) {
  int curr_level = 0, max_level = 0;
  for(Literal l : c){
    curr_level = varData[l].level;
    if(curr_level > max_level)
      max_level = curr_level;
  }
  return max_level;
}

int Solver::getBackjumpLevel() {
  return (Cp.size() != 0) ? maxLevel(~Cp) : 0;
}

void Solver::prefixToLevel(int level) {

  if(verb > 0)
    std::cout<<"  Literals:";
  for(int i=trail.size(); i>0; --i) {
    if(varData[trail.last()].level > level) {
      if(verb > 0)
        std::cout<<trail.last()<<" ";
      if(decisionRule() == VSID || decisionRule() == DLIS) {
        assigns[trail.last().var()] = l_Undef;
        insertLitOrder(trail.last());
        insertLitOrder(~(trail.last()));
      }

      if(isInteractive) {
        gui->updatePopOperation(trail.last());
      }

      trail.pop();

    }
    else
      break;
  }
  if(verb > 0) {
    std::cout<<"  were removed from the trail. Shrinking trail_lim:";
    printTrailLim();
  }
  
  trail_lim.shrink(trail_lim.size() - level);

  if(verb > 0) {
    std::cout<<". Into ";
    printTrailLim();
    std::cout<<"\n";
  }
}

Literal Solver::selectLitUsingDLIS() {
  Literal next;

  do {
    if(order_heap_dlis.empty())
      break;
    else {
      next = order_heap_dlis.top();
      order_heap_dlis.pop();
    }

    if(verb > 0)
      std::cout<<"Attempting to decide variable "<<next<<". assigns["<<next.var()<<"]="<<assigns[next.var()]<<". This should be equal to two for successfull selection.\n";
  } while (assigns[next.var()] != l_Undef);

  return next;
}

Literal Solver::selectLitUsingVSID() {
  Literal next;

  if(verb > 0) {
    std::cout<<"In DECIDE\n";
  }
  do {
    if(order_heap.empty())
      break;
    else {
      std::pop_heap(order_heap.begin(), order_heap.end(), LitOrder(activity));
      next = order_heap.back();
      order_heap.pop_back();
    }

    // if(verb > 0)
    //   std::cout<<"Attempting to decide literal "<<next<<". assigns["<<next.var()<<"]="<<assigns[next.var()]<<". This should be equal to two for successfull selection.\n";
  } while (assigns[next.var()] != l_Undef);
  
  return next;
}


Literal Solver::selectLiteral() {
  if     (decisionRule() == DLIS)
    return selectLitUsingDLIS();
  else if(decisionRule() == VSID)
    return selectLitUsingVSID();

  assert(false && "Unknown decision heuristic");
  return Literal();
}

void Solver::applyDecide() {
  decisions++;
  Literal l =  selectLiteral();

  if(verb > 0)
    std::cout<<"After deciding and asserting variable "<<l<<"\n";

  if(isInteractive) {
    gui->updateDecisionLit(l);
  }

  assertLiteral(l, true);

  if(verb > 0)
    std::cout<<"\n";
}

void Solver::applyBackjump() {
  int level = getBackjumpLevel();

  if(verb > 0) {
    printTrail();
    std::cout<<"\nBackjumping to level "<<level<<". Current level: "<<decisionLevel()<<"\n";
  }

  if((decisionLevel() - level) > numLevelsJumped)
    numLevelsJumped = (decisionLevel() - level);
  
  prefixToLevel(level);
  isConflicting = false;
  propQueue.clear();
  propQueue.push_back(~Cl);

  if(verb > 0)
    std::cout<<"Setting the reason clause for propagating "<<~Cl<<" to "<<*conflictClause<<"\n";

  varData[~Cl] = mkLitData(*conflictClause, decisionLevel());

  if(verb > 0) {
    std::cout<<"Prefix to current decision level is "<<trail<<"\n";
    printTrail();
    std::cout<<"\n\n";
  }
}

// TODO: this should probably hold a reference to a reason clause
void Solver::litEnqueue(Literal l, Clause reason)
{
  assert(value(l) == l_Undef);
  assigns[l.var()] = lbool(!(l.sign()));
  varData[l] = mkLitData(reason, decisionLevel());
  trail.push(l);
}

void Solver::newVar(bool b) {
  int v = next_var++;
  Literal pos_lit(v, false);
  Literal neg_lit(v, true);

  assigns[v] = l_Undef;
  if(decisionRule() == VSID) {
    activity.insert(std::make_pair(pos_lit, 0));
    activity.insert(std::make_pair(neg_lit, 0));
  }
  else if(decisionRule() == DLIS) {
    activity_dlis.insert(std::make_pair(pos_lit, 0));
    activity_dlis.insert(std::make_pair(neg_lit, 0)); }
  setDecisionLit(pos_lit, b);
  setDecisionLit(neg_lit, b);
}

void Solver::calculateDLIS() {
  for(const Clause& c : F.getClauses())
    for(const Literal& l : c) {
      if(!c.isSatisfied())
        dlis[l]++;
      else
        break;
    }

  dlisReverse = flip_map(dlis);
}

void Solver::printQueue() {
  typedef std::deque<Literal>::iterator it;
  std::cout<<"propQueue=";
  for(it lit=propQueue.begin(); lit != propQueue.end(); ++lit)
    std::cout<<*lit<<" ";
  std::cout<<"\n";
}

void Solver::printTrailLim() {
  for(int i=0; i<trail_lim.size(); ++i)
    std::cout<<trail_lim[i]<<" ";
}

void Solver::printTrail() {
  if(format == VAR) {
    std::cout<<"Trail := ";
    for(int i=0; i<trail.size(); ++i)
      if(trail[i].isDecision())
        {
          if(trail[i].getIndex() % 2 == 0)
            std::cout<<"|"<<trail[i].var()<<" ";
          else
            std::cout<<"|-"<<trail[i].var()<<" ";
        }
      else {
        if(trail[i].getIndex() % 2 == 0)
          std::cout<<trail[i].var()<<" ";
        else
          std::cout<<"-"<<trail[i].var()<<" ";
      }
  }
  else {
    std::cout<<"Trail := ";
    for(int i=0; i<trail.size(); ++i)
      if(trail[i].isDecision())
        std::cout<<"|"<<trail[i]<<" ";
      else
        std::cout<<trail[i]<<" ";
  }
}

void Solver::printDLIS() {
  std::cout<<"DLIS map for literals is:\n";
  std::multimap<int, Literal>::reverse_iterator pair;
  for (pair=dlisReverse.rbegin(); pair!=dlisReverse.rend(); ++pair)
    std::cout<<"Value is: "<<pair->first<<". Variable is:"<<pair->second<<"\n";
}

void Solver::printActivity() {
  std::cout<<"Activity for each variable is:\n";
  for(std::map<Literal, double>::iterator it=activity.begin(); it!=activity.end(); ++it) {
    std::cout<<"Variable "<<it->first<<" has activity "<<it->second<<"\n";
  }
}

void Solver::printOrderHeap() {
  int dispPercentage = 40;
  int numElemToPrint = (dispPercentage * F.getNClauses()) / 100;
  auto lit_order = order_heap;

  std::cout<<"Order heap is the following\n";
  while(!lit_order.empty()) {
    std::pop_heap(lit_order.begin(), lit_order.end(), LitOrder(activity));
    Literal elem = lit_order.back();
    lit_order.pop_back();

    if(numElemToPrint < 0)
      return;
    else
      numElemToPrint--;
    std::cout << "Variable " << std::setw(3) << elem << " has activity " << activity.at(elem) << "\n";
  }

  if(dispPercentage < 100)
    std::cout<<"...("<<dispPercentage<<"%)\n\n";
  else
    std::cout<<"\n\n";
}


void Solver::printOrderHeapDLIS() {
  auto lit_order = order_heap_dlis;
  std::cout<<"Variable order is the following:\n";
  while(!lit_order.empty()) {
    Literal elem = lit_order.top();
    lit_order.pop();
    std::cout<<"Variable "<<elem.var()<<" has number of occurances "<<activity_dlis.at(elem)<<"\n";
  }
}

void Solver::printAssigns() {
  for(int i=1; i<=assigns.size(); ++i) {
    std::cout<<"assigns["<<i<<"]="<<value(i)<<"\n";
  }
}


void Solver::textAfterSimp() {
  std::cout<<"Watches are the following:\n";

  int dispPercentage = 20;
  int numElemToPrint = (dispPercentage * watches.size()) / 100;
  for(auto const &pair : watches) {
    if(numElemToPrint < 0)
      break;
    std::cout<<"Variable "<<pair.first<<" watches:\n";
    for(const std::shared_ptr<Clause>& c : pair.second) {
      std::cout << std::left << std::setw(20) << *c
                << " has watch variables " << c->getWatch1() << " " << c->getWatch2()
                << std::right << "\n";
    }
    numElemToPrint--;
  }
  if(dispPercentage < 100)
    std::cout<<"...("<<dispPercentage<<"%)\n\n";
  else
    std::cout<<"\n\n";

}

void Solver::printFormula(Formula& F) {
  int dispPercentage = 40;
  int numElemToPrint = (dispPercentage * F.getNClauses()) / 100;
  
  for(Clause c : F.getClauses()) {
    if(numElemToPrint < 0)
      break;
    numElemToPrint--;
    std::cout<<c<<'\n';
  }
  if(dispPercentage < 100)
    std::cout<<"...("<<dispPercentage<<"%)\n\n";
  else
    std::cout<<"\n\n";
  
}

Vec<Literal>& Solver::solve(Formula& rawF) {
  if(verb > 0)
    std::cout<<"Beginning to solve\n";

  state = SSTATE_UNDEF;
  F.setNVars(rawF.getNVars());
  F.setNClauses(rawF.getNClauses());

  if(verb > 0) {
    std::cout<<"Number of variables: "<<F.getNVars()<<". Number of clauses:"<<F.getNClauses()<<"\n";
    if(verb > 1) {
      std::cout<<"Initial formula\n";
      printFormula(rawF);
    }
  }

  if (decisionRule() == VSID || decisionRule() == DLIS) {
    for(int v=1; v <= F.getNVars(); v++)
      newVar();
  }

  if(verb > 0)
    std::cout<<"Simplifying formula\n";
  for(Clause& c : rawF.getClauses()) {
    addClause(c);
  }
  if(decisionRule() == DLIS) {
    for(Clause& c : F.getClauses())
      if(decisionRule() == DLIS)
        for(Literal& l : c) {
          activity_dlis[l]++;
        }
    reorderQueue(order_heap_dlis, LitOrder(activity_dlis));
  }

  if(verb > 0) {
    std::cout<<"\nSimplified solver formula\n";
    printFormula(F);
  }

  if (decisionRule() == DLIS) {
    //    calculateDLIS(); printDLIS
    if(verb > 0)
      printOrderHeapDLIS();
  }
  
  if(verb > 0) {
    textAfterSimp();
  }

  if(verb > 0)
    std::cout<<"Simplifications complete. Starting to solve...\n";

  while(state == SSTATE_UNDEF) {
    exhaustiveUnitPropagate();
    if(isConflicting) {
      applyConflict();
      if(decisionLevel() == 0) {
        applyExplainEmpty();
        applyLearn();
        state = SSTATE_UNSAT;
      }
      else {
        if(decisionRule() == VSID) { // This is where I decay then bump
          litDecayActivity();
        }

        applyExplainUIP();
        applyLearn();
        applyBackjump();
        if((decisionRule() == VSID) && (verb > 0)) {
          printOrderHeap();
        }
      }
    }
    else {
      if(trail.size() == F.getNVars())
        state = SSTATE_SAT;
      else {
        applyDecide();
      }
    }
  }
  return trail;
}

std::vector<Literal> Solver::solve_problem(std::string& fileName, DecisionHeuristic decisionHeuristic, bool is_interactive) {
  isInteractive = is_interactive;

  if(isInteractive) {
    {
      std::unique_lock<std::mutex> lk(m);
      cv.wait(lk, [&]{return ready=="yes";});
    }
  }
  Formula rawF;
  
  parse_DIMACS(fileName, rawF);

  
  useDecisionHeurstic(decisionHeuristic);

  if(verb > 0) {
    std::cout<<"Solving the problem using the ";
    decisionRule() == VSID ? std::cout<<"VSIDS " : std::cout<<"DLIS ";
    std::cout<<"decision heuristic!\n";
  }

  Vec<Literal>& vec_sol = solve(rawF);

  std::vector<Literal> sol;
  for(int i=0; i < vec_sol.size(); i++)
    sol.push_back(vec_sol[i]);

  processed = "yes";
  return sol;

}

void Solver::printRelevantSquareVars(int col, int row, SudokuDecoder& decoder) {
  std::vector<Literal> vsquare, vsquare_neg;

  for(int i=0; i < trail.size(); ++i)
    if(decoder.isLiteralInRightSquare(trail[i], row, col))
      if(trail[i].getVariable() < 0)
        vsquare_neg.push_back(trail[i]);
      else
        vsquare.push_back(trail[i]);

  std::cout<<"The square relevant variables are: ";
  for(Literal& l : vsquare)
    std::cout<<l<<" ";
  std::cout<<"\n";
  
  std::cout<<"The excluded square variables are: ";
  for(Literal& l : vsquare_neg)
    std::cout<<l<<" ";
  std::cout<<"\n";
}

void Solver::printRelevantRowVars(int col, int row, SudokuDecoder& decoder) {
  std::vector<Literal> vrow, vrow_negated;
  
  for(int i=0; i < trail.size(); ++i)
    if(decoder.isLiteralOnRow(trail[i], row))
      if(trail[i].getVariable() < 0)
        vrow_negated.push_back(trail[i]);
      else
        vrow.push_back(trail[i]);

  std::cout<<"The row relevant variables are: ";
  for(Literal& l : vrow)
    std::cout<<l<<" ";
  std::cout<<"\n";

  std::cout<<"The excluded row variables are: ";
  for(Literal& l : vrow_negated)
    std::cout<<l<<" ";
  std::cout<<"\n";


}

void Solver::printRelevantColumnVars(int col, int row, SudokuDecoder& decoder) {
  std::vector<Literal> vcol, vcol_negated;

  for(int i=0; i < trail.size(); ++i) {
    if(decoder.isLiteralOnColumn(trail[i], col)) {
      if(trail[i].getVariable() < 0)
        vcol_negated.push_back(trail[i]);
      else
        vcol.push_back(trail[i]);
    }
  }

  std::cout<<"The column relevant variables are: ";
  for(Literal& l : vcol)
    std::cout<<l<<" ";
  std::cout<<"\n";

  std::cout<<"The excluded column variables are: ";
  for(Literal& l : vcol_negated)
    std::cout<<l<<" ";
  std::cout<<"\n";
  
  
}
