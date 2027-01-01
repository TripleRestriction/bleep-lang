#include "environment.hpp"
#include "logger.hpp"
#include "token.hpp"
#include <string>
Environment::Environment()
{
  // create main frame
  table_bindings.push_back(std::unordered_map<std::string, Symbol>());
  table_funcs.push_back(
      std::unordered_map<std::string, const FunctionDeclrStmt *>());
}

const TokenValue &Environment::binding_lookup(const std::string &scalar_name,
                                              size_t ln, size_t cln) const
{
  for (auto it = table_bindings.rbegin(); it != table_bindings.rend(); ++it) {
    if (auto iter = it->find(scalar_name); iter != it->end()) {
      return iter->second.value;
    }
  }
  bleep_log::log_error(ln, cln, "no such binding is defined: " + scalar_name);
}

void Environment::binding_create(const std::string &scalar_name, TokenValue val,
                                 bool is_mutable, size_t linenum, size_t colnum)
{

  if (auto iter = table_bindings.back().find(scalar_name);
      iter != table_bindings.back().end()) {
    bleep_log::log_error(linenum, colnum,
                         "binding already exists in current frame");
  } else {
    table_bindings.back()[scalar_name] = {std::move(val), is_mutable};
  }
}

void Environment::func_create(const std::string &func_name,
                              const FunctionDeclrStmt *val, size_t linenum,
                              size_t colnum)
{
  if (auto iter = table_funcs.back().find(func_name);
      iter != table_funcs.back().end()) {
    bleep_log::log_error(linenum, colnum,
                         "function already exists in current frame");
  } else {
    table_funcs.back()[func_name] = val;
  }
}

const FunctionDeclrStmt *Environment::func_lookup(const std::string &id,
                                                  size_t linenum,
                                                  size_t col_num) const
{
  for (auto it = table_funcs.rbegin(); it != table_funcs.rend(); ++it) {
    if (auto iter = it->find(id); iter != it->end()) {
      return iter->second;
    }
  }
  bleep_log::log_error(linenum, col_num, "no such function is defined: " + id);
}

void Environment::binding_modify(const std::string &scalar_name,
                                 TokenValue new_value, size_t linenum,
                                 size_t colnum,
                                 const std::vector<size_t> &indices)
{
  for (auto it = table_bindings.rbegin(); it != table_bindings.rend(); ++it) {
    if (auto iter = it->find(scalar_name); iter != it->end()) {
      if (!iter->second.is_mutable) {
        bleep_log::log_error(linenum, colnum,
                             "attempt to modify an immutable binding: " +
                                 scalar_name);
      }

      if (!indices.empty()) {
        if (indices.size() == 1) {
          size_t idx = indices[0];
          if (auto *str = std::get_if<std::string>(&iter->second.value)) {
            const auto *rhs = std::get_if<std::string>(&new_value);
            if (!rhs || rhs->size() != 1) {
              bleep_log::log_error(linenum, colnum,
                                   "expected a single character");
            }
            if (idx >= str->size()) {
              bleep_log::log_error(linenum, colnum, "index out of bounds");
            }
            (*str)[idx] = (*rhs)[0];
            return;
          }
          if (auto *str_arr = std::get_if<std::vector<std::string>>(
                  &iter->second.value)) {
            auto *rhs = std::get_if<std::string>(&new_value);
            if (!rhs) {
              bleep_log::log_error(linenum, colnum, "expected a string");
            }
            if (idx >= str_arr->size()) {
              bleep_log::log_error(linenum, colnum, "index out of bounds");
            }
            (*str_arr)[idx] = std::move(*rhs);
            return;
          }
          if (auto *num_arr = std::get_if<std::vector<double>>(
                  &iter->second.value)) {
            const auto *rhs = std::get_if<double>(&new_value);
            if (!rhs) {
              bleep_log::log_error(linenum, colnum, "expected a number");
            }
            if (idx >= num_arr->size()) {
              bleep_log::log_error(linenum, colnum, "index out of bounds");
            }
            (*num_arr)[idx] = *rhs;
            return;
          }
        } else if (indices.size() == 2) {
          if (auto *str_arr = std::get_if<std::vector<std::string>>(
                  &iter->second.value)) {
            const auto *rhs = std::get_if<std::string>(&new_value);
            if (!rhs || rhs->size() != 1) {
              bleep_log::log_error(linenum, colnum,
                                   "expected a single character");
            }
            if (indices[0] >= str_arr->size()) {
              bleep_log::log_error(linenum, colnum, "index out of bounds");
            }
            std::string &elem = (*str_arr)[indices[0]];
            if (indices[1] >= elem.size()) {
              bleep_log::log_error(linenum, colnum, "index out of bounds");
            }
            elem[indices[1]] = (*rhs)[0];
            return;
          }
        }

        bleep_log::log_error(linenum, colnum,
                             "cannot index assign to: " + scalar_name);
      }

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
                       "no such binding is defined: " + scalar_name);
}

void Environment::create_frame()
{
  table_bindings.push_back(std::unordered_map<std::string, Symbol>());
  table_funcs.push_back(
      std::unordered_map<std::string, const FunctionDeclrStmt *>());
}

void Environment::delete_crnt_frame(size_t line, size_t col)
{
  if (table_bindings.size() > 1) {
    table_bindings.pop_back();
    table_funcs.pop_back();
  } else {
    bleep_log::log_error(line, col, "Attempt to delete the main frame");
  }
}

size_t Environment::frame_count() const
{
  return table_bindings.size();
}
