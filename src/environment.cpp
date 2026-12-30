#include "environment.hpp"
#include "logger.hpp"
#include "token.hpp"
#include <string>
Environment::Environment()
{
  // create main frame
  symbol_table_scalars.push_back(std::unordered_map<std::string, Symbol>());
}

const TokenValue &Environment::scalar_lookup(const std::string &scalar_name,
                                             size_t ln, size_t cln) const
{
  for (auto it = symbol_table_scalars.rbegin();
       it != symbol_table_scalars.rend(); ++it) {
    if (auto iter = it->find(scalar_name); iter != it->end()) {
      return iter->second.value;
    }
  }
  bleep_log::log_error(ln, cln, "no such scalar is defined: " + scalar_name);
}

void Environment::scalar_create(const std::string &scalar_name, TokenValue val,
                                bool is_mutable, size_t linenum, size_t colnum)
{

  if (auto iter = symbol_table_scalars.back().find(scalar_name);
      iter != symbol_table_scalars.back().end()) {
    bleep_log::log_error(linenum, colnum,
                         "scalar already exists in current frame");
  } else {
    symbol_table_scalars.back()[scalar_name] = {std::move(val), is_mutable};
  }
}

void Environment::scalar_modify(const std::string &scalar_name,
                                TokenValue new_value, size_t linenum,
                                size_t colnum, std::optional<size_t> idx)
{
  for (auto it = symbol_table_scalars.rbegin();
       it != symbol_table_scalars.rend(); ++it) {
    if (auto iter = it->find(scalar_name); iter != it->end()) {
      if (!iter->second.is_mutable) {
        bleep_log::log_error(linenum, colnum,
                             "attempt to modify an immutable scalar: " +
                                 scalar_name);
      }
      if (idx) {
        if (auto *str = std::get_if<std::string>(&iter->second.value)) {
          const auto *rhs = std::get_if<std::string>(&new_value);
          if (!rhs || rhs->size() != 1) {
            bleep_log::log_error(linenum, colnum,
                                 "expected a single character");
          }
          if (*idx >= str->size()) {
            bleep_log::log_error(linenum, colnum, "index out of bounds");
          }
          (*str)[*idx] = (*rhs)[0];
          return;
        }
        if (auto *str = std::get_if<std::vector<std::string>>(
                &iter->second.value)) {
          const auto *rhs = std::get_if<std::string>(&new_value);
          if (!rhs || rhs->size() != 1) {
            bleep_log::log_error(linenum, colnum,
                                 "expected a single character");
          }
          if (*idx >= str->size()) {
            bleep_log::log_error(linenum, colnum, "index out of bounds");
          }
          (*str)[*idx] = (*rhs)[0];
          return;
        }
        if (auto *str = std::get_if<std::vector<double>>(&iter->second.value)) {
          const auto *rhs = std::get_if<double>(&new_value);
          if (*idx >= str->size()) {
            bleep_log::log_error(linenum, colnum, "index out of bounds");
          }
          (*str)[*idx] = (*rhs);
          return;
        }
        bleep_log::log_error(linenum, colnum,
                             "cannot index assign to: " + scalar_name);
      }
      // using std::ranges::index...no need for complex type checking
      if (iter->second.value.index() != new_value.index()) {
        bleep_log::log_error(linenum, colnum,
                             "attempt assign value of wrong type to: " +
                                 scalar_name);
      }
      iter->second.value = std::move(new_value);
      return;
    }
  }
  bleep_log::log_error(linenum, colnum,
                       "no such scalar is defined: " + scalar_name);
}

void Environment::create_frame()
{
  symbol_table_scalars.push_back(std::unordered_map<std::string, Symbol>());
}

void Environment::delete_crnt_frame(size_t line, size_t col)
{
  if (symbol_table_scalars.size() > 1) {
    symbol_table_scalars.pop_back();
  } else {
    bleep_log::log_error(line, col, "Attempt to delete the main frame");
  }
}
