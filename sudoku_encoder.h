#ifndef SUDOKU_ENCODER_H
#define SUDOKU_ENCODER_H

#include <fstream>
#include <assert.h>
#include <array>

/*
  1.1 There is at least one number in each cell.
  1.2 There is at most one number in each cell.
  2.1 Each number appears at least once in each row.
  2.2 Each number appears at most once in each row.
  3.1 Each number appears at least once in each column.
  3.2 Each number appears at most once in each column.
  4.1 Each number appears at least once in each block.
  4.2 Each number appears at most once in each block.
  5.1 Preassigned numbers can be represented as a unit clause.
*/

enum Encoding {
  MINIMAL_ENCODING,
  EXTENDED_ENCODING,
};

class SudokuEncoder {
private:
  std::ofstream fileWriter;
  int sudoku[9][9];
  const int SQUARE_SZ;
  const int NO_CLAUSES;
  const int ROW_SZ;
  int placedVars;
  
public:
  SudokuEncoder(Encoding encoding);
  void encode(std::array<int, 81>& sudoku, std::string file_name, Encoding encoding);

private:
  static int computeInitialNoClauses(Encoding encoding);
  void calculatePlaced(std::array<int, 81>& sudoku);
  void rule_11();
  void rule_12();
  void rule_21();
  void rule_22();
  void rule_31();
  void rule_32();
  void rule_41();
  void rule_42();
  void rule_51(std::array<int, 81>& sudoku);
};
#endif
