#ifndef SUDOKU_DECODER_H
#define SUDOKU_DECODER_H

#include <array>
#include <cstdlib>

#include "satsolver/vec.h"
#include "satsolver/core/literal.h"

class SudokuDecoder {
 public:
  void decode(std::vector<Literal>& satSol, std::array<int, 81>& sudokuPuzzle);

  public:
  bool isValidLiteral(Literal lit);
  int getValidIndex(Literal lit);
  int getRowIndex(int var);
  int getColumnIndex(int var);
  int getValueOfIndex(int var);

  bool isLiteralOnRow(Literal l, int row);
  bool isLiteralOnColumn(Literal l, int col);
  bool isLiteralInRightSquare(Literal l, int row, int col);
  bool isValidLitForPrinting(Literal l);

  bool numberInRange(int number, int n, int m);
  void findCorrespondingSquare(int row, int col, int& x, int& y);
};

inline bool SudokuDecoder::numberInRange(int number, int n, int m) {
  return !((number < n) || (m < number));
}

/**
   Returns the corrensponding square in which row and col reside.

   @param row The row of the newly inserted number.
   @param col The column of the newly inserted number.
   @param x   The corresponding x coordinate in which the entry resides.
   @param y   The corresponding y coordinate in which the entry resides.
 */
inline void SudokuDecoder::findCorrespondingSquare(int row, int col, int& x, int& y) {
  if(numberInRange(row, 0, 2))
    x = 0;
  else if(numberInRange(row, 3, 5))
    x = 3;
  else if(numberInRange(row, 6, 8))
    x = 6;

  if(numberInRange(col, 0, 2))
    y = 0;
  else if(numberInRange(col, 3, 5))
    y = 3;
  else if(numberInRange(col, 6, 8))
    y = 6;
}

inline bool SudokuDecoder::isLiteralInRightSquare(Literal l, int row, int col) {
  if(!isValidLitForPrinting(l))
    return false;

  int origin_x, origin_y, lit_x, lit_y;
  findCorrespondingSquare((row - 1), (col - 1), origin_x, origin_y);

  int var = l.getVariable();
  int r = getRowIndex(abs(var));
  int c = getColumnIndex(abs(var));
  findCorrespondingSquare(r, c, lit_x, lit_y);
  
  if(origin_x == lit_x && origin_y == lit_y)
    return true;
  return false;
}

inline bool SudokuDecoder::isValidLitForPrinting(Literal l) {
  int var, digit, num_digits = 0;
  var = l.getVariable();
  while(var) {
    digit = var / 10;
    var = var / 10;
    num_digits += 1;
    if(digit == 0 && num_digits < 3)
      return false;
  }
  if(num_digits != 3)
    return false;
  return true;
}

inline bool SudokuDecoder::isLiteralOnColumn(Literal l, int col) {
  if(!isValidLitForPrinting(l))
    return false;

  int var = l.getVariable();
  if(abs(getColumnIndex(var)) == (col - 1))
    return true;
  else
    return false;
}

inline bool SudokuDecoder::isLiteralOnRow(Literal l, int row) {
  if(!isValidLitForPrinting(l))
    return false;

  int var = l.getVariable();
  if(abs(getRowIndex(var)) == (row - 1))
    return true;
  else
    return false;
}

inline int SudokuDecoder::getRowIndex(int var) {
  int ret = var / 100;
  if(ret > 0)
    ret -= 1;
  else
    ret += 1;
  return ret;
}

inline int SudokuDecoder::getColumnIndex(int var) {
  int ret = (var % 100) / 10;
  if(ret > 0)
    ret -= 1;
  else
    ret += 1;
  return ret;
}

inline int SudokuDecoder::getValueOfIndex(int var) {
  return var % 10;
}

inline int SudokuDecoder::getValidIndex(Literal lit) {
  int index;
  if(lit.getIndex() % 2 ==0)
    index = lit.var();
  else
    index = lit.var() * -1;
  return index;
}

inline bool SudokuDecoder::isValidLiteral(Literal lit) {
  int index;
  if(lit.getIndex() % 2 ==0)
    index = lit.var();
  else
    index = lit.var() * -1;
  if(index >= 111 && (index % 10) != 0 && ((index % 100) / 10) != 0)
    return true;
  else
    return false;
}

inline void SudokuDecoder::decode(std::vector<Literal>& satSol, std::array<int, 81>& sudokuPuzzle) {
  if(satSol.size() == 0) {
    std::cout<<"There is no solution for this puzzle\n";
  }

  int row, col, value, index;
  for(int l=0; l<satSol.size(); ++l) {
    if(isValidLiteral(satSol[l])) {
      index = getValidIndex(satSol[l]);
      row = getRowIndex(index);
      col = getColumnIndex(index);
      value = getValueOfIndex(index);
      
      sudokuPuzzle[col * 9 + row] = value;
    }
  }
}


#endif
