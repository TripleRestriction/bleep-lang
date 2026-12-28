#include "environment.hpp"
#include "logger.hpp"
#include "token.hpp"
Environment::Environment()
{
  // create main frame
  symbol_table_scalars.push_back(std::unordered_map<std::string, Symbol>());
}

const TokenValue &Environment::scalar_lookup(const std::string &scalar_name,
                                             size_t ln, size_t cln) const
{
  // check current frame and then check main frame
  if (auto iter = symbol_table_scalars.back().find(scalar_name);
      iter != symbol_table_scalars.back().end()) {
    return iter->second.value;
  }
  if (symbol_table_scalars.size() > 1) {
    if (auto iter = symbol_table_scalars.front().find(scalar_name);
        iter != symbol_table_scalars.front().end()) {
      return iter->second.value;
    }
  }
  bleep_log::log_error(ln, cln, "no such scalar is defined");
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
                                size_t colnum)
{
  if (auto iter = symbol_table_scalars.back().find(scalar_name);
      iter != symbol_table_scalars.back().end()) {
    if (iter->second.is_mutable) {
      // using std::variant::index...no need for complex type checking
      if (iter->second.value.index() == new_value.index()) {
        iter->second.value = std::move(new_value);

        return;
      } else {
        bleep_log::log_error(linenum, colnum,
                             "attempt assign value of wrong type to: " +
                                 scalar_name);
      }
    } else {
      bleep_log::log_error(linenum, colnum,
                           "attempt to modify an immutable scalar: " +
                               scalar_name);
    }
  }
  if (symbol_table_scalars.size() > 1) {
    if (auto iter = symbol_table_scalars.front().find(scalar_name);
        iter != symbol_table_scalars.front().end()) {
      if (iter->second.is_mutable) {
        // using std::variant::index...no need for complex type checking
        if (iter->second.value.index() == new_value.index()) {
          iter->second.value = std::move(new_value);

          return;
        } else {
          bleep_log::log_error(linenum, colnum,
                               "attempt assign value of wrong type to: " +
                                   scalar_name);
        }
      } else {
        bleep_log::log_error(linenum, colnum,
                             "attempt to modify an immutable scalar: " +
                                 scalar_name);
      }
    }
  }
  bleep_log::log_error(linenum, colnum, "no such scalar is defined");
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
