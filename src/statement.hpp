#ifndef STATMENT_CLASS_HPP
#define STATMENT_CLASS_HPP
#include "environment.hpp"
#include "expression.hpp"
#include "sourceloc.hpp"
#include <memory>
#include <string>
struct Stmt {
  // SourceLoc loc;
  virtual ~Stmt() = default;
  virtual void execute(Environment &env) = 0;
};

// print <expression>
struct PrintStmt : Stmt {
  std::unique_ptr<Expr> expr;
  PrintStmt(std::unique_ptr<Expr> expr);
  void execute(Environment &env) override;
};

// {stmt1\n stmt2\n stmt3\n}
struct BlockStmt : Stmt {
  std::vector<std::unique_ptr<Stmt>> statements;
  SourceLoc loc;
  BlockStmt(SourceLoc loc, std::vector<std::unique_ptr<Stmt>> statements);
  void execute(Environment &env) override;
};

// if <expression> {then block} else {else block}
struct IfStmt : Stmt {
  std::unique_ptr<Expr> expr;
  std::unique_ptr<BlockStmt> then_block;
  std::unique_ptr<BlockStmt> else_block;
  SourceLoc loc;
  IfStmt(std::unique_ptr<Expr> expr, std::unique_ptr<BlockStmt> then_block,
         std::unique_ptr<BlockStmt> else_block, SourceLoc loc);
  void execute(Environment &env) override;
};

// while <expression> \n { block }
struct WhileStmt : Stmt {
  std::unique_ptr<Expr> expr;
  std::unique_ptr<BlockStmt> block;
  SourceLoc loc;
  WhileStmt(std::unique_ptr<Expr> expr, std::unique_ptr<BlockStmt> block,
            SourceLoc loc);
  void execute(Environment &env) override;
};

// c1: var|const <identifier> = <expression>
// c2: var|const num|str array <id> = [expr1, expr2, expr3]
struct BindingDeclrStmt : Stmt {
  std::unique_ptr<Expr> expr;
  bool is_immutable;
  std::string id;
  SourceLoc loc;
  BindingDeclrStmt(SourceLoc loc, std::unique_ptr<Expr> expr, bool is_immutable,
                   std::string id);
  void execute(Environment &env) override;
};

// exit <expression>
struct ExitStmt : Stmt {
  std::unique_ptr<Expr> expr;
  SourceLoc loc;
  ExitStmt(SourceLoc loc, std::unique_ptr<Expr> expr);
  void execute(Environment &env) override;
};

// <identifier> = <expression>
struct AssignmentStmt : Stmt {
  std::unique_ptr<Expr> expr;
  std::string id;
  SourceLoc loc;
  // std::optional<size_t> idx;
  std::vector<std::unique_ptr<Expr>> indices;
  AssignmentStmt(SourceLoc loc, std::unique_ptr<Expr> expr, std::string id,
                 std::vector<std::unique_ptr<Expr>>);
  void execute(Environment &env) override;
};

struct FunctionDeclrStmt : Stmt {
  std::string func_name;
  std::vector<std::string> params;
  std::unique_ptr<BlockStmt> block;
  SourceLoc loc;
  FunctionDeclrStmt(std::string name, std::vector<std::string> params,
                    std::unique_ptr<BlockStmt> block, SourceLoc loc);
  void execute(Environment &env) override;
};

struct ExprStmt : Stmt {
  std::unique_ptr<Expr> expr;
  ExprStmt(std::unique_ptr<Expr> expr);
  void execute(Environment &env) override;
};

// return <expression>
struct RetStmt : Stmt {
  std::unique_ptr<Expr> expr;
  RetStmt(std::unique_ptr<Expr> expr);
  void execute(Environment &env) override;
};

struct BreakSignal {
};

struct ContinueSignal {
};

struct BreakStmt : Stmt {
  void execute(Environment &) override;
};

struct ContinueStmt : Stmt {
  void execute(Environment &) override;
};
#endif
