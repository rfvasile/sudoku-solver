# Sudoku SAT Solver

An project that solves Sudoku by encoding the puzzle into SAT and running a custom CDCL SAT solver to find the solutions. The report is [here](./docs/report.pdf) and the presentation is [here](https://www.youtube.com/watch?v=7CTbrR_3XPg).

## Requirements

- `g++`
- `make`
- `pkg-config`
- `gtkmm-3.0` development headers
- `gtest` and `gmock` development packages for `make test`

## Commands

```bash
make
make run
make test
make clean
```
