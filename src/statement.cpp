#include "statement.hpp"
#include "environment.hpp"
#include "expression.hpp"
#include "logger.hpp"
#include "token.hpp"
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include <utility>
#include <variant>
PrintStmt::PrintStmt(std::unique_ptr<Expr> expr) : expr(std::move(expr))
{
}

void PrintStmt::execute(Environment &env)
{
  std::cout << expr->eval(env);
}

WhileStmt::WhileStmt(std::unique_ptr<Expr> expr,
                     std::unique_ptr<BlockStmt> block, SourceLoc loc)
    : expr(std::move(expr)), block(std::move(block)), loc(loc)
{
}

void WhileStmt::execute(Environment &env)
{
  while (true) {
    TokenValue condition = expr->eval(env);
    const auto *cond_bool = std::get_if<bool>(&condition);
    if (!cond_bool) {
      bleep_log::log_error(loc.line, loc.col, "while expects a bool");
    }
    if (!*cond_bool) {
      break;
    }

    size_t saved = env.frame_count();
    try {
      block->execute(env);
    } catch (const ContinueSignal &) {
      while (env.frame_count() > saved) {
        env.delete_crnt_frame(loc.line, loc.col);
      }
      continue;
    } catch (const BreakSignal &) {
      while (env.frame_count() > saved) {
        env.delete_crnt_frame(loc.line, loc.col);
      }
      break;
    }
  }
}

BindingDeclrStmt::BindingDeclrStmt(SourceLoc loc, std::unique_ptr<Expr> expr,
                                   bool is_immutable, std::string id)
    : expr(std::move(expr)), is_immutable(is_immutable), id(id), loc(loc)
{
}

void BindingDeclrStmt::execute(Environment &env)
{
  env.binding_create(id, expr->eval(env), !is_immutable, loc.line, loc.col);
}

ExitStmt::ExitStmt(SourceLoc loc, std::unique_ptr<Expr> expr)
    : expr(std::move(expr)), loc(loc)
{
}

void ExitStmt::execute(Environment &env)
{
  auto number = (expr->eval(env));
  if (std::holds_alternative<double>(number)) {
    std::exit(static_cast<unsigned char>(std::get<double>(number)));
  } else {
    bleep_log::log_error(loc.line, loc.col, "exit expects a number");
  }
}

AssignmentStmt::AssignmentStmt(SourceLoc loc, std::unique_ptr<Expr> expr,
                               std::string id,
                               std::vector<std::unique_ptr<Expr>> indices)
    : expr(std::move(expr)), id(id), loc(loc), indices(std::move(indices))
{
}

void AssignmentStmt::execute(Environment &env)
{
  std::vector<size_t> eval_indices;
  eval_indices.reserve(indices.size());

  for (const auto &idx_expr : indices) {
    TokenValue idx_val = idx_expr->eval(env);
    const auto *i_dbl = std::get_if<double>(&idx_val);
    if (!i_dbl) {
      bleep_log::log_error(loc.line, loc.col, "expected number inside []");
    }
    eval_indices.push_back(static_cast<size_t>(std::abs(*i_dbl)));
  }

  env.binding_modify(id, expr->eval(env), loc.line, loc.col, eval_indices);
}

BlockStmt::BlockStmt(SourceLoc loc,
                     std::vector<std::unique_ptr<Stmt>> statements)
    : statements(std::move(statements)), loc(loc)
{
}

void BlockStmt::execute(Environment &env)
{
  env.create_frame();
  for (auto &s : statements) {
    s->execute(env);
  }
  env.delete_crnt_frame(loc.line, loc.col);
}

IfStmt::IfStmt(std::unique_ptr<Expr> expr,
               std::unique_ptr<BlockStmt> then_block,
               std::unique_ptr<BlockStmt> else_block, SourceLoc loc)
    : expr(std::move(expr)), then_block(std::move(then_block)),
      else_block(std::move(else_block)), loc(loc)
{
}

void IfStmt::execute(Environment &env)
{
  TokenValue condition = expr->eval(env);
  const auto *cond_bool = std::get_if<bool>(&condition);
  if (cond_bool) {
    if (*cond_bool) {
      then_block->execute(env);
    } else if (else_block != nullptr) {
      else_block->execute(env);
    }
  } else {
    bleep_log::log_error(
        loc.line, loc.col,
        "If statement expected bool, got something that is not a bool");
  }
}

FunctionDeclrStmt::FunctionDeclrStmt(std::string name,
                                     std::vector<std::string> params,
                                     std::unique_ptr<BlockStmt> block,
                                     SourceLoc loc)
    : func_name(std::move(name)), params(std::move(params)),
      block(std::move(block)), loc(loc)
{
}

void FunctionDeclrStmt::execute(Environment &env)
{
  env.func_create(func_name, this, loc.line, loc.col);
}

ExprStmt::ExprStmt(std::unique_ptr<Expr> expr) : expr(std::move(expr))
{
}

void ExprStmt::execute(Environment &env)
{
  expr->eval(env);
}

RetStmt::RetStmt(std::unique_ptr<Expr> expr) : expr(std::move(expr))
{
}

void RetStmt::execute(Environment &env)
{
  if (expr == nullptr) {
    throw TokenValue{std::monostate{}};
  }
  throw expr->eval(env);
}

void ContinueStmt::execute(Environment &)
{
  throw ContinueSignal{};
}

void BreakStmt::execute(Environment &)
{
  throw BreakSignal{};
}
