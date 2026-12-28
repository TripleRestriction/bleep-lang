#ifndef EXPRESSION_CLASS_HPP
#define EXPRESSION_CLASS_HPP
#include "token.hpp"
#include <memory>
struct Expr {
  virtual ~Expr() = default;
  virtual TokenValue eval() const = 0;
};
// left + right, left - right etc
struct BinaryExpr : Expr {
  Token t;
  std::unique_ptr<Expr> left;
  std::unique_ptr<Expr> right;
  BinaryExpr(std::unique_ptr<Expr> l, Token t, std::unique_ptr<Expr> r);
  TokenValue eval() const override;
};

struct UnaryExpr : Expr {
  Token t;
  std::unique_ptr<Expr> right;
  UnaryExpr(Token t, std::unique_ptr<Expr> r);
  TokenValue eval() const;
};

// a single value
struct TokenValuExpr : Expr {
  TokenValue value;
  TokenValuExpr(TokenValue value);
  TokenValue eval() const;
};
#endif
