#ifndef ENVIRONMENT_HPP
#define ENVIRONMENT_HPP
#include "token.hpp"
#include <cstddef>
#include <optional>
#include <unordered_map>
#include <vector>

struct Symbol {
  TokenValue value;
  bool is_mutable = true;
};

class Environment
{
  std::vector<std::unordered_map<std::string, Symbol>> symbol_table_scalars;

public:
  Environment();
  const TokenValue &scalar_lookup(const std::string &scalar_name,
                                  size_t linenum, size_t colnum) const;
  void scalar_create(const std::string &scalar_name, TokenValue val,
                     bool is_mutable, size_t linenum, size_t colnum);
  void scalar_modify(const std::string &scalar_name, TokenValue new_value,
                     size_t linenum, size_t colnum,
                     std::optional<size_t> idx = std::nullopt);
  void symbl_modify_reference(const std::string &scalar_name,
                              TokenValue new_value, size_t linenum,
                              size_t colnum);
  void create_frame();
  void delete_crnt_frame(size_t line, size_t col);
};
#endif
