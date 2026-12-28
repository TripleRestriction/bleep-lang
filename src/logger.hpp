#ifndef ERROR_HPP
#define ERROR_HPP
#include <cstddef>
#include <string>
namespace bleep_log
{
  [[noreturn]] void log_error(size_t line, size_t col,
                              const std::string &message);
}
#endif
