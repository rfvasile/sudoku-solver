#include "../sudoku_parser.h"
#include "solver.h"
#include "core/Dimacs.h"
#include "../sudoku_encoder.h"
#include <memory>

std::mutex m;
std::condition_variable cv;
std::string ready;
std::string processed;
std::string encodingFile("encoding.txt");

std::ofstream outfile;
std::shared_ptr<Solver> solver;

void writeResults(int problemNo, std::shared_ptr<Solver> solver) {
  outfile.open("benchmarks-1-ext_encoding.txt", std::ios_base::app);

  outfile << problemNo << " ";
  outfile << solver->getDecisions()<< " ";
  outfile << solver->getConflicts()<< " ";
  outfile << solver->getPropagations()<< "\n";


  outfile.close();
}

void encodeSudoku(std::array<int, 81>& sudoku) {
  SudokuEncoder encoder(EXTENDED_ENCODING);
  encoder.encode(sudoku, encodingFile, EXTENDED_ENCODING);
}

int main(int argc, char *argv[]) {
  int numberOfProblems = 10000;
  int difficulty = 1;

  for(int i = 1; i <= numberOfProblems; ++i) {
    if(i % 500 == 0)
      std::cout<<"Chosen problem:"<<i<<" and dificulty:"<<difficulty<<"\n";
    std::array<int, 81> sudokuProblem = SudokuParser::getSpecificSudokuPuzzle(difficulty, i);
    encodeSudoku(sudokuProblem);

    solver = std::make_shared<Solver>(m, cv, ready, processed);

    solver->solve_problem(encodingFile, VSID, false);

    writeResults(i, solver);
  }
  
}
