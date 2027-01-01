#include "lexer.hpp"
#include "logger.hpp"
#include "token.hpp"
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <variant>

const std::unordered_map<std::string, TOKEN_TYPE> keywords = {
    {"func", TOKEN_TYPE::FUNC},   {"true", TOKEN_TYPE::TRUE},
    {"false", TOKEN_TYPE::FALSE}, {"print", TOKEN_TYPE::PRINT},
    {"exit", TOKEN_TYPE::EXIT},   {"if", TOKEN_TYPE::IF},
    {"else", TOKEN_TYPE::ELSE},   {"num", TOKEN_TYPE::NUM},
    {"str", TOKEN_TYPE::STR},     {"bool", TOKEN_TYPE::BOOL},
    {"const", TOKEN_TYPE::CONST}, {"for", TOKEN_TYPE::FOR},
    {"while", TOKEN_TYPE::WHILE}, {"var", TOKEN_TYPE::VAR},
    {"input", TOKEN_TYPE::INPUT}, {"return", TOKEN_TYPE::RETURN},
    {"break", TOKEN_TYPE::BREAK}, {"continue", TOKEN_TYPE::CONTINUE},
};

Lexer::Lexer(const char *filename)
{
  std::ifstream file{filename};

  if (!file) {
    std::cerr << "could not open file: " << filename << std::endl;
    std::exit(EXIT_FAILURE);
  }

  std::ostringstream oss;
  oss << file.rdbuf();
  code = oss.str();
}

char Lexer::peek(size_t col) const
{
  return (col < code.size()) ? code[col] : '\0';
}

std::vector<Token> Lexer::do_lexing()
{
  size_t crnt_line{1};
  size_t crnt_col{1};
  for (size_t i{0}; i < code.size(); i++) {
    char ch = code.at(i);
    switch (ch) {
    case ' ':
      crnt_col++;
      break;

    case '\t':
      crnt_col++;
      break;

    case '\r':
      crnt_col++;
      break;

    case '.':
      tokens.push_back(
          {TOKEN_TYPE::DOT, std::monostate{}, crnt_line, crnt_col, "."});
      crnt_col++;
      break;

    case ',':
      tokens.push_back(
          {TOKEN_TYPE::COMMA, std::monostate{}, crnt_line, crnt_col, ","});
      crnt_col++;
      break;

    case '^':
      tokens.push_back(
          {TOKEN_TYPE::BIT_XOR, std::monostate{}, crnt_line, crnt_col, "^"});
      crnt_col++;
      break;

    case '%':
      tokens.push_back(
          {TOKEN_TYPE::MODULO, std::monostate{}, crnt_line, crnt_col, "%"});
      crnt_col++;
      break;

    case '(':
      tokens.push_back(
          {TOKEN_TYPE::LEFT_PAREN, std::monostate{}, crnt_line, crnt_col, "("});
      crnt_col++;
      break;

    case ')':
      tokens.push_back({TOKEN_TYPE::RIGHT_PAREN, std::monostate{}, crnt_line,
                        crnt_col, ")"});
      crnt_col++;
      break;

    case ']':
      tokens.push_back({TOKEN_TYPE::RIGHT_BRAKET, std::monostate{}, crnt_line,
                        crnt_col, "]"});
      crnt_col++;
      break;

    case '[':
      tokens.push_back({TOKEN_TYPE::LEFT_BRAKET, std::monostate{}, crnt_line,
                        crnt_col, "["});
      crnt_col++;
      break;

    case '}':
      tokens.push_back({TOKEN_TYPE::RIGHT_BRACE, std::monostate{}, crnt_line,
                        crnt_col, "}"});
      crnt_col++;
      break;

    case '{':
      tokens.push_back(
          {TOKEN_TYPE::LEFT_BRACE, std::monostate{}, crnt_line, crnt_col, "{"});
      crnt_col++;
      break;

    case '+':
      if (peek(i + 1) == '+') {
        tokens.push_back({TOKEN_TYPE::INCREMENT, std::monostate{}, crnt_line,
                          crnt_col, "++"});
        i++;
        crnt_col += 2;
      } else {
        tokens.push_back(
            {TOKEN_TYPE::PLUS, std::monostate{}, crnt_line, crnt_col, "+"});
        crnt_col++;
      }
      break;

    case '-':
      if (peek(i + 1) == '-') {
        tokens.push_back({TOKEN_TYPE::DECREMENT, std::monostate{}, crnt_line,
                          crnt_col, "--"});
        i++;
        crnt_col += 2;
      } else {
        tokens.push_back(
            {TOKEN_TYPE::MINUS, std::monostate{}, crnt_line, crnt_col, "-"});
        crnt_col++;
      }
      break;

    case ';':
      tokens.push_back(
          {TOKEN_TYPE::SEMICOLON, std::monostate{}, crnt_line, crnt_col, ";"});
      crnt_col++;
      break;

    case '/':
      tokens.push_back(
          {TOKEN_TYPE::DIVIDE, std::monostate{}, crnt_line, crnt_col, "/"});
      crnt_col++;
      break;

    case '*':
      if (peek(i + 1) == '*') {
        tokens.push_back(
            {TOKEN_TYPE::POWER, std::monostate{}, crnt_line, crnt_col, "**"});
        i++;
        crnt_col += 2;
      } else {
        tokens.push_back(
            {TOKEN_TYPE::MULTIPLY, std::monostate{}, crnt_line, crnt_col, "*"});
        crnt_col++;
      }
      break;

    case '<':
      if (peek(i + 1) == '=') {
        tokens.push_back({TOKEN_TYPE::LESS_OR_EQUAL, std::monostate{},
                          crnt_line, crnt_col, "<="});
        i++;
        crnt_col += 2;
      } else {
        tokens.push_back(
            {TOKEN_TYPE::LESSER, std::monostate{}, crnt_line, crnt_col, "<"});
        crnt_col++;
      }
      break;

    case '>':
      if (peek(i + 1) == '=') {
        tokens.push_back({TOKEN_TYPE::GREAT_OR_EQUAL, std::monostate{},
                          crnt_line, crnt_col, ">="});
        i++;
        crnt_col += 2;
      } else {
        tokens.push_back(
            {TOKEN_TYPE::GREATER, std::monostate{}, crnt_line, crnt_col, ">"});
        crnt_col++;
      }
      break;

    case '=':
      if (peek(i + 1) == '=') {
        tokens.push_back({TOKEN_TYPE::EQUAL_EQUAL, std::monostate{}, crnt_line,
                          crnt_col, "=="});
        i++;
        crnt_col += 2;
      } else {
        tokens.push_back(
            {TOKEN_TYPE::EQUAL, std::monostate{}, crnt_line, crnt_col, "="});
        crnt_col++;
      }
      break;

    case '!':
      if (peek(i + 1) == '=') {
        tokens.push_back({TOKEN_TYPE::NOT_EQUAL, std::monostate{}, crnt_line,
                          crnt_col, "!="});
        i++;
        crnt_col += 2;
      } else {
        tokens.push_back(
            {TOKEN_TYPE::NOT, std::monostate{}, crnt_line, crnt_col, "!"});
        crnt_col++;
      }
      break;

    case '&':
      if (peek(i + 1) == '&') {
        tokens.push_back({TOKEN_TYPE::COND_AND, std::monostate{}, crnt_line,
                          crnt_col, "&&"});
        i++;
        crnt_col += 2;
      } else {
        tokens.push_back(
            {TOKEN_TYPE::BIT_AND, std::monostate{}, crnt_line, crnt_col, "&"});
        crnt_col++;
      }
      break;

    case '|':
      if (peek(i + 1) == '|') {
        tokens.push_back(
            {TOKEN_TYPE::COND_OR, std::monostate{}, crnt_line, crnt_col, "||"});
        i++;
        crnt_col += 2;
      } else {
        tokens.push_back(
            {TOKEN_TYPE::BIT_OR, std::monostate{}, crnt_line, crnt_col, "|"});
        crnt_col++;
      }
      break;

    case '#':
      // comment case!
      while (i < code.size() && code[i] != '\n') {
        i++;
      }
      crnt_line++;
      crnt_col = 1;
      break;

    case '\n':
      crnt_line++;
      crnt_col = 1;
      break;

    case '"':
      i++;
      handle_string(i, crnt_line, crnt_col);
      break;

    default:
      if (std::isdigit(static_cast<unsigned char>(ch))) {
        handle_number(i, crnt_line, crnt_col);
        i--;
        break;
      } else if (std::isalnum(static_cast<unsigned char>(ch)) || ch == '_') {
        handle_words(i, crnt_line, crnt_col);
        i--;
        break;
      } else {
        bleep_log::log_error(crnt_line, crnt_col,
                             "Invalid character found while lexing");
      }
    }
  }

  tokens.push_back(
      {TOKEN_TYPE::END_OF_FILE, std::monostate{}, crnt_line, 0, "EOF"});
  return std::move(tokens);
}

void Lexer::handle_string(size_t &i, size_t &crntline, size_t &col)
{
  size_t begin{i};
  size_t count{0};
  size_t startline{crntline};
  size_t startcol{col++};
  std::stringstream stream;
  while (i < code.size() && code[i] != '"') {
    if (code[i] == '\n') {
      crntline++;
      col = 1;
    } else if (code[i] == '\\') {
      char ch = peek(i + 1);
      switch (ch) {
      case '"':
        stream << '"';
        count += 2;
        i += 2;
        col += 2;
        continue;
      case 'n':
        stream << '\n';
        count += 2;
        i += 2;
        col += 2;
        continue;
      case 't':
        stream << '\t';
        count += 2;
        i += 2;
        col += 2;
        continue;
      case '\\':
        stream << '\\';
        count += 2;
        i += 2;
        col += 2;
        continue;
      default:
        bleep_log::log_error(crntline, col, "Stray \\ found while lexing");
        break;
      }
    } else {
      col++;
    }
    stream << code[i];
    count++;
    i++;
  }

  if (begin + count < code.size()) {
    tokens.push_back({TOKEN_TYPE::STRING, stream.str(), startline, startcol,
                      std::string_view(code).substr(begin, i - begin)});
    col++;
  } else {
    bleep_log::log_error(startline, startcol,
                         "Non-terminated string found while lexing");
  }
}

void Lexer::handle_number(size_t &i, size_t &crntline, size_t &col)
{
  std::stringstream stream;
  size_t begin{i};
  size_t startcol{col};
  while (i < code.size() && (std::isdigit(code[i]) || code[i] == '.')) {
    stream << code[i];
    i++;
    col++;
  }
  double number;
  stream >> number;
  // TIL: stream("34.5.."); stream >> number; is valid and won't throw an error
  // number just becomes 34.4 to fix it we check if stream is empty
  // yes 34. or 35. or 69. is a real number for my lexer
  if (stream.eof()) {
    tokens.push_back({TOKEN_TYPE::NUMBER, number, crntline, startcol,
                      std::string_view(code).substr(begin, i - begin)});
  } else {
    bleep_log::log_error(crntline, startcol,
                         "Invalid number found while lexing");
  }
}

void Lexer::handle_words(size_t &i, size_t &crntline, size_t &col)
{
  size_t begin{i};
  size_t startcol{col};
  while (
      i < code.size() &&
      (std::isalnum(static_cast<unsigned char>(code[i])) || code[i] == '_')) {
    // stream << code[i];
    i++;
    col++;
  }

  std::string_view view = std::string_view(code).substr(begin, i - begin);
  std::string word{view};

  // til c++17 lets you declare variables like this
  if (auto iter = keywords.find(word); iter != keywords.end()) {
    // iter->first is key and iter->second is value
    tokens.push_back(
        {iter->second, std::monostate{}, crntline, startcol, iter->first});
  } else {
    tokens.push_back(
        {TOKEN_TYPE::IDENTIFIER, std::move(word), crntline, startcol, view});
  }
}
