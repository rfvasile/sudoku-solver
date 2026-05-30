APP := demo
TEST_APP := satsolver/runTests

CXX ?= g++
PKG_CONFIG ?= pkg-config

SRC := \
	main.cpp \
	MainWindow.cc \
	sudoku_encoder.cpp \
	satsolver/core/literal.cpp \
	satsolver/solver.cpp \
	satsolver/core/clause.cpp \
	satsolver/core/formula.cpp

OBJ := \
	main.o \
	MainWindow.o \
	sudoku_encoder.o \
	satsolver/core/literal.o \
	satsolver/solver.o \
	satsolver/core/clause.o \
	satsolver/core/formula.o

DEP := $(OBJ:.o=.d)
TEST_OBJ := satsolver/tests.o
TEST_DEP := $(TEST_OBJ:.o=.d)

GTKMM_CFLAGS := $(shell $(PKG_CONFIG) --cflags gtkmm-3.0)
GTKMM_LIBS := $(shell $(PKG_CONFIG) --libs gtkmm-3.0)
GTEST_CFLAGS := $(shell $(PKG_CONFIG) --cflags gtest gmock)
GTEST_LIBS := $(shell $(PKG_CONFIG) --libs gtest gmock)

CPPFLAGS += -I. -I./satsolver $(GTKMM_CFLAGS) -MMD -MP
CXXFLAGS ?= -O2 -g -std=c++17
LDLIBS += $(GTKMM_LIBS) -lpthread

.PHONY: all clean run test test-build

all: $(APP)

$(APP): $(OBJ)
	$(CXX) $(LDFLAGS) -o $@ $(OBJ) $(LDLIBS)

%.o: %.cpp
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

%.o: %.cc
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

run: $(APP)
	./$(APP)

$(TEST_OBJ): CPPFLAGS += $(GTEST_CFLAGS)

$(TEST_APP): $(TEST_OBJ) MainWindow.o sudoku_encoder.o
	$(CXX) $(LDFLAGS) -o $@ $(TEST_OBJ) MainWindow.o sudoku_encoder.o $(LDLIBS) $(GTEST_LIBS)

test-build: $(TEST_APP)

test: $(TEST_APP)
	./$(TEST_APP)

clean:
	rm -f $(OBJ) $(DEP) $(TEST_OBJ) $(TEST_DEP) $(APP) $(TEST_APP)

-include $(DEP) $(TEST_DEP)
