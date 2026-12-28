#ifndef ENVIRONMENT_HPP
#define ENVIRONMENT_HPP
#include "token.hpp"
#include <unordered_map>
#include <vector>

struct Symbol {
  TokenValue value;
  bool is_mutable = true;
};

class Environment
{
  // todo: a symbol table for functions
  // todo: a symbol table for arrays
  // todo: or maybe modify the Symbol struct to work with all of them?
  std::vector<std::unordered_map<std::string, Symbol>> symbol_table_variables;

public:
  Environment();
  const TokenValue &variable_lookup(const std::string &variable_name,
                                    size_t linenum, size_t colnum) const;
  void variable_create(const std::string &variable_name, TokenValue val,
                       bool is_mutable, size_t linenum, size_t colnum);
  void variable_modify(const std::string &variable_name, TokenValue new_value,
                       size_t linenum, size_t colnum);
  void create_frame();
  void delete_crnt_frame(size_t line, size_t col);
};
#endif
