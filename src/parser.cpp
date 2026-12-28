#include "parser.hpp"
#include "expression.hpp"
#include "logger.hpp"
#include "token.hpp"
#include <cstdlib>
#include <iostream>
#include <memory>
#include <variant>
Parser::Parser(std::vector<Token> tokens) : tokens(tokens)
{
}

int Parser::get_precedence(const Token &tk)
{
  switch (tk.type) {
  // case TOKEN_TYPE::EQUAL:
  //   return 10;
  case TOKEN_TYPE::COND_OR:
    return 20;
  case TOKEN_TYPE::COND_AND:
    return 30;
  case TOKEN_TYPE::BIT_OR:
    return 40;
  case TOKEN_TYPE::BIT_XOR:
    return 50;
  case TOKEN_TYPE::BIT_AND:
    return 60;
  case TOKEN_TYPE::EQUAL_EQUAL:
  case TOKEN_TYPE::NOT_EQUAL:
    return 70;
  case TOKEN_TYPE::GREATER:
  case TOKEN_TYPE::LESSER:
  case TOKEN_TYPE::GREAT_OR_EQUAL:
  case TOKEN_TYPE::LESS_OR_EQUAL:
    return 80;
  case TOKEN_TYPE::PLUS:
  case TOKEN_TYPE::MINUS:
    return 90;
  case TOKEN_TYPE::MULTIPLY:
  case TOKEN_TYPE::DIVIDE:
    return 100;
  case TOKEN_TYPE::POWER:
    return 120;
  case TOKEN_TYPE::LEFT_PAREN:
  case TOKEN_TYPE::LEFT_BRAKET:
  case TOKEN_TYPE::DOT:
    return 130;
  default:
    return -1;
  }
}

bool Parser::is_binary(const Token &tk)
{
  switch (tk.type) {
  case PLUS:
  case MINUS:
  case DIVIDE:
  case MULTIPLY:
  case POWER:
  case COND_AND:
  case COND_OR:
  case GREATER:
  case LESSER:
  case GREAT_OR_EQUAL:
  case LESS_OR_EQUAL:
  // case EQUAL:
  case EQUAL_EQUAL:
  case NOT_EQUAL:
  case BIT_AND:
  case BIT_OR:
  case BIT_XOR:
  case DOT:
  case COMMA:
    return true;
  default:
    return false;
  }
}

bool Parser::is_right_associative(const Token &tk)
{
  switch (tk.type) {
  // case EQUAL:
  case POWER:
    return true;
  default:
    return false;
  }
}

std::unique_ptr<Expr> Parser::do_expr_prefix(const Token &tk)
{
  if (tk.type == TOKEN_TYPE::NUMBER) {
    return std::make_unique<TokenValuExpr>(std::get<double>(tk.value));
  } else if (tk.type == TOKEN_TYPE::STRING) {
    return std::make_unique<TokenValuExpr>(std::get<std::string>(tk.value));
  } else if (tk.type == TOKEN_TYPE::TRUE || tk.type == TOKEN_TYPE::FALSE) {
    // need to do tk.type ==  TOKEN_TYPE::TRUE because the lexer does not store
    // boolean values of true and false :P
    return std::make_unique<TokenValuExpr>(tk.type == TOKEN_TYPE::TRUE);
  } else if (tk.type == TOKEN_TYPE::MINUS || tk.type == TOKEN_TYPE::NOT ||
             tk.type == TOKEN_TYPE::INCREMENT ||
             tk.type == TOKEN_TYPE::DECREMENT || tk.type == TOKEN_TYPE::PLUS) {
    return std::make_unique<UnaryExpr>(tk, do_expression(110));
  } else if (tk.type == TOKEN_TYPE::LEFT_PAREN) {
    auto expr = do_expression(0);
    if (peek().type != TOKEN_TYPE::RIGHT_PAREN) {
      bleep_log::log_error(tk.line_number, tk.col_number,
                           "Non-terminated left parenthesis");
    }
    // consume the )
    advance();
    return expr;
  } else if (tk.type == TOKEN_TYPE::IDENTIFIER) {
    return std::make_unique<ScalarExpr>(std::move(tk));
  } else {
    bleep_log::log_error(tk.line_number, tk.col_number,
                         "Invalid first token for expression");
  }
}

std::unique_ptr<Expr> Parser::do_expr_infix(std::unique_ptr<Expr> left,
                                            Token op, int next_floor)
{
  if (is_binary(op)) {
    auto right = do_expression(next_floor);
    return std::make_unique<BinaryExpr>(std::move(left), op, std::move(right));
  }
  if (op.type == TOKEN_TYPE::LEFT_PAREN) {
    bleep_log::log_error(op.line_number, op.col_number,
                         "TODO: Function calls!");
    // std::vector<std::unique_ptr<Expr>> args;
    // if (peek().type != TOKEN_TYPE::RIGHT_PAREN) {
    //   while (true) {
    //     args.push_back(do_expression(0));
    //     if (peek().type == TOKEN_TYPE::COMMA) {
    //       advance();
    //     } else {
    //       break;
    //     }
    //   }
    // }
    // if (peek().type != TOKEN_TYPE::RIGHT_PAREN) {
    //   bleep_log::log_error(peek().line_number, peek().col_number,
    //                        "Expected ')' after arguments");
    // }
  } else {
    bleep_log::log_error(op.line_number, op.col_number,
                         "Invalid first token for binary expression " +
                             std::string(op.view));
  }
}

std::unique_ptr<Expr> Parser::do_expression(int floor)
{
  Token tk = advance();
  auto left = do_expr_prefix(tk);

  while (get_precedence(peek()) > floor) {
    Token op = advance();
    int next_floor = get_precedence(op);
    if (is_right_associative(op)) {
      next_floor = next_floor - 1;
    }
    left = do_expr_infix(std::move(left), op, next_floor);
  }

  return left;
}

// it is always 'print <expression>'
// my grammar or something
void Parser::do_print()
{
  auto expr = do_expression();
  std::cout << expr->eval(env);
}

// 'exit <expression>'
void Parser::do_exit()
{
  const auto &exit = advance();
  auto expr = do_expression();
  auto number = (expr->eval(env));
  if (std::holds_alternative<double>(number)) {
    std::exit(static_cast<unsigned char>(std::get<double>(number)));
  } else {
    bleep_log::log_error(exit.line_number, exit.col_number,
                         "exit expects a number");
  }
}

// var|const <identifer> = <expression>
void Parser::do_scalar_declaration(bool is_immutable)
{
  const auto &sym = peek();
  if (sym.type != TOKEN_TYPE::IDENTIFIER) {
    bleep_log::log_error(sym.line_number, sym.col_number,
                         "Expected identifier");
  }
  if (peek(1).type != TOKEN_TYPE::EQUAL) {
    bleep_log::log_error(sym.line_number, sym.col_number, "Expected '='");
  }
  advance();
  advance();
  auto expr = do_expression();
  env.variable_create(std::get<std::string>(sym.value), expr->eval(env),
                      !is_immutable, sym.line_number, sym.col_number);
}

// <identifier> = <expression>
void Parser::do_assignment()
{
  const auto &sym = peek();
  advance(); // consume sym
  advance(); // consume '='
  // peek().print_token();
  auto rhs = do_expression();
  env.variable_modify(std::get<std::string>(sym.value), rhs->eval(env),
                      sym.line_number, sym.col_number);
}

void Parser::do_parsing()
{
  while (peek().type != TOKEN_TYPE::END_OF_FILE) {
    switch (peek().type) {
    case TOKEN_TYPE::EXIT:
      do_exit();
      break;
    case TOKEN_TYPE::PRINT:
      advance();
      do_print();
      break;
    case TOKEN_TYPE::VAR:
      advance();
      do_scalar_declaration(false);
      break;
    case TOKEN_TYPE::CONST:
      advance();
      do_scalar_declaration(true);
      break;
    case TOKEN_TYPE::IDENTIFIER:
      if (peek(1).type == TOKEN_TYPE::EQUAL) {
        do_assignment();
        break;
      } else {
        bleep_log::log_error(peek().line_number, peek().col_number,
                             "unexpected identifier " +
                                 std::string(peek().view));
      }
    default:
      bleep_log::log_error(peek().line_number, peek().col_number,
                           "invalid token " + std::string(peek().view));
      break;
    }
  }
}

inline const Token &Parser::peek(size_t offset) const
{
  return (crnt_token + offset < tokens.size()) ? tokens[crnt_token + offset]
                                               : tokens.back();
}

const Token &Parser::advance()
{
  const Token &current = tokens[crnt_token];
  if (crnt_token + 1 < tokens.size())
    ++crnt_token;
  return current;
}
