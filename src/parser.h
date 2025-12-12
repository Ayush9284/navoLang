#pragma once
#include "lexer.h"
#include "ast.h"

class Parser {
    Lexer lex;
    Diag &diag;
    Token cur;
public:
    Parser(const std::string &src, Diag &d);
    std::unique_ptr<Program> parseProgram();
private:
    void next() { cur = lex.next(); }
    bool accept(TokenKind k);
    bool expect(TokenKind k, const std::string &msg);
    std::unique_ptr<FunctionDecl> parseFunction();
    std::unique_ptr<Block> parseBlock();
    std::unique_ptr<Statement> parseStatement();
    std::unique_ptr<Statement> parseIf();
    std::unique_ptr<Statement> parseVarDecl();
    std::unique_ptr<Statement> parseReturn();
    std::unique_ptr<Expr> parseExpression();
    std::unique_ptr<Expr> parseAssignment();
    std::unique_ptr<Expr> parseLogicalOr();
    std::unique_ptr<Expr> parseLogicalAnd();
    std::unique_ptr<Expr> parseEquality();
    std::unique_ptr<Expr> parseRelational();
    std::unique_ptr<Expr> parseAdditive();
    std::unique_ptr<Expr> parseMultiplicative();
    std::unique_ptr<Expr> parseUnary();
    std::unique_ptr<Expr> parsePrimary();
    std::string parseTypeName();
};
