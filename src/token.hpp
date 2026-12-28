#ifndef TOKEN_CLASS_HPP
#define TOKEN_CLASS_HPP
#include "tokentype.hpp"
#include <ostream>
#include <string>
#include <string_view>
#include <variant>

// using = typedef
// holds one of these 3 values
using TokenValue = std::variant<std::monostate, double, std::string, bool>;

// overloading the << operator
// modify this function whenever there is a change in TokenValue's types
std::ostream &operator<<(std::ostream &os, const TokenValue &value);

struct Token {
  TOKEN_TYPE type;
  TokenValue value;
  size_t line_number;
  size_t col_number;
  std::string_view view;

  void print_token() const;
};
#endif
