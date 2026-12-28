#ifndef LEXER_CLASS_HPP
#define LEXER_CLASS_HPP
#include "token.hpp"
#include <cstddef>
#include <string>
#include <vector>
class Lexer
{
  std::string code{};
  char peek(size_t col) const;
  char advance(size_t i);
  void handle_string(size_t &i, size_t &crntline, size_t &startcol);
  void handle_number(size_t &i, size_t &crntline, size_t &startcol);

  void handle_words(size_t &i, size_t &crntline, size_t &col);

  std::vector<Token> tokens;

public:
  Lexer(const char *filename);
  std::vector<Token> do_lexing();
};
#endif
