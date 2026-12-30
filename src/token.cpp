#include "token.hpp"
#include <iostream>
std::ostream &operator<<(std::ostream &os, const TokenValue &value)
{
  // check what type our variant holds
  // should be using std::visit but this is more readable
  if (std::holds_alternative<std::monostate>(value)) {
    os << "none";
  } else if (std::holds_alternative<double>(value)) {
    os << std::get<double>(value);
  } else if (std::holds_alternative<std::string>(value)) {
    os << std::get<std::string>(value);
  } else if (std::holds_alternative<bool>(value)) {
    os << (std::get<bool>(value) ? "true" : "false");
  } else if (std::holds_alternative<std::vector<double>>(value)) {
    os << "<num[] at " << (&std::get<std::vector<double>>(value)) << ">";
  } else if (std::holds_alternative<std::vector<std::string>>(value)) {
    os << "<str[] at " << (&std::get<std::vector<std::string>>(value)) << ">";
  }

  return os;
}

void Token::print_token() const
{
  std::cout << "col: " << col_number << " line: " << line_number
            << " value: " << value << " view: " << view << std::endl;
}
