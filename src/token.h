#pragma once
#include <string>

enum class TokenKind {
    EndOfFile,
    Identifier,
    IntLiteral,
    Keyword_fn,
    Keyword_let,
    Keyword_return,
    Keyword_if,
    Keyword_else,
    Keyword_while,
    Keyword_true,
    Keyword_false,
    Keyword_int,
    Keyword_bool,
    Plus, Minus, Star, Slash, Percent,
    Equal, EqualEqual, NotEqual,
    Less, Greater, LessEqual, GreaterEqual,
    LogicalAnd, LogicalOr, Bang,
    Assign, Arrow,
    LParen, RParen, LBrace, RBrace, Comma, Semicolon, Colon,
    Unknown
};

struct Token {
    TokenKind kind;
    std::string text;
    int line;
    int col;
};
