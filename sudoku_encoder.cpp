#include "sudoku_encoder.h"
#include <iostream>

SudokuEncoder::SudokuEncoder(Encoding encoding): NO_CLAUSES(computeInitialNoClauses(encoding)), ROW_SZ(9), SQUARE_SZ(9), placedVars(0) {

}

int SudokuEncoder::computeInitialNoClauses(Encoding encoding) {
  if(encoding == EXTENDED_ENCODING)
    return 11259;
  else
    return 8100;  
}

void SudokuEncoder::rule_11() {
  //  fileWriter << "Encoding at least one number in each cell rule\n";
  
  for(int r = 1; r <= SQUARE_SZ; ++r) {
    for(int c = 1; c <= SQUARE_SZ; ++c) {
      for(int v = 1; v <= SQUARE_SZ; ++v) {
	fileWriter << r << c << v << " ";
      }
      fileWriter << "0\n";
    }
  }
}

void SudokuEncoder::rule_12() {
  //  fileWriter << "Encoding at most one number in each cell rule\n";
  
  assert(fileWriter.is_open());
  for(int r = 1; r <= SQUARE_SZ; ++r) {
    for(int c = 1; c <= SQUARE_SZ; ++c) {
      for(int v = 1; v <= SQUARE_SZ-1; ++v) {
	for(int l = v+1; l <= SQUARE_SZ; ++l) {
	  fileWriter << "-" << r << c << v << " ";
	  fileWriter << "-" << r << c << l << " 0\n";
	}
      }
    }
  }
}

void SudokuEncoder::rule_21() {
  //  fileWriter << "Encoding each number appears at least once in each row rule\n";

  for(int r = 1; r <= SQUARE_SZ; ++r) {
    for(int v = 1; v <= SQUARE_SZ; ++v) {
      for(int c = 1; c <= SQUARE_SZ; ++c) {
	fileWriter << r << c << v << " ";
      }
      fileWriter << "0\n";
    }
  }
}

void SudokuEncoder::rule_22() {
  //  fileWriter << "Encoding each number appears at most once in each row rule\n";
  for(int r = 1; r <= SQUARE_SZ; ++r) {
    for(int v = 1; v <= SQUARE_SZ; ++v) {
      for(int c = 1; c <= SQUARE_SZ-1; ++c) {
	for(int l = c+1; l <= SQUARE_SZ; ++l) {
	  fileWriter << "-" << r << c << v << " ";
	  fileWriter << "-" << r << l << v << " 0\n";
	}
      }
    }
  }
}

void SudokuEncoder::rule_31() {
  //  fileWriter << "Encoding each number appears at least once in each column rule\n";
  for(int c = 1; c <= SQUARE_SZ; ++c) {
    for(int v = 1; v <= SQUARE_SZ; ++v) {
      for(int r = 1; r <= SQUARE_SZ; ++r) {
	fileWriter << r << c << v << " ";
      }
      fileWriter << "0\n";
    }
  }
}

void SudokuEncoder::rule_32() {
  //  fileWriter << "Encoding each number appears at most once in each column rule\n";

  for(int c = 1; c <= SQUARE_SZ; ++c) {
    for(int v = 1; v <= SQUARE_SZ; ++v) {
      for(int r = 1; r <= SQUARE_SZ-1; ++r) {
	for(int l = r+1; l <= SQUARE_SZ; ++l) {
	  fileWriter << "-" << r << c << v << " ";
	  fileWriter << "-" << l << c << v << " 0\n";
	}
      }
    }
  }
}

void SudokuEncoder::rule_41() {
  //  fileWriter << "Encoding each number appears at least once in each block\n";
  for (int roff = 1; roff <= SQUARE_SZ; roff++) {
    for (int coff = 1; coff <= SQUARE_SZ; coff += 3) {
      for (int v = 1; v <= SQUARE_SZ; v += 3) {
	
	for (int r = 0; r < 3; r++) {
	  for (int c = 0; c < 3; c++) {
	    fileWriter << (coff + r) << (v + c) << roff << " ";
	  }
	}
	fileWriter<< "0\n";
      }
    }
  }
}

void SudokuEncoder::rule_42() {
  //  fileWriter << "Encoding each number appears at most once in each block\n";

  for(int k=1; k<=SQUARE_SZ; ++k)
    for(int r=0; r<=2; ++r)
      for(int s=0; s<=2; ++s)
	for(int i=1; i<=3; i++)
	  for(int j=1; j<=3; j++)
	    for(int t=i+1; t<=3; t++) {
	      for(int u=1; u<=3; u++) {
		fileWriter << "-" << (3*r + i) << (3*s + j) << k << " ";
		fileWriter << "-" << (3*r + t) << (3*s + u) << k << " ";
		fileWriter << "0\n";
	      }
	    }

}

void SudokuEncoder::rule_51(std::array<int, 81>& sudoku) {
  //  fileWriter << "Encoding numbers are represented as a unit clause\n";

  for(int row=0; row < SQUARE_SZ; ++row)
    for(int col=0; col < SQUARE_SZ; ++col)
      if(sudoku[col * ROW_SZ + row] != 0) {
	fileWriter<< (row+1) << (col+1) << sudoku[col * ROW_SZ + row] << " 0\n";
      }
}

void SudokuEncoder::calculatePlaced(std::array<int, 81>& sudoku) {
  for(int i=0; i < SQUARE_SZ; ++i)
    for(int j=0; j < SQUARE_SZ; ++j)
      if(sudoku[i * ROW_SZ + j] != 0)
	placedVars++;
}

void SudokuEncoder::encode(std::array<int, 81>& sudoku, std::string file_name, Encoding encoding) {
  fileWriter.open(file_name);

  calculatePlaced(sudoku);
  fileWriter << "p cnf 999 "<< NO_CLAUSES + placedVars << "\n";
  rule_11();
  if(encoding == EXTENDED_ENCODING) {
    rule_12();
    rule_21();
  }
  rule_22();
  if(encoding == EXTENDED_ENCODING)
    rule_31();
  rule_32();
  if(encoding == EXTENDED_ENCODING)
    rule_41();
  rule_42();
  rule_51(sudoku);
  
  fileWriter.close();
}
