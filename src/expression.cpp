#include "expression.hpp"
#include "environment.hpp"
#include "logger.hpp"
#include "sourceloc.hpp"
#include "token.hpp"
#include <cmath>
#include <format>
#include <string>
#include <variant>
BinaryExpr::BinaryExpr(std::unique_ptr<Expr> l, Token t,
                       std::unique_ptr<Expr> r)
    : t(std::move(t)), left(std::move(l)), right(std::move(r))
{
}
UnaryExpr::UnaryExpr(Token t, std::unique_ptr<Expr> r)
    : t(t), right(std::move(r))
{
}
TokenValuExpr::TokenValuExpr(TokenValue value) : value(value)
{
}

TokenValue TokenValuExpr::eval(Environment &) const
{
  return value;
}

TokenValue BinaryExpr::eval(Environment &env) const
{
  TokenValue l_val = left->eval(env);

  // doing it before evaluating right arm for short circuiting
  if (t.type == TOKEN_TYPE::COND_AND || t.type == TOKEN_TYPE::COND_OR) {
    const auto *l_bool = std::get_if<bool>(&l_val);
    if (!l_bool) {
      bleep_log::log_error(t.line_number, t.col_number,
                           "Expected bool, got something that is not a bool");
    }
    if (t.type == TOKEN_TYPE::COND_AND && !*l_bool) {
      // short circuiting, if l isn't true then return false before evaluating r
      return false;
    }
    if (t.type == TOKEN_TYPE::COND_OR && *l_bool) {
      // similary, if l is true then return true before evaluating r arm (||)
      return false;
    }

    TokenValue r_val = right->eval(env);
    const auto *r_bool = std::get_if<bool>(&r_val);
    if (!r_bool) {
      bleep_log::log_error(t.line_number, t.col_number,
                           "Expected bool, got something that is not a bool");
    }
    return *r_bool;
  }

  TokenValue r_val = right->eval(env);

  const auto *l_num = std::get_if<double>(&l_val);
  const auto *r_num = std::get_if<double>(&r_val);
  const auto *l_str = std::get_if<std::string>(&l_val);
  const auto *r_str = std::get_if<std::string>(&r_val);
  const auto *l_bool = std::get_if<bool>(&l_val);
  const auto *r_bool = std::get_if<bool>(&r_val);

  std::string op;

  switch (t.type) {
  case TOKEN_TYPE::PLUS:
    op = "PLUS";
    if (l_num && r_num)
      return *l_num + *r_num;
    if (l_str && r_str)
      return *l_str + *r_str;
    if (l_str && r_num)
      return std::format("{}{}", *l_str, *r_num);
    if (l_str && r_bool)
      return std::format("{}{}", *l_str, *r_bool);
    if (l_num && r_str)
      return std::format("{}{}", *l_num, *r_str);
    if (l_bool && r_str)
      return std::format("{}{}", *l_bool, *r_str);
    break;
  case TOKEN_TYPE::MINUS:
    op = "MINUS";
    if (l_num && r_num)
      return *l_num - *r_num;
    break;
  case TOKEN_TYPE::MULTIPLY:
    op = "MULTIPLY";
    if (l_num && r_num)
      return *l_num * *r_num;
    break;
  case TOKEN_TYPE::POWER:
    op = "POWER";
    if (l_num && r_num)
      return std::pow(*l_num, *r_num);
    break;
  case TOKEN_TYPE::DIVIDE:
    op = "DIVIDE";
    // yes that's how you divide by 0 all problems solved
    if (l_num && r_num)
      return *l_num / (*r_num == 0 ? 1 : *r_num);
    break;
  case TOKEN_TYPE::GREATER:
    op = "GREATER";
    if (l_num && r_num)
      return *l_num > *r_num;
    break;
  case TOKEN_TYPE::GREAT_OR_EQUAL:
    op = "GREATER OR EQUAL";
    if (l_num && r_num)
      return *l_num >= *r_num;
    break;
  case TOKEN_TYPE::LESS_OR_EQUAL:
    op = "LESSER OR EQUAL";
    if (l_num && r_num)
      return *l_num <= *r_num;
    break;
  case TOKEN_TYPE::LESSER:
    op = "LESSER";
    if (l_num && r_num)
      return *l_num < *r_num;
    break;
  case TOKEN_TYPE::EQUAL_EQUAL:
    op = "EQUAL_EQUAL";
    if (l_num && r_num)
      return *l_num == *r_num;
    if (l_str && r_str)
      return *l_str == *r_str;
    if (l_bool && r_bool)
      return *l_bool == *r_bool;
    if (std::get_if<std::monostate>(&l_val) &&
        std::get_if<std::monostate>(&r_val))
      return true;
    break;
  case TOKEN_TYPE::NOT_EQUAL:
    op = "NOT_EQUAL";
    if (l_num && r_num)
      return *l_num != *r_num;
    if (l_str && r_str)
      return *l_str != *r_str;
    if (l_bool && r_bool)
      return *l_bool != *r_bool;
    if (std::get_if<std::monostate>(&l_val) &&
        std::get_if<std::monostate>(&r_val))
      return true;
    break;
  // bleep converts double to long in case you do bitwise ops
  case TOKEN_TYPE::BIT_AND:
    op = "BITWISE AND";
    if (l_num && r_num)
      return static_cast<double>(static_cast<long long>(*l_num) &
                                 static_cast<long long>(*r_num));
    break;
  case TOKEN_TYPE::BIT_OR:
    op = "BITWISE OR";
    if (l_num && r_num)
      return static_cast<double>(static_cast<long long>(*l_num) |
                                 static_cast<long long>(*r_num));
    break;
  case TOKEN_TYPE::BIT_XOR:
    op = "BITWISE XOR";
    if (l_num && r_num)
      return static_cast<double>(static_cast<long long>(*l_num) ^
                                 static_cast<long long>(*r_num));
    break;
  default:
    bleep_log::log_error(t.line_number, t.col_number, "Unsupported operator");
  }

  bleep_log::log_error(t.line_number, t.col_number,
                       "Unsupported operands for operator type " + op);
}

TokenValue UnaryExpr::eval(Environment &env) const
{
  TokenValue r_val = right->eval(env);

  const auto *r_num = std::get_if<double>(&r_val);
  const auto *r_bool = std::get_if<bool>(&r_val);

  std::string op;

  switch (t.type) {
  case TOKEN_TYPE::PLUS:
    op = "PLUS";
    if (r_num)
      return +(*r_num);
    break;

  case TOKEN_TYPE::MINUS:
    op = "MINUS";
    if (r_num)
      return -(*r_num);
    break;

  case TOKEN_TYPE::NOT:
    op = "NOT";
    if (r_bool)
      return !(*r_bool);
    break;

  case TOKEN_TYPE::INCREMENT:
    op = "INCREMENT";
    if (r_num)
      return *r_num + 1.0;
    break;

  case TOKEN_TYPE::DECREMENT:
    op = "DECREMENT";
    if (r_num)
      return *r_num - 1.0;
    break;

  default:
    bleep_log::log_error(t.line_number, t.col_number,
                         "Unsupported unary operator");
    return std::monostate{};
  }

  bleep_log::log_error(t.line_number, t.col_number,
                       "Unsupported operand for unary operator " + op);
  return std::monostate{};
}

ScalarExpr::ScalarExpr(Token t) : t(t)
{
}

TokenValue ScalarExpr::eval(Environment &env) const
{
  return env.scalar_lookup(std::get<std::string>(t.value), t.line_number,
                           t.col_number);
}

IndexOf::IndexOf(std::unique_ptr<Expr> target, std::unique_ptr<Expr> index)
    : target(std::move(target)), index(std::move(index))
{
}

TokenValue IndexOf::eval(Environment &env) const
{
  TokenValue idx = index->eval(env);
  const auto *i_dbl = std::get_if<double>(&idx);
  if (!i_dbl) {
    bleep_log::log_error(0, 0,
                         "expected number inside []\nFIXME: THIS ERROR DOES "
                         "NOT HAVE LINE NUMBERS!");
  }

  // check if str
  TokenValue t = target->eval(env);
  const auto *t_str = std::get_if<std::string>(&t);
  if (t_str) {
    // this is a joke
    size_t idx_i = static_cast<size_t>(std::abs(*i_dbl));
    if (idx_i < t_str->size()) {
      return std::string(1, (*t_str)[idx_i]);
    } else {
      bleep_log::log_error(0, 0,
                           "string index out of bounds\nFIXME: THIS ERROR DOES "
                           "NOT HAVE LINE NUMBERS!");
    }
  }
}

ArrayLiteral::ArrayLiteral(std::vector<std::unique_ptr<Expr>> values,
                           SourceLoc loc, TOKEN_TYPE t)
    : values(std::move(values)), loc(loc), arr_type(t)
{
}

TokenValue ArrayLiteral::eval(Environment &env) const
{
  if (values.empty()) {
    if (arr_type == TOKEN_TYPE::NUM)
      return std::vector<double>{};
    if (arr_type == TOKEN_TYPE::STR)
      return std::vector<std::string>{};
    bleep_log::log_error(loc.line, loc.col,
                         "interesting error, should not have happened");
  }

  auto first = values[0]->eval(env);

  if (std::holds_alternative<double>(first)) {
    if (arr_type == TOKEN_TYPE::STR) {
      bleep_log::log_error(loc.line, loc.col, "expected string array");
    }
    std::vector<double> num_arr;
    num_arr.push_back(std::get<double>(first));
    for (size_t i{1}; i < values.size(); i++) {
      auto n = values[i]->eval(env);
      if (!std::holds_alternative<double>(n)) {
        bleep_log::log_error(loc.line, loc.col,
                             "mixed types not allowed in arrays");
      }
      num_arr.push_back(std::get<double>(n));
    }
    return num_arr;
  }

  if (std::holds_alternative<std::string>(first)) {
    if (arr_type == TOKEN_TYPE::NUM) {
      bleep_log::log_error(loc.line, loc.col, "expected number array");
    }
    std::vector<std::string> str_arr;
    str_arr.push_back(std::move(std::get<std::string>(first)));
    for (size_t i{1}; i < values.size(); i++) {
      auto n = values[i]->eval(env);
      if (!std::holds_alternative<std::string>(n)) {
        bleep_log::log_error(loc.line, loc.col,
                             "mixed types not allowed in arrays");
      }
      str_arr.push_back(std::move(std::get<std::string>(n)));
    }
    return str_arr;
  }

  bleep_log::log_error(loc.line, loc.col, "unsupported type to form an array");
}
