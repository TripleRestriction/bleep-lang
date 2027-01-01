#include "expression.hpp"
#include "environment.hpp"
#include "logger.hpp"
#include "sourceloc.hpp"
#include "statement.hpp"
#include "token.hpp"
#include <cmath>
#include <sstream>
#include <string>
#include <variant>

const TokenValue *Expr::eval_ref(Environment &) const
{
  return nullptr;
}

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

static std::string to_string(const TokenValue &val)
{
  std::ostringstream oss;
  oss << val;
  return oss.str();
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
  const auto *l_num_arr = std::get_if<std::vector<double>>(&l_val);
  const auto *l_str_arr = std::get_if<std::vector<std::string>>(&l_val);
  const auto *r_num_arr = std::get_if<std::vector<double>>(&r_val);
  const auto *r_str_arr = std::get_if<std::vector<std::string>>(&r_val);

  std::string op;

  switch (t.type) {
  case TOKEN_TYPE::PLUS:
    op = "PLUS";
    if (l_num && r_num)
      return *l_num + *r_num;
    if (l_str && r_str)
      return *l_str + *r_str;
    if (l_str)
      return *l_str + to_string(r_val);
    if (r_str)
      return to_string(l_val) + *r_str;
    if (l_num_arr && r_num_arr) {
      auto res = *l_num_arr;
      res.insert(res.end(), r_num_arr->begin(), r_num_arr->end());
      return res;
    }
    if (l_str_arr && r_str_arr) {
      auto res = *l_str_arr;
      res.insert(res.end(), r_str_arr->begin(), r_str_arr->end());
      return res;
    }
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
  case TOKEN_TYPE::MODULO:
    op = "MODULO";
    if (l_num && r_num)
      return std::fmod(*l_num, (*r_num == 0 ? 1 : *r_num));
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
    bleep_log::log_error(t.line_number, t.col_number, "invalid operator");
  }

  bleep_log::log_error(t.line_number, t.col_number,
                       "invalid operands for operator type " + op);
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
  case TOKEN_TYPE::DECREMENT: {
    op = (t.type == TOKEN_TYPE::INCREMENT) ? "INCREMENT" : "DECREMENT";
    const auto *scalar = dynamic_cast<const ScalarExpr *>(right.get());
    if (!scalar) {
      bleep_log::log_error(t.line_number, t.col_number,
                           "operand of " + op + " must be a variable");
      return std::monostate{};
    }
    if (r_num) {
      double updated = *r_num + (t.type == TOKEN_TYPE::INCREMENT ? 1.0 : -1.0);
      env.binding_modify(std::get<std::string>(scalar->t.value), updated,
                         t.line_number, t.col_number);
      return updated;
    }
    break;
  }

  default:
    bleep_log::log_error(t.line_number, t.col_number, "invalid unary operator");
    return std::monostate{};
  }

  bleep_log::log_error(t.line_number, t.col_number,
                       "invalid operand for unary operator " + op);
  return std::monostate{};
}

ScalarExpr::ScalarExpr(Token t) : t(t)
{
}

TokenValue ScalarExpr::eval(Environment &env) const
{
  return env.binding_lookup(std::get<std::string>(t.value), t.line_number,
                            t.col_number);
}

const TokenValue *ScalarExpr::eval_ref(Environment &env) const
{
  return &env.binding_lookup(std::get<std::string>(t.value), t.line_number,
                             t.col_number);
}

IndexOf::IndexOf(std::unique_ptr<Expr> target, std::unique_ptr<Expr> index,
                 SourceLoc loc)
    : target(std::move(target)), index(std::move(index)), loc(loc)
{
}

TokenValue IndexOf::eval(Environment &env) const
{
  TokenValue idx = index->eval(env);
  const auto *i_dbl = std::get_if<double>(&idx);
  if (!i_dbl) {
    bleep_log::log_error(loc.line, loc.col, "expected number inside []\n");
  }

  // check if str
  TokenValue t = target->eval(env);
  const auto *t_str = std::get_if<std::string>(&t);
  const auto *t_arr_num = std::get_if<std::vector<double>>(&t);
  const auto *t_arr_str = std::get_if<std::vector<std::string>>(&t);
  size_t idx_i = static_cast<size_t>(std::abs(*i_dbl));
  if (t_str) {
    // this is a joke
    if (idx_i < t_str->size()) {
      return std::string(1, (*t_str)[idx_i]);
    } else {
      bleep_log::log_error(loc.line, loc.col, "string index out of bounds\n");
    }
  }
  if (t_arr_num) {
    if (idx_i < t_arr_num->size()) {
      return static_cast<double>((*t_arr_num)[idx_i]);
    } else {

      bleep_log::log_error(loc.line, loc.col, "array index out of bounds\n");
    }
  }
  if (t_arr_str) {
    if (idx_i < t_arr_str->size()) {
      return (*t_arr_str)[idx_i];
    } else {

      bleep_log::log_error(loc.line, loc.col, "array index out of bounds\n");
    }
  }
  bleep_log::log_error(loc.line, loc.col, "invalid type for indexing");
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
    bleep_log::log_error(
        loc.line, loc.col,
        "creating empty arrays without binding a variable is invalid");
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

  bleep_log::log_error(loc.line, loc.col, "invalid type to form an array");
}

CallExpr::CallExpr(std::string name, std::vector<std::unique_ptr<Expr>> args,
                   SourceLoc loc)
    : func_name(name), args(std::move(args)), loc(loc)
{
}

TokenValue CallExpr::eval(Environment &env) const
{
  const FunctionDeclrStmt *f = env.func_lookup(func_name, loc.line, loc.col);
  if (args.size() != f->params.size()) {
    bleep_log::log_error(loc.line, loc.col,
                         "mismatch in expected argument count");
  }
  std::vector<TokenValue> arg_vals;
  arg_vals.reserve(args.size());
  for (const auto &arg : args) {
    arg_vals.push_back(arg->eval(env));
  }
  size_t saved = env.frame_count();
  env.create_frame();
  for (size_t i = 0; i < f->params.size(); i++) {
    env.binding_create(f->params[i], std::move(arg_vals[i]), true, loc.line,
                       loc.col);
  }
  TokenValue result = 0.0;
  try {
    f->block->execute(env);
  } catch (TokenValue &val) {
    result = std::move(val);
  }
  while (env.frame_count() > saved) {
    env.delete_crnt_frame(loc.line, loc.col);
  }
  return result;
}
