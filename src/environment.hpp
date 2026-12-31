#ifndef ENVIRONMENT_HPP
#define ENVIRONMENT_HPP
#include "token.hpp"
#include <cstddef>
#include <unordered_map>
#include <vector>

struct Symbol {
  TokenValue value;
  bool is_mutable = true;
};

class Environment
{
  std::vector<std::unordered_map<std::string, Symbol>> table_bindings;

public:
  Environment();
  const TokenValue &binding_lookup(const std::string &scalar_name,
                                   size_t linenum, size_t colnum) const;
  void binding_create(const std::string &scalar_name, TokenValue val,
                      bool is_mutable, size_t linenum, size_t colnum);
  void binding_modify(const std::string &scalar_name, TokenValue new_value,
                      size_t linenum, size_t colnum,
                      const std::vector<size_t> &indices = {});
  void create_frame();
  void delete_crnt_frame(size_t line, size_t col);
};
#endif
