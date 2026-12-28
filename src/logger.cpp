#include "logger.hpp"
#include <cstdlib>
#include <iostream>
#include <ostream>
[[noreturn]] void bleep_log::log_error(size_t line, size_t col,
                                       const std::string &message)
{
  std::cerr << "Error on line: " << line << " on col: " << col
            << " with message: " << message << std::endl;
  std::exit(EXIT_FAILURE);
}
