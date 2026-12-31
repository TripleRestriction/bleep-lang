#ifndef EXPRESSION_CLASS_HPP
#define EXPRESSION_CLASS_HPP
#include "environment.hpp"
#include "sourceloc.hpp"
#include "token.hpp"
#include <memory>
struct Expr {
  virtual ~Expr() = default;
  virtual TokenValue eval(Environment &env) const = 0;
  virtual const TokenValue *eval_ref(Environment &env) const;
};
// left + right, left - right etc
struct BinaryExpr : Expr {
  Token t;
  std::unique_ptr<Expr> left;
  std::unique_ptr<Expr> right;
  BinaryExpr(std::unique_ptr<Expr> l, Token t, std::unique_ptr<Expr> r);
  TokenValue eval(Environment &env) const override;
};

struct UnaryExpr : Expr {
  Token t;
  std::unique_ptr<Expr> right;
  UnaryExpr(Token t, std::unique_ptr<Expr> r);
  TokenValue eval(Environment &env) const override;
};

// a single value
struct TokenValuExpr : Expr {
  TokenValue value;
  TokenValuExpr(TokenValue value);
  TokenValue eval(Environment &env) const override;
};

struct ScalarExpr : Expr {
  Token t;
  ScalarExpr(Token t);
  // retrives value from the symbol table
  TokenValue eval(Environment &env) const override;
  const TokenValue *eval_ref(Environment &) const override;
};

// array[x]
struct IndexOf : Expr {
  std::unique_ptr<Expr> target;
  std::unique_ptr<Expr> index;
  SourceLoc loc;
  IndexOf(std::unique_ptr<Expr> target, std::unique_ptr<Expr> index,
          SourceLoc loc);
  TokenValue eval(Environment &env) const override;
};

// [expr1, expr2, expr3, expr4...]
struct ArrayLiteral : Expr {
  std::vector<std::unique_ptr<Expr>> values;
  SourceLoc loc;
  TOKEN_TYPE arr_type;
  ArrayLiteral(std::vector<std::unique_ptr<Expr>> values, SourceLoc loc,
               TOKEN_TYPE t);
  TokenValue eval(Environment &env) const override;
};

struct CallExpr : Expr {
  std::string func_name;
  std::vector<std::unique_ptr<Expr>> args;
  SourceLoc loc;
  CallExpr(std::string name, std::vector<std::unique_ptr<Expr>> args,
           SourceLoc loc);
  TokenValue eval(Environment &env) const override;
};
#endif
