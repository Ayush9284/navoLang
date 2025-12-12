#include "lexer.h"
#include <cctype>
#include <unordered_map>

static std::unordered_map<std::string, TokenKind> keywords = {
    {"fn", TokenKind::Keyword_fn},
    {"let", TokenKind::Keyword_let},
    {"return", TokenKind::Keyword_return},
    {"if", TokenKind::Keyword_if},
    {"else", TokenKind::Keyword_else},
    {"while", TokenKind::Keyword_while},
    {"true", TokenKind::Keyword_true},
    {"false", TokenKind::Keyword_false},
    {"int", TokenKind::Keyword_int},
    {"bool", TokenKind::Keyword_bool},
};

Lexer::Lexer(const std::string &s, Diag &d) : src(s), diag(d) {}

char Lexer::peekChar() const {
    if (idx >= src.size()) return '\0';
    return src[idx];
}

char Lexer::getChar() {
    char c = peekChar();
    if (c == '\0') return c;
    idx++;
    if (c == '\n') { line++; col = 1; }
    else col++;
    return c;
}

void Lexer::skipWhitespaceAndComments() {
    while (true) {
        char c = peekChar();
        if (isspace((unsigned char)c)) { getChar(); continue; }
        // single-line comment //
        if (c == '/' && idx + 1 < src.size() && src[idx+1] == '/') {
            // consume until newline
            getChar(); getChar();
            while (peekChar() != '\0' && peekChar() != '\n') getChar();
            continue;
        }
        break;
    }
}

Token Lexer::makeToken(TokenKind kind, const std::string &text, int l, int c) {
    return Token{kind, text, l, c};
}

Token Lexer::identifierOrKeyword() {
    int startLine = line, startCol = col;
    std::string s;
    while (isalnum((unsigned char)peekChar()) || peekChar() == '_') s.push_back(getChar());
    auto it = keywords.find(s);
    if (it != keywords.end()) return makeToken(it->second, s, startLine, startCol);
    return makeToken(TokenKind::Identifier, s, startLine, startCol);
}

Token Lexer::numberLiteral() {
    int startLine = line, startCol = col;
    std::string s;
    while (isdigit((unsigned char)peekChar())) s.push_back(getChar());
    return makeToken(TokenKind::IntLiteral, s, startLine, startCol);
}

Token Lexer::next() {
    skipWhitespaceAndComments();
    int l = line, c = col;
    char ch = peekChar();
    if (ch == '\0') return makeToken(TokenKind::EndOfFile, "", l, c);

    // two-char operators
    if (ch == '=' && idx + 1 < src.size() && src[idx+1] == '=') {
        getChar(); getChar(); return makeToken(TokenKind::EqualEqual, "==", l, c);
    }
    if (ch == '!' && idx + 1 < src.size() && src[idx+1] == '=') {
        getChar(); getChar(); return makeToken(TokenKind::NotEqual, "!=", l, c);
    }
    if (ch == '<' && idx + 1 < src.size() && src[idx+1] == '=') {
        getChar(); getChar(); return makeToken(TokenKind::LessEqual, "<=", l, c);
    }
    if (ch == '>' && idx + 1 < src.size() && src[idx+1] == '=') {
        getChar(); getChar(); return makeToken(TokenKind::GreaterEqual, ">=", l, c);
    }
    if (ch == '&' && idx + 1 < src.size() && src[idx+1] == '&') {
        getChar(); getChar(); return makeToken(TokenKind::LogicalAnd, "&&", l, c);
    }
    if (ch == '|' && idx + 1 < src.size() && src[idx+1] == '|') {
        getChar(); getChar(); return makeToken(TokenKind::LogicalOr, "||", l, c);
    }
    if (ch == '-' && idx + 1 < src.size() && src[idx+1] == '>') {
        getChar(); getChar(); return makeToken(TokenKind::Arrow, "->", l, c);
    }

    // single-char tokens
    switch (ch) {
        case '+': getChar(); return makeToken(TokenKind::Plus, "+", l, c);
        case '-': getChar(); return makeToken(TokenKind::Minus, "-", l, c);
        case '*': getChar(); return makeToken(TokenKind::Star, "*", l, c);
        case '/': getChar(); return makeToken(TokenKind::Slash, "/", l, c);
        case '%': getChar(); return makeToken(TokenKind::Percent, "%", l, c);
        case '=': getChar(); return makeToken(TokenKind::Assign, "=", l, c);
        case '<': getChar(); return makeToken(TokenKind::Less, "<", l, c);
        case '>': getChar(); return makeToken(TokenKind::Greater, ">", l, c);
        case '!': getChar(); return makeToken(TokenKind::Bang, "!", l, c);
        case '(': getChar(); return makeToken(TokenKind::LParen, "(", l, c);
        case ')': getChar(); return makeToken(TokenKind::RParen, ")", l, c);
        case '{': getChar(); return makeToken(TokenKind::LBrace, "{", l, c);
        case '}': getChar(); return makeToken(TokenKind::RBrace, "}", l, c);
        case ',': getChar(); return makeToken(TokenKind::Comma, ",", l, c);
        case ';': getChar(); return makeToken(TokenKind::Semicolon, ";", l, c);
        case ':': getChar(); return makeToken(TokenKind::Colon, ":", l, c);
        default: break;
    }

    if (isalpha((unsigned char)ch) || ch == '_') return identifierOrKeyword();
    if (isdigit((unsigned char)ch)) return numberLiteral();

    // unknown char
    std::string txt(1, getChar());
    diag.error(l, c, "Unknown character: " + txt);
    return makeToken(TokenKind::Unknown, txt, l, c);
}

Token Lexer::peek() {
    size_t savedIdx = idx;
    int savedLine = line, savedCol = col;
    Token t = next();
    idx = savedIdx; line = savedLine; col = savedCol;
    return t;
}
