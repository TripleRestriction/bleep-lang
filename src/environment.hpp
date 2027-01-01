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

class FunctionDeclrStmt;

class Environment
{
  std::vector<std::unordered_map<std::string, Symbol>> table_bindings;
  std::vector<std::unordered_map<std::string, const FunctionDeclrStmt *>>
      table_funcs;

public:
  Environment();
  const TokenValue &binding_lookup(const std::string &scalar_name,
                                   size_t linenum, size_t colnum) const;
  void binding_create(const std::string &scalar_name, TokenValue val,
                      bool is_mutable, size_t linenum, size_t colnum);
  void func_create(const std::string &scalar_name, const FunctionDeclrStmt *val,
                   size_t linenum, size_t colnum);
  void binding_modify(const std::string &scalar_name, TokenValue new_value,
                      size_t linenum, size_t colnum,
                      const std::vector<size_t> &indices = {});
  const FunctionDeclrStmt *func_lookup(const std::string &id, size_t linenum,
                                       size_t col_num) const;
  void create_frame();
  void delete_crnt_frame(size_t line, size_t col);
  size_t frame_count() const;
};
#endif
