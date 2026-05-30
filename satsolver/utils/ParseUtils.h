#ifndef PARSE_UTILS_H
#define PARSE_UTILS_H
using std::ifstream;

static bool matchesExactly(std::istream& in, const char* str) {
  while(*str != '\0') {
    if (in.peek() != *str)
      return false;
    str++;
    in.ignore();
  }
  return true;
}

#endif
