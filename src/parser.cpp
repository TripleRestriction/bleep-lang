#include "parser.hpp"
#include "expression.hpp"
#include "logger.hpp"
#include "statement.hpp"
#include "token.hpp"
#include <cstdlib>
#include <memory>
#include <utility>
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
  } else if (tk.type == TOKEN_TYPE::LEFT_BRAKET) {
    // for arrays
    std::vector<std::unique_ptr<Expr>> expressions;
    auto type = peek().type;
    auto crnttype = type;
    while (peek(1).type == TOKEN_TYPE::COMMA) {
      auto expr = do_expression();
      advance();
      crnttype = peek().type;
      if (crnttype != type) {
        bleep_log::log_error(tk.line_number, tk.col_number,
                             "mixed type arrays not supported");
      }
      expressions.push_back(std::move(expr));
    }

    // push the remaining expression
    crnttype = peek().type;
    auto expr = do_expression();
    if (peek().type != TOKEN_TYPE::RIGHT_BRAKET) {
      bleep_log::log_error(tk.line_number, tk.col_number, "expected ]");
    }
    advance();
    if (crnttype != type) {
      bleep_log::log_error(tk.line_number, tk.col_number,
                           "mixed type arrays not supported");
    }
    expressions.push_back(std::move(expr));
    return std::make_unique<ArrayLiteral>(
        std::move(expressions), SourceLoc{tk.line_number, tk.col_number}, type);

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
                         "Invalid first token for expression " +
                             std::string(tk.view));
  }
}

std::unique_ptr<Expr> Parser::do_expr_infix(std::unique_ptr<Expr> left,
                                            Token op, int next_floor)
{
  if (is_binary(op)) {
    auto right = do_expression(next_floor);
    return std::make_unique<BinaryExpr>(std::move(left), op, std::move(right));
  }
  if (op.type == TOKEN_TYPE::LEFT_BRAKET) {
    auto expr = do_expression();
    if (advance().type != TOKEN_TYPE::RIGHT_BRAKET) // eat ]
    {
      bleep_log::log_error(op.line_number, op.col_number, "Expected ]");
    }
    return std::make_unique<IndexOf>(std::move(left), std::move(expr));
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
// TODO: send line and column struct for error messages
std::unique_ptr<Stmt> Parser::do_print()
{
  return std::make_unique<PrintStmt>(do_expression());
}

// 'exit <expression>'
std::unique_ptr<Stmt> Parser::do_exit()
{
  const auto &exit = advance();
  return std::make_unique<ExitStmt>(
      SourceLoc{exit.line_number, exit.col_number}, do_expression());
}

// c1: var|const <identifier> = <expression>
// c2: var|const num|str array <id> = [expr1, expr2, expr3]
std::unique_ptr<Stmt> Parser::do_binding(bool is_immutable)
{
  // c1 for arrays
  if (peek().type == TOKEN_TYPE::NUM || peek().type == TOKEN_TYPE::STR) {
    auto &type = advance();
  }
  // c2 for scalars
  const auto &sym = peek();
  if (sym.type != TOKEN_TYPE::IDENTIFIER) {
    bleep_log::log_error(sym.line_number, sym.col_number,
                         "Expected identifier");
  }
  peek(1).print_token();
  if (peek(1).type != TOKEN_TYPE::EQUAL) {
    bleep_log::log_error(sym.line_number, sym.col_number, "Expected '='");
  }
  advance();
  advance();
  return std::make_unique<BindingDeclrStmt>(
      SourceLoc{sym.line_number, sym.col_number}, do_expression(), is_immutable,
      std::get<std::string>(sym.value));
}

// c1: <identifier> = <expression>
// c2: id[expr] = expr
std::unique_ptr<Stmt> Parser::do_assignment()
{
  const auto &sym = peek();
  advance(); // consume sym
  // doing c2
  if (peek().type == TOKEN_TYPE::LEFT_BRAKET) {
    advance(); // consume [
    auto idx = do_expression();
    if (advance().type != TOKEN_TYPE::RIGHT_BRAKET) // consume ]
    {
      bleep_log::log_error(sym.line_number, sym.col_number, "expected ]");
    }
    if (advance().type != TOKEN_TYPE::EQUAL) {
      bleep_log::log_error(sym.line_number, sym.col_number, "expected =");
    }

    return std::make_unique<AssignmentStmt>(
        SourceLoc{sym.line_number, sym.col_number}, do_expression(),
        std::get<std::string>(sym.value), std::move(idx));
  }
  // doing c1
  advance(); // consume '='
  return std::make_unique<AssignmentStmt>(
      SourceLoc{sym.line_number, sym.col_number}, do_expression(),
      std::get<std::string>(sym.value));
}

// while <expression> {block}
std::unique_ptr<Stmt> Parser::do_while()
{
  const auto &sym = advance();
  auto expr = do_expression();
  if (peek().type != TOKEN_TYPE::LEFT_BRACE) {
    bleep_log::log_error(sym.line_number, sym.col_number,
                         "expected { for the body of while loop");
  }
  advance();
  auto block = parse_until(TOKEN_TYPE::RIGHT_BRACE);
  auto block_stmt = std::make_unique<BlockStmt>(
      SourceLoc{sym.line_number, sym.col_number}, std::move(block));
  return std::make_unique<WhileStmt>(
      std::move(expr), std::move(block_stmt),
      SourceLoc{sym.line_number, sym.col_number});
}

// 'if <expression> {then block} else{else block}'
std::unique_ptr<Stmt> Parser::do_if()
{
  const auto &iftoken = advance();
  auto expr = do_expression();
  if (peek().type != TOKEN_TYPE::LEFT_BRACE) {
    bleep_log::log_error(iftoken.line_number, iftoken.col_number,
                         "expected { for the body of if statement");
  }
  advance();
  auto then_block = parse_until(TOKEN_TYPE::RIGHT_BRACE);
  auto then_block_stmt = std::make_unique<BlockStmt>(
      SourceLoc{iftoken.line_number, iftoken.col_number},
      std::move(then_block));

  if (peek().type == TOKEN_TYPE::ELSE) {

    const auto &elsetoken = advance();
    if (peek().type != TOKEN_TYPE::LEFT_BRACE) {
      bleep_log::log_error(iftoken.line_number, iftoken.col_number,
                           "expected { for the body of else statement");
    }
    advance();
    auto else_block = parse_until(TOKEN_TYPE::RIGHT_BRACE);
    auto else_block_stmt = std::make_unique<BlockStmt>(
        SourceLoc{elsetoken.line_number, elsetoken.col_number},
        std::move(else_block));
    return std::make_unique<IfStmt>(
        std::move(expr), std::move(then_block_stmt), std::move(else_block_stmt),
        SourceLoc{iftoken.line_number, iftoken.col_number});
  }
  return std::make_unique<IfStmt>(
      std::move(expr), std::move(then_block_stmt), nullptr,
      SourceLoc{iftoken.line_number, iftoken.col_number});
}

std::vector<std::unique_ptr<Stmt>> Parser::parse_until(TOKEN_TYPE until)
{
  std::vector<std::unique_ptr<Stmt>> statements;
  while (peek().type != until && peek().type != TOKEN_TYPE::END_OF_FILE) {
    switch (peek().type) {
    case TOKEN_TYPE::EXIT:
      statements.push_back(do_exit());
      break;
    case TOKEN_TYPE::PRINT:
      advance();
      statements.push_back(do_print());
      break;
    case TOKEN_TYPE::WHILE:
      statements.push_back(do_while());
      break;
    case TOKEN_TYPE::IF:
      statements.push_back(do_if());
      break;
    case TOKEN_TYPE::VAR:
      advance();
      statements.push_back(do_binding(false));
      break;
    case TOKEN_TYPE::CONST:
      advance();
      statements.push_back(do_binding(true));
      break;
    case TOKEN_TYPE::IDENTIFIER:
      if (peek(1).type == TOKEN_TYPE::EQUAL ||
          peek(1).type == TOKEN_TYPE::LEFT_BRAKET) {
        statements.push_back(do_assignment());
      } else {
        bleep_log::log_error(peek().line_number, peek().col_number,
                             "unexpected identifier " +
                                 std::string(peek().view));
      }
      break;
    default:
      bleep_log::log_error(peek().line_number, peek().col_number,
                           "invalid token " + std::string(peek().view));
      break;
    }
  }
  if (advance().type != until) {
    bleep_log::log_error(peek().line_number, peek().col_number,
                         "did not find expected token ");
  }
  return statements;
}

void Parser::do_parsing()
{
  std::vector<std::unique_ptr<Stmt>> statements = parse_until(
      TOKEN_TYPE::END_OF_FILE);
  for (auto &s : statements) {
    s->execute(env);
  }
}

const Token &Parser::peek(size_t offset) const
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
