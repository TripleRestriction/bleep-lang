#include "lexer.hpp"
#include "parser.hpp"
// #include "token.hpp"
#include <cstdlib>
#include <iostream>
int main(int argc, char *argv[])
{
  if (argc < 2) {
    std::cerr << "Usage: bleep <file>" << std::endl;
    return EXIT_FAILURE;
  }

  // TODO: add lshift and rshift
  // TODO: add modulo

  Parser(Lexer(argv[1]).do_lexing()).do_parsing();

  // std::vector<Token> tokens = Lexer(argv[1]).do_lexing();
  // for (const Token &tk : tokens) {
  //   tk.print_token();
  // }
  return 0;
}
