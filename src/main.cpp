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
  Parser(Lexer(argv[1]).do_lexing()).do_parsing();
  return 0;
}
