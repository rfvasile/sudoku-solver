
#include <iostream>
#include "MainWindow.h"
#include "sudoku_encoder.h"
#include "sudoku_decoder.h"
#include "satsolver/solver.h"
#include "sudoku_parser.h"
#include <memory>
#include <thread>


MainWindow::MainWindow(const Glib::RefPtr<Gtk::Application>& app): frame("Sudoku"), hint("Get hint!"), solve("Solve"), newPuzzle("Generate New Puzzle"), encodingFile("encoding.txt"), sudoku{0},decisionHeuristic(DecisionHeuristic::VSID), currentDifficulty(1), red_background(Gtk::CssProvider::create()), white_background(Gtk::CssProvider::create()), dev_background(Gtk::CssProvider::create()), yellow_background(Gtk::CssProvider::create()), green_background(Gtk::CssProvider::create()), blue_background(Gtk::CssProvider::create()), numberOfTimeEntryIsRed{0}, currState(SudokuState::stateUnknown), waitUserInput("Continue") ,decoder(), m(), cv(), ready("no"), processed("no"), columnConflicts{0}, rowConflicts{0}, conflicts{0}, isRowConflictSource{false}, isColumnConflictSource{false}, isSquareConflictSource{false}, isInteractive(false),interactiveQueue(), verbGui(0), verbSolver(0), currentEncoding(EXTENDED_ENCODING), hintSudoku{0}, solver(std::make_shared<Solver>(this, m, cv, ready, processed, 0)), conflicting(false), allowHint(false)
 {
  init();
  build(app);
}

void MainWindow::init() {
  Glib::set_application_name("Sudoku third year project");

  waitUserInput.set_sensitive(false);
  
  red_background->load_from_data(".entry { background: #ff6347; }");
  white_background->load_from_data(".entry { background: white; }");
  yellow_background->load_from_data(".entry { background: #ff981a; }");
  green_background->load_from_data(".entry { background: #00ff7f; }");
  blue_background->load_from_data(".entry { background: #7ccae9; }");
  dev_background->load_from_data(".entry { background: #7ccae9; }");

  previousHintEntry.row = -1;
  previousHintEntry.column = -1;
  previousHintEntry.value = -1;
}
  
void MainWindow::build(const Glib::RefPtr<Gtk::Application>& app) {
  set_default_size(400, 1);
  set_title("Sudoku");
  set_border_width(12);
  set_position(Gtk::WIN_POS_CENTER);

  buildMenu(app);

  displayKeys = std::make_shared<Gtk::Entry>();
  vBox.pack_start(*displayKeys);
  displayKeys->set_sensitive(false);
  displayKeys->set_text("Welcome to my Sudoku Solver. I hope you'll like it!");
 
  add(vBox);
  vBox.pack_start(frame);
  
  frame.add(grid);
  
  grid.set_row_spacing(10);
  for(int row=0; row < ROW_SZ; ++row) {
    for(int col=0; col < ROW_SZ; ++col) {
      entryBox[col * ROW_SZ + row] = std::make_shared<Gtk::Entry>();
      if(row == 0)
	entryBox[col * ROW_SZ + row]->set_margin_top(5);
      
      if(col == 0)
	entryBox[col * ROW_SZ + row]->set_margin_left(10);
	
      if((col+1) % 3 == 0) {
	if(col < 8)
	  entryBox[col * ROW_SZ + row]->set_margin_right(35);
	else
	  entryBox[col * ROW_SZ + row]->set_margin_right(10);
      }
      if((row+1) % 3 == 0) {
	if(row < 8)
	  entryBox[col * ROW_SZ + row]->set_margin_bottom(20);
	else
	  entryBox[col * ROW_SZ + row]->set_margin_bottom(10);
      }


      // Allign test to the center of the entry
      entryBox[col * ROW_SZ + row]->set_alignment(0.5);

      entryBox[col * ROW_SZ + row]->set_size_request(35);

      entryBox[col * ROW_SZ + row]->set_max_length(1);
      entryBox[col * ROW_SZ + row]->set_max_width_chars(2);
      entryBox[col * ROW_SZ + row]->set_width_chars(1);
      
      grid.attach(*(entryBox[col * ROW_SZ + row]), col, row, 1, 1);
    }
  }
  
  waitUserInput.signal_clicked().connect(sigc::mem_fun(*this, &MainWindow::promptForUserInput));
  vBox.pack_start(waitUserInput);

  for(int i=0; i < 81; i++) {
    entryBox[i]->signal_changed().connect(sigc::bind<std::shared_ptr<Gtk::Entry>>(sigc::mem_fun(*this, &MainWindow::updateState), entryBox[i]));
  }
  
  solve.signal_clicked().connect(sigc::mem_fun(*this, &MainWindow::solveSudoku));
  vBox.pack_start(solve);

  newPuzzle.signal_clicked().connect(sigc::mem_fun(*this, &MainWindow::generateSudoku));
  vBox.pack_start(newPuzzle);


  this->add_events( Gdk::KEY_PRESS_MASK ); 
  this->signal_key_press_event().connect(sigc::mem_fun(*this, &MainWindow::on_key_press), false);

  show_all_children();
}

bool MainWindow::thereAreOtherRowConflictsAt(const int& row, const int& col) {
  int numberOfConflicts = 0;
  for(int c = 0; c < ROW_SZ; ++c)
    if((entryBox[c * ROW_SZ + row]->get_text() == std::to_string(sudoku[col * ROW_SZ + row])) && !(entryBox[c * ROW_SZ + row]->get_text().empty()))
      numberOfConflicts += 1;

  
  if(numberOfConflicts >= 2)
    return true;
  else
    return false;
}

bool MainWindow::on_key_press (GdkEventKey *event) {
  if(event->state & GDK_SHIFT_MASK) {
    std::string modifier("Shift + ");
    Glib::ustring message = modifier + gdk_keyval_name(event->keyval);
    message += ": Invalid keybind. Check help->keybinds for help.";
    displayKeys->set_text(message);
  }
  if(event->state & GDK_CONTROL_MASK) {
    std::string modifier("Control + ");
    std::string letter(gdk_keyval_name(event->keyval));
    std::string message(modifier + letter);
    if (letter == "h")
      if(allowHint)
	message = message + ": attempted to provide a hint!";
      else
	message = message + ": you must activate hint mode first!";
    else if(letter == "1" || letter == "2" || letter == "3" || letter == "4" || letter == "5")
      message = message + ": changed to difficulty level " + letter;
    else if(letter == "n")
      message = message + ": generating a new board!";
    else if(letter == "i")
      message = message + ": deactivated interactive mode!";
    else if(letter == "j")
      message += ": printed relevant row variables!";
    else if(letter == "k")
      message += ": printed relevant column variables!";
    else if(letter == "l")
      message += ": printed relevant square variables!";
    else if(letter == "d")
      message += ": changed decision heuristic!";
    else if(letter == "c")
      message += ": using a color (for debugging)";
    else if(letter == "e") {
      if(currentEncoding == MINIMAL_ENCODING)
	message += ": switched to extended encoding";
      else
	message += ": switched to minimal encoding";
    }
    else if(letter == "v") {
      if(verbSolver == 0)
	message += ": verbosity is turned on";
      else
	message += ": verbosity is turned off";
    }
    else
      message += ": Check help->keybinds for help.";

    displayKeys->set_text(message);
  }

  return false;
}


void MainWindow::removeRowConflictSourcePoints(const int& row, const int& col) {
  for(int c = 0; c < ROW_SZ; ++c)
    if((entryBox[c * ROW_SZ + row]->get_text() == std::to_string(sudoku[col * ROW_SZ + row])) && !(entryBox[c * ROW_SZ + row]->get_text().empty())) {
      isRowConflictSource[c * ROW_SZ + row] = false;
      isRowConflictSource[col * ROW_SZ + row] = false;
      return;
    }
}

void MainWindow::decrementRowConflict(int row, int col) {
  for(int c = 0; c < ROW_SZ; ++c)
    if(conflicts[c * ROW_SZ + row] > 0)
      conflicts[c * ROW_SZ + row] -= 1;

  if(!thereAreOtherRowConflictsAt(row, col))
    removeRowConflictSourcePoints(row, col);
  else
    isRowConflictSource[col * ROW_SZ + row] = false;
}

bool MainWindow::thereAreOtherColumnConflictsAt(int row, int col) {
  int numberOfConflicts = 0;
  for(int r = 0; r < ROW_SZ; ++r)
    if((entryBox[col * ROW_SZ + r]->get_text() == std::to_string(sudoku[col * ROW_SZ + row])) && !(entryBox[col * ROW_SZ + r]->get_text().empty()))
      numberOfConflicts += 1;

  
  if(numberOfConflicts >= 2)
    return true;
  else
    return false;
}

void MainWindow::removeColumnConflictSourcePoints(const int& row, const int& col) {
  for(int r = 0; r < ROW_SZ; ++r)
    if((entryBox[col * ROW_SZ + r]->get_text() == std::to_string(sudoku[col * ROW_SZ + row])) && !(entryBox[col * ROW_SZ + r]->get_text().empty())) {
      isColumnConflictSource[col * ROW_SZ + r] = false;
      isColumnConflictSource[col * ROW_SZ + row] = false;
      return;
    }
}

void MainWindow::decrementColumnConflict(int row, int col) {
  for(int r = 0; r < ROW_SZ; ++r)
    if(conflicts[col * ROW_SZ + r] > 0)
      conflicts[col * ROW_SZ + r] -= 1; 
  
  if(!thereAreOtherColumnConflictsAt(row, col))
    removeColumnConflictSourcePoints(row, col);
  else
    isColumnConflictSource[col * ROW_SZ + row] = false;

  
}

bool MainWindow::thereAreOtherSquareConflictsAt(int row, int col, int squareRow, int squareCol) {
  int numberOfConflicts = 0;
  for(int r=squareRow; r < (squareRow + 3); ++r)
    for(int c=squareCol; c < (squareCol + 3); ++c)
      if((entryBox[c * ROW_SZ + r]->get_text() == std::to_string(sudoku[col * ROW_SZ + row])) && !(entryBox[c * ROW_SZ + r]->get_text().empty()))
	numberOfConflicts += 1;

  if(numberOfConflicts >= 2)
    return true;
  else
    return false;
}

void MainWindow::removeSquareConflictSourcePoints(int row, int col, int squareRow, int squareCol) {
  for(int r=squareRow; r < (squareRow + 3); ++r)
    for(int c=squareCol; c < (squareCol + 3); ++c)
      if((entryBox[c * ROW_SZ + r]->get_text() == std::to_string(sudoku[col * ROW_SZ + row])) && !(entryBox[c * ROW_SZ + r]->get_text().empty())) {
	isSquareConflictSource[c * ROW_SZ + r] = false;
	isSquareConflictSource[col * ROW_SZ + row] = false;
	return;
      }
}

void MainWindow::decrementSquareConflict(int row, int col) {
  int squareRow, squareCol;
  findCorrespondingSquare(row, col, squareRow, squareCol);

  for(int r=squareRow; r < (squareRow + 3); ++r)
    for(int c=squareCol; c < (squareCol + 3); ++c)
      if(conflicts[c * ROW_SZ + r] > 0)
	conflicts[c * ROW_SZ + r] -= 1;

  if(!thereAreOtherSquareConflictsAt(row, col, squareRow, squareCol))
    removeSquareConflictSourcePoints(row, col, squareRow, squareCol);
  else
    isSquareConflictSource[col * ROW_SZ + row] = false;
}



bool MainWindow::isLastRowConflict(int row) {
  int isLastConflict = false;
  for(int c = 0; c < ROW_SZ-1; ++c)
    for(int c2 = c+1; c2 < ROW_SZ; ++c2)
      if((entryBox[c * ROW_SZ + row]->get_text() == entryBox[c2 * ROW_SZ + row]->get_text()) &&
	 !(entryBox[c * ROW_SZ + row]->get_text().empty())) {
	if(isLastConflict)
	  return false;
	isLastConflict = true;
      }
  return true;
}

bool MainWindow::isValidColumnIndex(int col, int& c) {
    if(c == col) {
      c++;
      if(c == ROW_SZ)
	return false;
    }
    return true;
}

bool MainWindow::isValidRowIndex(int row, int& r) {
  if(r == row) {
      r++;
      if(r == ROW_SZ)
	return false;
    }
    return true;
}

bool MainWindow::isSourceOfRowConflict(int row, int col, int c) {
  if(entryBox[col * ROW_SZ + row]->get_text() == entryBox[c * ROW_SZ + row]->get_text() &&
     !(entryBox[c * ROW_SZ + row]->get_text().empty()))
    return true;
  else
    return false;
}


bool MainWindow::rowWiseCheckForEntryAt(int row, int col) {
  for(int c=0; c < ROW_SZ; ++c)
    if(isValidColumnIndex(col, c)) {
      if(isSourceOfRowConflict(row, col, c)) {
	isRowConflictSource[col * ROW_SZ + row] = true;
	isRowConflictSource[c * ROW_SZ + row] = true;
	return true;
      }
    }
  return false;
  
}

bool MainWindow::isSourceOfColumnConflict(int row, int col, int r) {
  if(entryBox[col * ROW_SZ + row]->get_text() == entryBox[col * ROW_SZ + r]->get_text() &&
     !(entryBox[col * ROW_SZ + r]->get_text().empty()))
    return true;
  else
    return false;
}

bool MainWindow::columnWiseCheckForEntryAt(int row, int col) {
  for(int r=0; r < ROW_SZ; ++r) {
    if(isValidRowIndex(row, r)) 
      if(isSourceOfColumnConflict(row, col, r)) {
	isColumnConflictSource[col * ROW_SZ + row] = true;
	isColumnConflictSource[col * ROW_SZ + r] = true;
	return true;
      }
  }
  return false;
}

void MainWindow::makeRedSquareStartingAt(int i, int j) {
  for(int m = 0; m < 3; m++)
    for(int n = 0; n < 3; n++) {
      auto style_context = entryBox[(n + j) * ROW_SZ + (i + m)]->get_style_context();
      style_context->add_provider(red_background, GTK_STYLE_PROVIDER_PRIORITY_USER);
    }
}

bool MainWindow::checkSquareStartingAt(int i, int j) {
  for(int m = 0; m < 3; m++)
    for(int n = 0; n < 3; n++)
      for(int o = m + 1; o < 3; o++)
	for(int p = 0; p < 3; p++)
	  if((entryBox[(j + m) * ROW_SZ + (i + n)]->get_text() ==
	      entryBox[(j + o) * ROW_SZ + (i + p)]->get_text()) &&
	     !(entryBox[(j + m) * ROW_SZ + (i + n)]->get_text().empty())) {
	    makeRedSquareStartingAt(i, j);

	    return true;
	  }
  return false;
}

bool MainWindow::numberInRange(int number, int n, int m) {
  return !((number < n) || (m < number));
}

/**
   Returns the corrensponding square in which row and col reside.

   @param row The row of the newly inserted number.
   @param col The column of the newly inserted number.
   @param x   The corresponding x coordinate in which the entry resides.
   @param y   The corresponding y coordinate in which the entry resides.
 */
void MainWindow::findCorrespondingSquare(int row, int col, int& x, int& y) {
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

bool MainWindow::isSourceOfSquareConflict(int row, int col, int r, int c) {
  if(entryBox[col * ROW_SZ + row]->get_text() == entryBox[c * ROW_SZ + r]->get_text() &&
     !(entryBox[c * ROW_SZ + r]->get_text().empty()))
    return true;
  else
    return false;
}

bool MainWindow::squareWiseCheckForEntryAt(int row, int col) {
  int squareRow, squareCol;
  findCorrespondingSquare(row, col, squareRow, squareCol);

  for(int r=squareRow; r < (squareRow + 3); ++r) {
    for(int c=squareCol; c < (squareCol + 3); ++c) {
      if(r != row || c != col)
	if(isSourceOfSquareConflict(row, col, r, c)) {
	  isSquareConflictSource[col * ROW_SZ + row] = true;
	  isSquareConflictSource[c * ROW_SZ + r] = true;
	  return true;
	}
    }
  }
  return false;
}

void MainWindow::makeSquareRed(int row, int col) {
  int squareRow, squareCol;
  findCorrespondingSquare(row, col, squareRow, squareCol);

  for(int r=squareRow; r < (squareRow + 3); ++r) {
    for(int c=squareCol; c < (squareCol + 3); ++c) {
      auto style_context = entryBox[c * ROW_SZ + r]->get_style_context();
      style_context->add_provider(red_background, GTK_STYLE_PROVIDER_PRIORITY_USER);

      conflicts[c * ROW_SZ + r] += 1;
    }
  }
}

void MainWindow::findRowAndColumnForEntry(std::shared_ptr<Gtk::Entry>& entry, int& row, int& col) {
  for(int i=0; i < ROW_SZ; ++i)
    for(int j=0; j < ROW_SZ; ++j)
      if(entry == entryBox[i * ROW_SZ + j]) {
	row = j;
	col = i;
      }
}

void MainWindow::makeColumnRed(int row, int col) {
    for(int m=0; m < 9; m++) {
      auto style_context = entryBox[col * ROW_SZ + m]->get_style_context();
      style_context->add_provider(red_background, GTK_STYLE_PROVIDER_PRIORITY_USER);

      conflicts[col * ROW_SZ + m] += 1;
    }
}

void MainWindow::makeRowRed(int row, int col) {
  for(int m=0; m < 9; m++) {
    auto style_context = entryBox[m * ROW_SZ + row]->get_style_context();
    style_context->add_provider(red_background, GTK_STYLE_PROVIDER_PRIORITY_USER);

    conflicts[m * ROW_SZ + row] += 1;
  }
}

void MainWindow::checkForMistakes(std::shared_ptr<Gtk::Entry>& entry) {
  int row = 0;
  int col = 0;
  findRowAndColumnForEntry(entry, row, col);

  if(!isRowConflictSource[col * ROW_SZ + row])
    if(rowWiseCheckForEntryAt(row, col)) {
      makeRowRed(row, col);
    }

  if(!isColumnConflictSource[col * ROW_SZ + row])
    if(columnWiseCheckForEntryAt(row, col)) {
      makeColumnRed(row, col);
    }
  
  if(!isSquareConflictSource[col * ROW_SZ + row])
    if(squareWiseCheckForEntryAt(row, col)) {
      makeSquareRed(row, col);
    }

  if(verbGui > 0) {
    printSquareConflictSourcePoints();
    printSudoku();
  }

  //  printColumnConflictSourcePoints();
  //  printRowConflictSourcePoints();

  //  printConflicts();
  //if(squareWiseMistake(row, col)) {
  //    currState = SudokuState::stateFail;
  //  }
 
    
}

void MainWindow::filterInput(std::shared_ptr<Gtk::Entry>& entry) {
  Glib::ustring orig = entry->get_text();
  Glib::ustring stripped;
  
  Glib::ustring::iterator cur;
  cur = orig.begin();
  if (cur != orig.end())
    if ((*cur >= '1' && *cur <= '9'))
      stripped += *cur;

  if (orig.compare(stripped) != 0)
    entry->set_text(stripped);
}

void MainWindow::updateState(std::shared_ptr<Gtk::Entry>& entry) {
  filterInput(entry);
  if(entry->get_text() != "0")
    if(entry->get_text() != "")
      checkForMistakes(entry);
    else
      clearMistakes(entry);
  
  updatePartialSolution(entry);
}


void MainWindow::makeRowWhite(int row, int col) {
  for(int m=0; m < 9; m++) {
    if(conflicts[m * ROW_SZ + row] == 0){
      auto style_context = entryBox[m * ROW_SZ + row]->get_style_context();
      style_context->add_provider(white_background, GTK_STYLE_PROVIDER_PRIORITY_USER);
    }
  }
}

void MainWindow::makeColumnWhite(int row, int col) {
  for(int r=0; r < 9; r++) {
    if(conflicts[col * ROW_SZ + r] == 0) {
      auto style_context = entryBox[col * ROW_SZ + r]->get_style_context();
      style_context->add_provider(white_background, GTK_STYLE_PROVIDER_PRIORITY_USER);
    }
  }
}

void MainWindow::makeSquareWhite(int row, int col) {
  int squareRow, squareCol;
  findCorrespondingSquare(row, col, squareRow, squareCol);

  for(int r=squareRow; r < (squareRow + 3); ++r)
    for(int c=squareCol; c < (squareCol + 3); ++c)
      if(conflicts[c * ROW_SZ + r] == 0) {
	auto style_context = entryBox[c * ROW_SZ + r]->get_style_context();
	style_context->add_provider(white_background, GTK_STYLE_PROVIDER_PRIORITY_USER);
      }
}


void MainWindow::printConflicts() {
  std::cout<<"Conflicts are:\n";
  for(int row = 0; row < ROW_SZ; row++) {
    for(int col = 0; col < ROW_SZ; col++)
      std::cout<<conflicts[col * ROW_SZ + row]<<" ";
    std::cout<<"\n";
  }
}

void MainWindow::printColumnConflictSourcePoints() {
  std::cout<<"Column conflict Source points are:\n";
  for(int row=0; row < ROW_SZ; ++row) {
    for(int col=0; col < ROW_SZ; ++col)
      if(isColumnConflictSource[col * ROW_SZ + row])
	std::cout<<1<<" ";
      else
	std::cout<<0<<" ";
    std::cout<<"\n";
  }
}

void MainWindow::printRowConflictSourcePoints() {
  std::cout<<"Row conflict Source points are:\n";
  for(int row=0; row < ROW_SZ; ++row) {
    for(int col=0; col < ROW_SZ; ++col)
      if(isRowConflictSource[col * ROW_SZ + row])
	std::cout<<1<<" ";
      else
	std::cout<<0<<" ";
    std::cout<<"\n";
  }
}

void MainWindow::printSquareConflictSourcePoints() {
  std::cout<<"Square conflict Source points are:\n";
  for(int row=0; row < ROW_SZ; ++row) {
    for(int col=0; col < ROW_SZ; ++col)
      if(isSquareConflictSource[col * ROW_SZ + row])
	std::cout<<1<<" ";
      else
	std::cout<<0<<" ";
    std::cout<<"\n";
  }
}

void MainWindow::decrementAppearanceNumber(int row, int col) {
  
  if(isRowConflictSource[col * ROW_SZ + row])
    decrementRowConflict(row, col);

  if(verbGui > 0) {
    printRowConflictSourcePoints();
    printColumnConflictSourcePoints();
  }

  if(isColumnConflictSource[col * ROW_SZ + row])
    decrementColumnConflict(row, col);

  if(isSquareConflictSource[col * ROW_SZ + row])
    decrementSquareConflict(row, col);
  
}

void MainWindow::printSudoku() {
  std::cout<<"Current (not updated with last entry) sudoku puzzle is:\n";
 for(int row=0; row < 9; row++) {
    for(int col=0; col < 9; col++)
      std::cout<<sudoku[col * ROW_SZ + row]<<" ";
    std::cout<<"\n";
  }
}

void MainWindow::printNumberOfTimeEntryIsRead() {
  for(int i=0; i < 9; i++) {
    for(int j=0; j < 9; j++)
      std::cout<<numberOfTimeEntryIsRed[j * ROW_SZ + i]<<" ";
    std::cout<<"\n";
  }
}

void MainWindow::clearMistakes(std::shared_ptr<Gtk::Entry>& data) {
  int row, col;
  findRowAndColumnForEntry(data, row, col);

  if(verbGui > 0) {
    std::cout<<"Being used sudoku is\n";
    printSudoku();
  }

  decrementAppearanceNumber(row, col);

  makeRowWhite(row, col);
  makeColumnWhite(row, col);
  makeSquareWhite(row, col);
}

void MainWindow::findFocusedEntry(int& col, int& row) {
  for(int r=0; r < 9; r++)
    for(int c=0; c < 9; c++)
      if(entryBox[c * ROW_SZ + r]->has_focus()) {
	col = c;
	row = r;
	return;
      }
}


void MainWindow::getHint() {
  int row = -1;
  int col = -1;

  if(!allowHint) {
    std::cout<<"Please active hint mode from the Solver submenu first!\n";
    return;
  }
  
  if(hintSudoku[0] != 0) {
    findFocusedEntry(col, row);
    if((col != -1) && entryBox[col * ROW_SZ + row]->get_text() != "") {
      row = -1;
      col = -1;
    }
    
    if(row != -1 && col != -1) {
      if(currState == SudokuState::stateFail) {
	std::cout<<"There is no solution to the given puzzle\n";
      }
      else {
	entryBox[col * ROW_SZ + row]->set_text(std::to_string(hintSudoku[col * ROW_SZ + row]));

	auto style_context = entryBox[col * ROW_SZ + row]->get_style_context();
	style_context->add_provider(blue_background, GTK_STYLE_PROVIDER_PRIORITY_USER);

	if(previousHintEntry.row != -1) {
	  int r = previousHintEntry.row;
	  int c = previousHintEntry.column;
	  auto style_context = entryBox[c * ROW_SZ + r]->get_style_context();
	  style_context->add_provider(white_background, GTK_STYLE_PROVIDER_PRIORITY_USER);
	}
	previousHintEntry.row = row;
	previousHintEntry.column = col;
      }
    }
    else {
      std::cout<<"Sorry no valid entry is being focused\n";
    }
  }
  else {
    std::cout<<"No valid sudoku puzzle displayed or hint mode is off.\n";
  }
}

void MainWindow::on_action_file_exit() {
  this->unset_application();
}

void MainWindow::on_action_file_switch_decision_heuristic() {
  if(!isInteractive) {
    if(decisionHeuristic == DecisionHeuristic::VSID) {
      decisionHeuristic = DecisionHeuristic::DLIS;
      std::cout<<"Switched to the decision heuristic DLIS!\n";
      std::cout<<"Important note: it might take a few seconds to find solutions using this heuristic!\n";
    }
    else {
      decisionHeuristic = DecisionHeuristic::VSID;
      std::cout<<"Switched to the decision heuristic VSIDS!\n";
    }
  }
  else {
    std::cout<<"Sorry you can't change decision heuristic while in interactive mode!\n";
  }
}

void MainWindow::on_action_file_switch_interactive_mode() {
  if(!isInteractive) {
    isInteractive = true;
    previousProcessedEntry.row = -1;
    previousProcessedEntry.column = -1;
    previousProcessedEntry.value = -1;
    if(previousHintEntry.row != -1) {
      int r = previousHintEntry.row;
      int c = previousHintEntry.column;
      auto style_context = entryBox[c * ROW_SZ + r]->get_style_context();
      style_context->add_provider(white_background, GTK_STYLE_PROVIDER_PRIORITY_USER);
    }
    
    waitUserInput.set_sensitive(true);
    std::cout<<"Interactive mode is now on!\n";
    computeInteractiveSolution();
  }
  else {
    isInteractive = false;
    waitUserInput.set_sensitive(false);
    solver->setInteractive(false);
    turnEntryToColor(previousProcessedEntry, white_background);
    {
      std::lock_guard<std::mutex> lk(m);
      ready = "yes";
    }
    cv.notify_one();
    
    worker.join();

    std::cout<<"Interactive mode is now off!\n";
  }
}


void MainWindow::on_action_file_new() {
  for(int i=0; i<9; ++i)
    for(int j=0; j<9; ++j) {
      entryBox[i * ROW_SZ + j]->set_text("");
      entryBox[i * ROW_SZ + j]->set_sensitive(true);
      auto style_context = entryBox[i * ROW_SZ + j]->get_style_context();
      style_context->add_provider(white_background, GTK_STYLE_PROVIDER_PRIORITY_USER);
    }
}

void MainWindow::updateHintSolution() {
  encodeSudoku();
  solver = std::make_shared<Solver>(this, m, cv, ready, processed, 0);
  satSolution = solver->solve_problem(encodingFile, decisionHeuristic, isInteractive);
  decoder.decode(satSolution, hintSudoku);
}

void MainWindow::resetConflicts() {
  for(int i=0; i < ROW_SZ * ROW_SZ; ++i) {
    if(conflicts[i] > 0) {
      conflicts[i] = 0;
      auto style_context = entryBox[i]->get_style_context();
      style_context->add_provider(white_background, GTK_STYLE_PROVIDER_PRIORITY_USER);
      
      isRowConflictSource[i] = 0;
      isColumnConflictSource[i] = 0;
      isSquareConflictSource[i] = 0;
    }
  } 
}

void MainWindow::generateSudoku() {
  if(!isInteractive) {
    resetConflicts();
    clearPuzzle();
    sudoku = SudokuParser::getSudokuPuzzle(currentDifficulty);
    displayPuzzle();
    if(allowHint)
      updateHintSolution();

    displayKeys->set_text("Generated a new puzzle");

    if(verbGui > 0)
      printSudoku();
  }
  else {
    std::cout<<"You can't do that while in interactive mode!\n";
    std::cout<<"First click the Solve button to stop interactive mode!\n";
  }
}

void MainWindow::buildMenu(const Glib::RefPtr<Gtk::Application>& app) {
  simpleActionGroup = Gio::SimpleActionGroup::create();

  simpleActionGroup->add_action("new", sigc::mem_fun(*this, &MainWindow::on_action_file_new));
  simpleActionGroup->add_action("exit", sigc::mem_fun(*this, &MainWindow::on_action_file_exit));
  simpleActionGroup->add_action("switchDecisionHeuristic", sigc::mem_fun(*this, &MainWindow::on_action_file_switch_decision_heuristic));

  // Difficulty menu
  simpleActionGroup->add_action("switchDifficultyToVeryEasy", sigc::mem_fun(*this, &MainWindow::on_action_difficulty_switch_to_very_easy));
  simpleActionGroup->add_action("switchDifficultyToEasy", sigc::mem_fun(*this, &MainWindow::on_action_difficulty_switch_to_easy));
  simpleActionGroup->add_action("switchDifficultyToMedium", sigc::mem_fun(*this, &MainWindow::on_action_difficulty_switch_to_medium));
  simpleActionGroup->add_action("switchDifficultyToHard", sigc::mem_fun(*this, &MainWindow::on_action_difficulty_switch_to_hard));
  simpleActionGroup->add_action("switchDifficultyToEvil", sigc::mem_fun(*this, &MainWindow::on_action_difficulty_switch_to_evil));

  // Solver menu
  simpleActionGroup->add_action("activateHint", sigc::mem_fun(*this, &MainWindow::activateHint));
  simpleActionGroup->add_action("getHint", sigc::mem_fun(*this, &MainWindow::getHint));

  // Set encoding
  simpleActionGroup->add_action("switchEncoding", sigc::mem_fun(*this, &MainWindow::on_action_switch_encoding));
  //  simpleActionGroup->add_action("computeInteractiveSolution", sigc::mem_fun(*this, &MainWindow::computeInteractiveSolution));
  simpleActionGroup->add_action("switchInteractiveMode", sigc::mem_fun(*this, &MainWindow::on_action_file_switch_interactive_mode));

  // Deverloper menu
  simpleActionGroup->add_action("useColor", sigc::mem_fun(*this, &MainWindow::on_action_file_use_color));
  simpleActionGroup->add_action("verbosity", sigc::mem_fun(*this, &MainWindow::on_action_file_verbosity));
  simpleActionGroup->add_action("printRelevantColumnVariables", sigc::mem_fun(*this, &MainWindow::on_action_file_print_relevant_column_vars));
  simpleActionGroup->add_action("printRelevantRowVariables", sigc::mem_fun(*this, &MainWindow::on_action_file_print_relevant_row_vars));
  simpleActionGroup->add_action("printRelevantSquareVariables", sigc::mem_fun(*this, &MainWindow::on_action_file_print_relevant_square_vars));

  // Help menu
  simpleActionGroup->add_action("helpHint", sigc::mem_fun(*this, &MainWindow::on_action_file_help_hint));
  simpleActionGroup->add_action("helpInteractive", sigc::mem_fun(*this, &MainWindow::on_action_file_help_interactive));
  simpleActionGroup->add_action("helpAbout", sigc::mem_fun(*this, &MainWindow::on_action_file_help_about));
  simpleActionGroup->add_action("helpKeybinds", sigc::mem_fun(*this, &MainWindow::on_action_file_help_keybinds));
  
  insert_action_group("sudoku", simpleActionGroup);

  Glib::RefPtr<Gtk::Builder> m_refBuilder = Gtk::Builder::create();
  app->set_accel_for_action("sudoku.new", "<control>n");
  app->set_accel_for_action("sudoku.exit", "<control>Q");


  // Difficulty menu
  app->set_accel_for_action("sudoku.switchDifficultyToVeryEasy", "<control>1");
  app->set_accel_for_action("sudoku.switchDifficultyToEasy", "<control>2");
  app->set_accel_for_action("sudoku.switchDifficultyToMedium", "<control>3");
  app->set_accel_for_action("sudoku.switchDifficultyToHard", "<control>4");
  app->set_accel_for_action("sudoku.switchDifficultyToEvil", "<control>5");

  // Solver menu
  app->set_accel_for_action("sudoku.getHint", "<control>h");
  app->set_accel_for_action("sudoku.switchInteractiveMode", "<control>i");
  app->set_accel_for_action("sudoku.switchDecisionHeuristic", "<control>D");
  app->set_accel_for_action("sudoku.switchEncoding", "<control>e");

  // Developer menu
  app->set_accel_for_action("sudoku.useColor", "<control>c");
  app->set_accel_for_action("sudoku.printRelevantRowVariables", "<control>j");
  app->set_accel_for_action("sudoku.printRelevantColumnVariables", "<control>k");
  app->set_accel_for_action("sudoku.printRelevantSquareVariables", "<control>l");
  app->set_accel_for_action("sudoku.verbosity", "<control>v");
  
  builder = Gtk::Builder::create();
  Glib::ustring ui_info =
    "<interface>"
    "  <menu id='menu-sudoku'>"
    "    <submenu>"
    "      <attribute name='label' translatable='yes'>_File</attribute>"
    "      <section>"
    "        <item>"
    "          <attribute name='label' translatable='yes'>_New</attribute>"
    "          <attribute name='action'>sudoku.new</attribute>"
    "          <attribute name='accel'>&lt;Primary&gt;n</attribute>"
    "        </item>"
    "        <item>"
    "          <attribute name='label' translatable='yes'>_Exit</attribute>"
    "          <attribute name='action'>sudoku.exit</attribute>"
    "          <attribute name='accel'>&lt;control&gt;Q</attribute>"
    "        </item>"
    "      </section>"
    "    </submenu>"
    "    <submenu>"
    "      <attribute name='label' translatable='yes'>_Difficulty</attribute>"
    "      <item>"
    "        <attribute name='label' translatable='yes'>_Very Easy</attribute>"
    "        <attribute name='action'>sudoku.switchDifficultyToVeryEasy</attribute>"
    "        <attribute name='accel'>&lt;control&gt;1</attribute>"
    "      </item>"
    "      <item>"
    "        <attribute name='label' translatable='yes'>_Easy</attribute>"
    "        <attribute name='action'>sudoku.switchDifficultyToEasy</attribute>"
    "        <attribute name='accel'>&lt;control&gt;2</attribute>"
    "      </item>"
    "      <item>"
    "        <attribute name='label' translatable='yes'>_Medium</attribute>"
    "        <attribute name='action'>sudoku.switchDifficultyToMedium</attribute>"
    "        <attribute name='accel'>&lt;control&gt;3</attribute>"
    "      </item>"
    "      <item>"
    "        <attribute name='label' translatable='yes'>_Hard</attribute>"
    "        <attribute name='action'>sudoku.switchDifficultyToHard</attribute>"
    "        <attribute name='accel'>&lt;control&gt;4</attribute>"
    "      </item>"
    "      <item>"
    "        <attribute name='label' translatable='yes'>_Very Hard</attribute>"
    "        <attribute name='action'>sudoku.switchDifficultyToEvil</attribute>"
    "        <attribute name='accel'>&lt;control&gt;5</attribute>"
    "      </item>"
    "    </submenu>"
    "    <submenu>"
    "      <attribute name='label' translatable='yes'>_Solver</attribute>"
    "      <item>"
    "        <attribute name='label' translatable='yes'>_Ask for hints!</attribute>"
    "        <attribute name='action'>sudoku.activateHint</attribute>"
    "        <attribute name='accel'>&lt;control&gt;h</attribute>"
    "      </item>"
    "      <attribute name='label' translatable='yes'>_Solver</attribute>"
    "      <item>"
    "        <attribute name='label' translatable='yes'>_Turn on/off interactive mode</attribute>"
    "        <attribute name='action'>sudoku.switchInteractiveMode</attribute>"
    "        <attribute name='accel'>&lt;control&gt;I</attribute>"
    "      </item>"
    "      <item>"
    "        <attribute name='label' translatable='yes'>_Switch decision heuristic</attribute>"
    "        <attribute name='action'>sudoku.switchDecisionHeuristic</attribute>"
    "        <attribute name='accel'>&lt;control&gt;D</attribute>"
    "      </item>"
    "      <item>"
    "        <attribute name='label' translatable='yes'>_Switch Encoding</attribute>"
    "        <attribute name='action'>sudoku.switchEncoding</attribute>"
    "      </item>"
    "    </submenu>"
    "    <submenu>"
    "      <attribute name='label' translatable='yes'>_Developer</attribute>"
    "      <item>"
    "        <attribute name='label' translatable='yes'>_Use color</attribute>"
    "        <attribute name='action'>sudoku.useColor</attribute>"
    "        <attribute name='accel'>&lt;control&gt;c</attribute>"
    "      </item>"
    "      <item>"
    "        <attribute name='label' translatable='yes'>_Turn verbosity on/off</attribute>"
    "        <attribute name='action'>sudoku.verbosity</attribute>"
    "      </item>"
    "      <section>"
    "      <item>"
    "        <attribute name='label' translatable='yes'>_Print relevant column variables</attribute>"
    "        <attribute name='action'>sudoku.printRelevantColumnVariables</attribute>"
    "      </item>"
    "      <item>"
    "        <attribute name='label' translatable='yes'>_Print relevant row variables</attribute>"
    "        <attribute name='action'>sudoku.printRelevantRowVariables</attribute>"
    "      </item>"
    "      <item>"
    "        <attribute name='label' translatable='yes'>_Print relevant square variables</attribute>"
    "        <attribute name='action'>sudoku.printRelevantSquareVariables</attribute>"
    "      </item>"
    "      </section>"
    "    </submenu>"
    "    <submenu>"
    "      <attribute name='label' translatable='yes'>_Help</attribute>"
    "      <section>"
    "      <item>"
    "        <attribute name='label' translatable='yes'>_Hint mode</attribute>"
    "        <attribute name='action'>sudoku.helpHint</attribute>"
    "      </item>"
    "      <item>"
    "        <attribute name='label' translatable='yes'>_Interactive Mode</attribute>"
    "        <attribute name='action'>sudoku.helpInteractive</attribute>"
    "      </item>"
    "      <item>"
    "        <attribute name='label' translatable='yes'>_Keybinds</attribute>"
    "        <attribute name='action'>sudoku.helpKeybinds</attribute>"
    "      </item>"
    "      </section>"
    "      <section>"
    "      <item>"
    "        <attribute name='label' translatable='yes'>_About</attribute>"
    "        <attribute name='action'>sudoku.helpAbout</attribute>"
    "      </item>"
    "      </section>"
    "    </submenu>"
    "  </menu>"
    "</interface>";
  
  try
  {
    builder->add_from_string(ui_info);
  }
  catch(const Glib::Error& ex)
  {
    std::cout << "building menus failed: " << ex.what();
  }

  // Get the menubar and add it to a container widget:
  auto object = builder->get_object("menu-sudoku");
  auto gmenu = Glib::RefPtr<Gio::Menu>::cast_dynamic(object);

  if (!gmenu)
    g_warning("GMenu not found");
  else
  {
    auto pMenuBar = Gtk::manage(new Gtk::MenuBar(gmenu));

    // Add the MenuBar to the window:
    vBox.pack_start(*pMenuBar, Gtk::PACK_SHRINK);
  }
  
}

void MainWindow::on_action_file_help_about() {
  Gtk::MessageDialog dialog(*this, "About the application");
  dialog.set_secondary_text(
			    "Application created by the student Razvan Florian Vasile from the University of Manchester. "
			    "Valuable feedback and help was offered by Dr. Konstantin Korovin, the superviser of the project.\n");


  dialog.run();
}

void MainWindow::on_action_file_help_hint() {
  Gtk::MessageDialog dialog(*this, "About Hint Mode");
  dialog.set_secondary_text(
			    "In order to start using Hint Mode it must first be activated from the Solver menu.\n"
			    "Afterwards, the <control>h keybind is used to display a value for a focused entry. "
			    "Hint entries are highlighted in bright blue.");
  

  dialog.run(); 
}

void MainWindow::on_action_file_help_interactive() {
  Gtk::MessageDialog dialog(*this, "Color definitions used in Interactive Mode");
  dialog.set_secondary_text(
			    "1. Propagations displayed in blue.\n"
			    "2. Decisions displayed in orange.\n"
			    "3. Backtracking operations in green.\n"
			    "4. Mistakes displayed in red.\n");
  

  dialog.run();
}

void MainWindow::on_action_file_help_keybinds() {
  Gtk::MessageDialog dialog(*this, "Keybinds used for different functionality");
  dialog.set_secondary_text(
			    "Difficulty levels:\t\t\t\t\t    <Control>1-5\n"
			    "New Sudoku puzzle:\t\t\t\t    <Control>n\n"
			    "Get new hint:\t\t\t\t\t            <Control>h\n"
			    "Activate interactive:\t\t\t\t    <Control>i\n"
			    "Switch encoding:\t\t\t\t\t    <Control>e\n"
			    "Verbosity on/off:\t\t\t\t\t    <Control>v\n"
			    "Relevant row (interactive)                 <Control>j\n"
			    "Relevant column (interactive)         <Control>k\n"
			    "Relevant square (interactive)          <Control>l\n"
			    "Exit application:\t\t\t\t\t    <Control>q"
			    );  

  dialog.run();  
}

void MainWindow::on_action_file_verbosity() {
  if(verbSolver > 0) {
    std::cout<<"Verbosity has been turned off.\n";
    verbSolver = 0;
  }
  else {
    std::cout<<"Verbosity has been turned on.\n";
    verbSolver = 1;
  }
}

void MainWindow::on_action_file_use_color() {
  
  for(int row=0; row < 9; ++row)
    for(int col=0; col < 9; col++)
      if(entryBox[col * ROW_SZ + row]->has_focus()) {
	auto style_context = entryBox[col * ROW_SZ + row]->get_style_context();
	style_context->add_provider(dev_background, GTK_STYLE_PROVIDER_PRIORITY_USER);
      }
  
}

void MainWindow::on_action_file_print_relevant_square_vars() {
  int row, col;
  findFocusedEntry(col, row);
  solver->printRelevantSquareVars(col+1, row+1, decoder);
}

void MainWindow::on_action_file_print_relevant_column_vars() {
  int row, col;
  findFocusedEntry(col, row);
  solver->printRelevantColumnVars(col+1, row+1, decoder);
}

void MainWindow::on_action_file_print_relevant_row_vars() {
  int row, col;
  findFocusedEntry(col, row);
  solver->printRelevantRowVars(col+1, row+1, decoder);
}

void MainWindow::activateHint() {
  if(!isInteractive) {
    if(!allowHint) {
      allowHint = true;
      updateHintSolution();
      std::cout<<"You can ask for hints now, press <control>h\n";
      
      previousHintEntry.row = -1;
      previousHintEntry.column = -1;
    }
    else {
      allowHint = false;
      std::cout<<"Hint mode is now off.\n";
      
      if(previousHintEntry.row != -1) {
	int r = previousHintEntry.row;
	int c = previousHintEntry.column;
	auto style_context = entryBox[c * ROW_SZ + r]->get_style_context();
	style_context->add_provider(white_background, GTK_STYLE_PROVIDER_PRIORITY_USER);
      }
    }
  }
  else {
    std::cout<<"Sorry you can't do that in interactive mode!\n";
  }
  
}

void MainWindow::on_action_switch_encoding() {
  if(!isInteractive) {
    if(currentEncoding == MINIMAL_ENCODING)
      currentEncoding = EXTENDED_ENCODING;
    else
      currentEncoding = MINIMAL_ENCODING;

    std::cout<<"Current encoding rule is set to ";
    currentEncoding == EXTENDED_ENCODING ? std::cout<<"extended encoding\n" : std::cout<<"minimal encoding\n";
  }
  else {
    std::cout<<"Sorry you can't change encoding while in interactive mode!\n";
  }
}

void MainWindow::on_action_difficulty_switch_to_very_easy() {
  currentDifficulty = 1;
  std::cout<<"Switched to difficulty very easy!\n";
  std::cout<<"Will generate puzzles containing 45 entries\n";
}

void MainWindow::on_action_difficulty_switch_to_easy() {
  currentDifficulty = 2;
  std::cout<<"Switched to difficulty easy!\n";
  std::cout<<"Will generate puzzles containing 40 entries\n";
}

void MainWindow::on_action_difficulty_switch_to_medium() {
  currentDifficulty = 3;
  std::cout<<"Switched to difficulty medium!\n";
  std::cout<<"Will generate puzzles containing 35 entries\n";
}

void MainWindow::on_action_difficulty_switch_to_hard() {
  currentDifficulty = 4;
  std::cout<<"Switched to difficulty hard!\n";
  std::cout<<"Will generate puzzles containing 30 entries\n";
}

void MainWindow::on_action_difficulty_switch_to_evil() {
  currentDifficulty = 5;
  std::cout<<"Switched to difficulty evil!\n";
  std::cout<<"Will generate puzzles containing 25 entries\n";
}

void MainWindow::clearPuzzle() {
  for(int row=0; row < 9; row++)
    for(int col=0; col < 9; col++)
      sudoku[col * ROW_SZ + row] = 0;
  
  for(int row=0; row < 9; row++)
    for(int col=0; col < 9; col++) {
      entryBox[col * ROW_SZ + row]->set_text("");
      entryBox[col * ROW_SZ + row]->set_sensitive(true);
    }
}
 
void MainWindow::displayPuzzle() {
  for(int row=0; row < 9; row++) {
    for(int col=0; col < 9; col++){
      if(sudoku[col * ROW_SZ + row] == 0)
	continue;
      entryBox[col * ROW_SZ + row]->set_text(std::to_string(sudoku[col * ROW_SZ + row]));
      entryBox[col * ROW_SZ + row]->set_sensitive(false);
    }
  }
}

void MainWindow::updateSingleEntry(int row, int col, int value) {
  if(value != 0)
    entryBox[col * ROW_SZ + row]->set_text(std::to_string(value));
  else
    entryBox[col * ROW_SZ + row]->set_text("");
}


void MainWindow::promptForUserInput() {
    if(solver->getState() != SolverState::SSTATE_UNDEF) {
      if(isInteractive)
	worker.join();
      isInteractive = false;
      waitUserInput.set_sensitive(false);
      std::cout<<"Finished working on the problem. Interactive mode is now off.\n";

      if(solver->getState() == SSTATE_UNSAT)
	std::cout<<"The problem does not have a solution!\n";
      return;
    }

    if(isInteractive) {
      {
	std::lock_guard<std::mutex> lk(m);
	ready = "yes";
      }
      
      cv.notify_one();
    }
}

void MainWindow::waitForUserInput() {
  {
    std::cout<<"waiting for user to press continue\n";
    std::unique_lock<std::mutex> lk(m);
    ready = "no";
    cv.wait(lk, [&]{return ready=="yes";});
  }
}


void MainWindow::turnEntryToColor(ToProcessEntry& entry, Glib::RefPtr<Gtk::CssProvider>& color) {
  int r = entry.row;
  int c = entry.column;

  auto style_context = entryBox[c * ROW_SZ + r]->get_style_context();
  if(conflicts[c*ROW_SZ + r] == 0)
    style_context->add_provider(color, GTK_STYLE_PROVIDER_PRIORITY_USER);
}


void MainWindow::colorizeEntry(ToProcessEntry& entry) {
  if(previousProcessedEntry.row != -1) {
    int pre_row = previousProcessedEntry.row;
    int pre_column = previousProcessedEntry.column;
    if(conflicts[pre_column * ROW_SZ + pre_row] == 0) {
      auto style_context = entryBox[pre_column * ROW_SZ + pre_row]->get_style_context();
      style_context->add_provider(white_background, GTK_STYLE_PROVIDER_PRIORITY_USER);
    }
    else {
      auto style_context = entryBox[pre_column * ROW_SZ + pre_row]->get_style_context();
      style_context->add_provider(red_background, GTK_STYLE_PROVIDER_PRIORITY_USER);
    }
  }

  if(entry.type == EntryType::DECIDED) {
    auto style_context = entryBox[entry.column * ROW_SZ + entry.row]->get_style_context();
    style_context->add_provider(yellow_background, GTK_STYLE_PROVIDER_PRIORITY_USER);
  }
  else if(entry.type == EntryType::PROPAGATED) {
    auto style_context = entryBox[entry.column * ROW_SZ + entry.row]->get_style_context();
    style_context->add_provider(blue_background, GTK_STYLE_PROVIDER_PRIORITY_USER);
  } else if(entry.type == EntryType::POPPED) {
    auto style_context = entryBox[entry.column * ROW_SZ + entry.row]->get_style_context();
    style_context->add_provider(green_background, GTK_STYLE_PROVIDER_PRIORITY_USER);
  }
  updateDisplayKeys(entry.type);
}

void MainWindow::updateDisplayKeys(EntryType type) {
  std::string message;
   
  if(type == EntryType::POPPED)
    message += "Removed a literal due to a conflict!";
  else if(type == EntryType::DECIDED)
    message += "Provided a decided literal!";
  else if(type == EntryType::PROPAGATED)
    message += "Provided a propagated literal!";
  
  displayKeys->set_text(message);
}

gboolean MainWindow::updateOnTimeout() {
  if(!interactiveQueue.empty()) {
    MainWindow::ToProcessEntry& entry = interactiveQueue.front();
    updateSingleEntry(entry.row, entry.column, entry.value);
    colorizeEntry(entry);
    interactiveQueue.pop();
    previousProcessedEntry = entry;
    return true;
  }

  if(processed == "yes") {
    return false;
  }

  return true;
}

void MainWindow::computeInteractiveSolution() {
  if(isInteractive) {
    Glib::signal_timeout().connect(sigc::mem_fun(*this, &MainWindow::updateOnTimeout), 1);
    encodeSudoku();
    
    solver = std::make_shared<Solver>(this, m, cv, ready, processed, verbSolver);
    std::cout<<"Starting new thread\n";
    processed = "no";
    ready = "no";
    worker = std::thread(&Solver::solve_problem, solver, std::ref(encodingFile), decisionHeuristic, isInteractive);
    
    {
      std::lock_guard<std::mutex> lk(m);
      ready = "yes";
      std::cout<<"MainWindow signals data ready for processing\n";
    }
    cv.notify_one();
  }
  else {
    std::cout<<"You must be in interactive mode to use this functionality\n";
  }
}


void MainWindow::updateDecisionLit(Literal l) {
  std::cout<<"New literal has been decided. Literal is:"<<l<<"\n";
  if(decoder.isValidLiteral(l)) {
    std::cout<<"Given decision variable "<<l<<"\n";
    int index, row, col, value;
    index = decoder.getValidIndex(l);
    row = decoder.getRowIndex(index);
    col = decoder.getColumnIndex(index);
    value = decoder.getValueOfIndex(index);

    std::cout<<"Updating entry row="<<row+1<<", col="<<col+1<<", value="<<value<<"\n";
    MainWindow::ToProcessEntry entry;
    entry.row = row;
    entry.column = col;
    entry.value = value;
    entry.type = EntryType::DECIDED;
    interactiveQueue.push(entry);
    waitForUserInput();
  }
}

void MainWindow::updatePropagatedLit(Literal l) {
  if(verbGui > 0)
    std::cout<<"New literal has been propagated. Literal is:"<<l<<"\n";
  if(decoder.isValidLiteral(l)) {
    std::cout<<"Given propagated variable "<<l<<"\n";
    int index, row, col, value;
    index = decoder.getValidIndex(l);
    row = decoder.getRowIndex(index);
    col = decoder.getColumnIndex(index);
    value = decoder.getValueOfIndex(index);

    std::cout<<"Updating entry row="<<row+1<<", col="<<col+1<<", value="<<value<<"\n";
    MainWindow::ToProcessEntry entry;
    entry.row = row;
    entry.column = col;
    entry.value = value;
    entry.type = EntryType::PROPAGATED;
    interactiveQueue.push(entry);
    waitForUserInput();

  }
}

void MainWindow::updatePopOperation(Literal l) {
  std::cout<<"-------------------Poping literal "<<l<<" from the trail.----------------------------\n";
  if(decoder.isValidLiteral(l)) {
    int index, row, col;
    index = decoder.getValidIndex(l);
    row = decoder.getRowIndex(index);
    col = decoder.getColumnIndex(index);

    std::cout<<"Updating entry row="<<row<<", col="<<col<<", value=0\n";
    
    MainWindow::ToProcessEntry entry;
    entry.row = row;
    entry.column = col;
    entry.value = 0;
    entry.type = EntryType::POPPED;
    interactiveQueue.push(entry);
    waitForUserInput();
  }
}

void MainWindow::computeSolution() {
  if(!isInteractive) {
    std::clock_t start;
    start = std::clock();
    
    solver = std::make_shared<Solver>(this, m, cv, ready, processed, verbSolver);
    
    satSolution = solver->solve_problem(encodingFile, decisionHeuristic, isInteractive);
    //satSolution = solver->solve_problem(encodingFile);
    
    decoder.decode(satSolution, sudoku);

    std::ostringstream message;
    double time = (std::clock() - start) / (double)(CLOCKS_PER_SEC / 1000);
    if(solver->getState() == SSTATE_UNSAT)
      message << "Couldn't find a solution in " << time << " ms.";
    else
      message << "Solved the puzzle in "<< time << " ms.";
    displayKeys->set_text(message.str());
    
    if(verbGui > 0) {
      std::cout<<"Interesting area: sudoku after decoding the solution from the sat solver\n";
      printSudoku();
    }
  }
  else {
    std::cout<<"You must turn interactive mode off to use this function\n";
  }
}

void MainWindow::solveSudoku() {
  if(!isInteractive) {
    if(currState == SudokuState::stateFail) {
      std::cout<<"Sorry the given puzzle does not have a solution\n";
    }
    else {
      encodeSudoku();
      computeSolution();
      displayPuzzle();
      if(solver->getState() == SSTATE_UNSAT)
	std::cout<<"Sorry the given problem does not have a solution!\n";
    }
  }
  else {
    isInteractive = false;
    solver->setInteractive(false);
    waitUserInput.set_sensitive(false);
    turnEntryToColor(previousProcessedEntry, white_background);
    {
      std::lock_guard<std::mutex> lk(m);
      ready = "yes";
    }
    cv.notify_one();
    
    worker.join();
    solveSudoku();
  }
}


void MainWindow::updatePartialSolution(std::shared_ptr<Gtk::Entry>& data) {
  for(int i=0; i < ROW_SZ; ++i)
    for(int j=0; j < ROW_SZ; ++j)
      if(data == entryBox[i * ROW_SZ + j])
	if(entryBox[i * ROW_SZ + j]->get_text() == "") {
	  sudoku[i * ROW_SZ + j] = 0;
	}
	else {
	  sudoku[i * ROW_SZ + j] = std::stoi(data->get_text());
	}
}

void MainWindow::getSolverInput() {
  for(int i=0; i<ROW_SZ; ++i)
    for(int j=0; j<ROW_SZ; ++j) {
      if(entryBox[i * ROW_SZ + j]->get_text() == "")
	sudoku[i * ROW_SZ + j] = 0;
      else {
	sudoku[i * ROW_SZ + j] = std::stoi(entryBox[i * ROW_SZ + j]->get_text());
      }
    }

  for(int i=0; i<ROW_SZ; ++i) {
    for(int j=0; j<ROW_SZ; ++j) {
      std::cout<<sudoku[i * ROW_SZ + j]<<" ";
    }
    std::cout<<"\n";
  }
}

void MainWindow::encodeSudoku() {
  SudokuEncoder encoder(currentEncoding);
  encoder.encode(sudoku, encodingFile, currentEncoding);
}
