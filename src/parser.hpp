#ifndef PARSER_CLASS_HPP
#define PARSER_CLASS_HPP
#include "environment.hpp"
#include "expression.hpp"
#include "token.hpp"
#include <memory>
#include <vector>
class Parser
{
  std::vector<Token> tokens;
  int get_precedence(const Token &tk);
  inline const Token &peek(size_t offset = 0) const;
  const Token &advance();
  size_t crnt_token{0};
  std::unique_ptr<Expr> do_expression(int floor = 0);
  std::unique_ptr<Expr> do_expr_prefix(const Token &tk);
  std::unique_ptr<Expr> do_expr_infix(std::unique_ptr<Expr> left, Token op,
                                      int next_floor);
  bool is_right_associative(const Token &tk);
  bool is_binary(const Token &tk);
  Environment env;

  // statements
  void do_print();
  void do_exit();
  void do_assignment();

  // calling it a scalar because 'variable' is misleading when it can be a const
  void do_scalar_declaration(bool is_immutable);

public:
  Parser(std::vector<Token> tokens);
  void do_parsing();
};
#endif
