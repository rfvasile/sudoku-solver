#ifndef DIMACS_H
#define DIMACS_H

#include <fstream>
#include <istream>
#include <vector>
#include "utils/ParseUtils.h"
#include "core/formula.h"
#include "solver.h"

using std::ifstream;
using std::cout;
using std::vector;

// Might need to include Solver S as a parameter here
static void readClause(std::istream& in, vector<Literal>& lits) {
  int parsed_lit, var;
  lits.clear();
  for (;;) {
    in >> parsed_lit;
    if (in.eof()) return;
    if (parsed_lit == 0) break;
    var = abs(parsed_lit);
    lits.push_back((parsed_lit > 0) ? Literal(var, false) : Literal(var, true));
  }
}


static void parse_DIMACS_main(std::istream& in, Formula& F) {
  vector<Literal> lits;
  int vars    = 0;
  int clauses = 0;
  int cnt     = 0;
  while (!in.eof()) {
    if (in.peek() == 'p') {
      if (matchesExactly(in, "p cnf")) {
	in >> vars;
	in >> clauses;
	F.setNVars(vars);
	F.setNClauses(clauses);
      }
      else {
	cout<<"PARSE ERROR! Unexpected char:"<<in.peek();
      }
    }
    else if (in.peek() == 'c') {
      std::string line;
      std::getline(in, line);
    } else {
      readClause(in, lits);
      if(lits.size() > 0) {
	cnt++;
	Clause c (lits);
	F.addClause(c);
      }
      if (in.eof()) break;
    }
  }
  if ((cnt) != clauses)
    cout<<"PARSE ERROR! DIMACS header mismatcs, wrong number of clauses: actual=" << cnt << " expected=" << clauses << "\n";
}

static void parse_DIMACS(std::string filePath, Formula& F) {
  ifstream in_file;
  if(filePath.size() > 0) {
    in_file.open(filePath);
    if (!in_file)
      cout<< "Unable to open file" << filePath << "\n";
  }

  std::istream& in = (filePath.size() > 0) ? in_file : std::cin;
  parse_DIMACS_main(in, F);

  if(filePath.size() > 0)
    in_file.close();
}

#endif
