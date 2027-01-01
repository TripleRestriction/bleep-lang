#ifndef PARSER_CLASS_HPP
#define PARSER_CLASS_HPP
#include "environment.hpp"
#include "expression.hpp"
#include "statement.hpp"
#include "token.hpp"
#include <memory>
#include <vector>

class Parser
{
  int func_depth = 0;
  int loop_depth = 0;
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
  std::vector<std::unique_ptr<Stmt>> parse_until(TOKEN_TYPE until);

  // statements
  std::unique_ptr<Stmt> do_print();
  std::unique_ptr<Stmt> do_exit();
  std::unique_ptr<Stmt> do_if();
  std::unique_ptr<Stmt> do_assignment();
  std::unique_ptr<Stmt> do_while();
  std::unique_ptr<Stmt> do_binding(bool is_immutable);
  std::unique_ptr<Stmt> do_input();
  std::unique_ptr<Stmt> do_func_declr();
  std::unique_ptr<Stmt> do_expr();
  std::unique_ptr<Stmt> do_ret();
  std::unique_ptr<Stmt> do_break();
  std::unique_ptr<Stmt> do_continue();

public:
  Parser(std::vector<Token> tokens);
  void do_parsing();
};
#endif
