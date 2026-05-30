#ifndef SUDOKU_PARSER_H
#define SUDOKU_PARSER_H

#include <array>
#include <fstream>
#include <iostream>
#include <stdlib.h>
#include <time.h>
#include <sstream>

class SudokuParser {
 public:
  std::array<int, 81> parsedProblem;
  int chosenProblem;

 public:
  static std::array<int, 81> getSudokuPuzzle(int difficulty);
  static std::array<int, 81> getSpecificSudokuPuzzle(int difficulty, int problem);

 private:
  std::string parseProblem();
};

inline bool openPuzzleFile(std::ifstream& in_file, int difficulty) {
  const std::string filename = std::to_string(difficulty) + ".txt";

  in_file.open("puzzles/" + filename);
  if(in_file.is_open())
    return true;

  in_file.clear();
  in_file.open("satsolver/puzzles/" + filename);
  return in_file.is_open();
}

inline std::array<int, 81> SudokuParser::getSpecificSudokuPuzzle(int difficulty, int problem) {
  // open file
  std::ifstream in_file;
  openPuzzleFile(in_file, difficulty);

  if(!in_file)
    std::cout<<"Unable to open puzzle file for difficulty "<<difficulty << "\n";

  // parse problem
  int chosenProblem;
  chosenProblem = problem;
  
  std::string line;
  while(chosenProblem > 0) {
    std::getline(in_file, line);
    chosenProblem--;
  }

  
  
  // generate solution
  std::array<int, 81> parsed_problem;
  int i = 0;
  for(char& c : line) {
    parsed_problem[i] = c - '0';
    i++;
  }

  
  return parsed_problem;
}

inline std::array<int, 81> SudokuParser::getSudokuPuzzle(int difficulty) {
  // open file
  std::ifstream in_file;
  openPuzzleFile(in_file, difficulty);

  if(!in_file)
    std::cout<<"Unable to open puzzle file for difficulty "<<difficulty << "\n";

  // parse problem
  int chosenProblem;
  srand(time(NULL));

  chosenProblem = rand() % 10000 + 1;

  std::cout<<"Chosen problem:"<<chosenProblem<<" and dificulty:"<<difficulty<<"\n";
  std::string line;
  while(chosenProblem > 0) {
    std::getline(in_file, line);
    chosenProblem--;
  }

  
  
  // generate solution
  std::array<int, 81> parsed_problem;
  int i = 0;
  for(char& c : line) {
    parsed_problem[i] = c - '0';
    i++;
  }

  
  return parsed_problem;
}

#endif
