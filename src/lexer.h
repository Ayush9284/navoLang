#pragma once
#include "token.h"
#include "diag.h"
#include <string>
#include <vector>

class Lexer {
    std::string src;
    size_t idx = 0;
    int line = 1;
    int col = 1;
    Diag &diag;

public:
    Lexer(const std::string &s, Diag &d);
    Token next();
    Token peek();
private:
    char peekChar() const;
    char getChar();
    void skipWhitespaceAndComments();
    Token makeToken(TokenKind kind, const std::string &text, int l, int c);
    Token identifierOrKeyword();
    Token numberLiteral();
};
