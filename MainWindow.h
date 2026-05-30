#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <gtkmm.h>
#include "satsolver/solver.h"
#include "sudoku_encoder.h"
#include "sudoku_decoder.h"

#include <mutex>
#include <condition_variable>
#include <memory>
#include <thread>
#include <functional>
#include <ctime>


class MainWindow : public Gtk::Window {

#define ROW_SZ 9

 protected:
  enum SudokuState {
    stateFail,
    stateUnknown,
  };

  enum EntryType {
    DECIDED,
    PROPAGATED,
    POPPED,
  };
  struct ToProcessEntry {
    int row;
    int column;
    int value;
    EntryType type;
  };

  SudokuState currState;
  Gtk::Frame frame;
  Gtk::VBox vBox;
  Gtk::HBox hBox;
  Gtk::Grid grid;
  Gtk::Button hint;
  Gtk::Button solve;
  Gtk::Button newPuzzle;
  std::string encodingFile;
  DecisionHeuristic decisionHeuristic;
  int currentDifficulty;
  Encoding currentEncoding;
  SudokuDecoder decoder;
  std::vector<Literal> satSolution;
  

  // Color
  Glib::RefPtr<Gtk::StyleContext> styleContext;
  Glib::RefPtr<Gtk::CssProvider> red_background;
  Glib::RefPtr<Gtk::CssProvider> white_background;
  Glib::RefPtr<Gtk::CssProvider> yellow_background;
  Glib::RefPtr<Gtk::CssProvider> green_background;
  Glib::RefPtr<Gtk::CssProvider> blue_background;

  std::shared_ptr<Solver> solver;
  std::array<int, 81> sudoku;
  //  std::array<int, 81> partialSol;
  std::array<std::shared_ptr<Gtk::Entry>, 81> entryBox;
  Glib::RefPtr<Gio::SimpleActionGroup> simpleActionGroup;
  Glib::RefPtr<Gtk::Builder> builder;

 public:
  MainWindow(const Glib::RefPtr<Gtk::Application>& app);
  
 private:
  void build(const Glib::RefPtr<Gtk::Application>& app);
  void buildMenu(const Glib::RefPtr<Gtk::Application>& app);
  void on_action_file_new();
  void on_action_file_exit();
  void on_action_file_switch_decision_heuristic();

  // Developer menu
  int verbSolver;
  int verbGui;
  Glib::RefPtr<Gtk::CssProvider> dev_background;  
  void on_action_file_use_color();
  void on_action_file_verbosity();

  // Help menu
  void on_action_file_help_interactive();
  void on_action_file_help_about();
  void on_action_file_help_hint();
  void on_action_file_help_keybinds();
  bool on_key_press(GdkEventKey *event);
  std::shared_ptr<Gtk::Entry> displayKeys;
  void updateDisplayKeys(EntryType type);
  
  
  // Difficulties
  void on_action_difficulty_switch_to_very_easy();
  void on_action_difficulty_switch_to_easy();
  void on_action_difficulty_switch_to_medium();
  void on_action_difficulty_switch_to_hard();
  void on_action_difficulty_switch_to_evil();

  // Mistakes related methods
  Glib::ustring previousEntry;

  void init();
  void checkForMistakes(std::shared_ptr<Gtk::Entry>& entry);
  bool columnWiseCheckForEntryAt(int row, int col);
  bool rowWiseCheckForEntryAt(int row, int col);
  void makeRowRed(int row, int col);
  void makeRowWhite(int row, int col);
  void makeColumnRed(int row, int col);
  void makeColumnWhite(int row, int col);
  void makeSquareRed(int row, int col);
  void makeSquareWhite(int row, int col);
  bool squareWiseCheckForEntryAt(int row, int col);
  void findCorrespondingSquare(int row, int col, int& x, int& y);
  bool numberInRange(int number, int n, int m);
  bool checkSquareStartingAt(int i, int j);
  void findRowAndColumnForEntry(std::shared_ptr<Gtk::Entry>& entry, int& row, int& col);

  void decrementRowConflict(int row, int col);
  void decrementColumnConflict(int row, int col);
  void decrementSquareConflict(int row, int col);
  bool isValidColumnIndex(int col, int& c);
  bool isValidRowIndex(int row, int& r);
  bool isSourceOfRowConflict(int row, int col, int c);
  bool isSourceOfColumnConflict(int row, int col, int c);
  bool isSourceOfSquareConflict(int row, int col, int r, int c);
  bool thereAreOtherRowConflictsAt(const int& row, const int& col);
  bool thereAreOtherColumnConflictsAt(int row, int col);
  bool thereAreOtherSquareConflictsAt(int row, int col, int squareRow, int squareCol);
  void removeRowConflictSourcePoints(const int& row, const int& col);
  void removeColumnConflictSourcePoints(const int& row, const int& col);
  void removeSquareConflictSourcePoints(int row, int col, int squareRow, int squareCol);


  
 public:
  void makeRedSquareStartingAt(int i, int j);
  void clearMistakes(std::shared_ptr<Gtk::Entry>& data);
  void decrementAppearanceNumber(int row, int col);
  void printNumberOfTimeEntryIsRead();
  void printSudoku();

  void printConflicts();
  bool isLastRowConflict(int row);
  std::array<int, 9> rowConflicts;
  std::array<int, 9> columnConflicts;
  std::array<int, 81> conflicts;
  std::array<bool, 81> isRowConflictSource;
  std::array<bool, 81> isColumnConflictSource;
  std::array<bool, 81> isSquareConflictSource;
  void printRowConflictSourcePoints();
  void printColumnConflictSourcePoints();
  void printSquareConflictSourcePoints();
  void resetConflicts();
  bool conflicting;

  
  // Solver
  void filterInput(std::shared_ptr<Gtk::Entry>& entry);
  void updateState(std::shared_ptr<Gtk::Entry>& data);
  void updatePartialSolution(std::shared_ptr<Gtk::Entry>& data);
  void on_action_switch_encoding();
  void generateSudoku();
  void solveSudoku();
  void computeSolution();
  void clearPuzzle();
  void displayPuzzle();
  void getSolverInput();
  void encodeSudoku();
  void getHint();
  void updateHintSolution();
  void activateHint();
  ToProcessEntry previousHintEntry;
  std::array<int, 81> hintSudoku;
  bool allowHint;

  // Interactive
  bool isInteractive;
  void on_action_file_switch_interactive_mode();
  void on_action_file_print_relevant_row_vars();
  void on_action_file_print_relevant_square_vars();
  void on_action_file_print_relevant_column_vars();
  void promptForUserInput();
  void updateDecisionLit(Literal l);
  void updatePropagatedLit(Literal l);
  void updatePopOperation(Literal l);
  void updateSingleEntry(int row, int col, int value);
  void findFocusedEntry(int& col, int& row);
  void waitForUserInput();
  Gtk::Button waitUserInput;
  std::array<int, 81> numberOfTimeEntryIsRed;


  ToProcessEntry previousProcessedEntry;
  gboolean updateOnTimeout();
  void colorizeEntry(ToProcessEntry& entry);
  void turnEntryToColor(ToProcessEntry& entry, Glib::RefPtr<Gtk::CssProvider>& color);
  std::queue<ToProcessEntry> interactiveQueue;
  void computeInteractiveSolution();
  std::mutex m;
  std::condition_variable cv;
  std::string ready;
  std::string processed;
  std::thread worker;
};

#endif
