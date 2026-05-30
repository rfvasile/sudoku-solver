#include <iostream>
#include <queue>
#include <map>
#include "vec.h"
#include "core/literal.h"
#include "core/clause.h"
#include "core/formula.h"

#include "vec.h"
#include <vector>
#include "solver.h"
#include "vec.h"

#include <utility>
#include <fstream>
#include <string>
using std::vector;
using std::cin;
using std::cout;

#include "core/Dimacs.h"
#include "../sudoku_decoder.h"

std::ofstream outfile;

int main(int argc, char *argv[]) {
  std::mutex m;
  std::condition_variable cv;
  std::string ready;
  std::string processed;
  Formula rawF;

  if(argc == 2)
    parse_DIMACS(argv[1], rawF);
  else
    parse_DIMACS("", rawF);

  Solver S(m, cv, ready, processed);
  S.solve(rawF);
  
  if(S.getState() == SSTATE_UNSAT)
    std::cout<<"\nUNSATISFIABLE\n\n";
  else
    std::cout<<"\nSATISFIABLE\n\n";
}
