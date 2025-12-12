// src/parser.cpp
#include "parser.h"
#include "ast.h"
#include <sstream>

// Helper: make SourceLocation from current token
static SourceLocation locFromToken(const Token &t) {
    return SourceLocation(t.line, t.col);
}

Parser::Parser(const std::string &src, Diag &d) : lex(src, d), diag(d) {
    next();
}

bool Parser::accept(TokenKind k) {
    if (cur.kind == k) { next(); return true; }
    return false;
}

bool Parser::expect(TokenKind k, const std::string &msg) {
    if (cur.kind == k) { next(); return true; }
    diag.error(cur.line, cur.col, "Expected " + msg + ", got '" + cur.text + "'");
    return false;
}

std::unique_ptr<Program> Parser::parseProgram() {
    auto prog = std::make_unique<Program>();
    while (cur.kind != TokenKind::EndOfFile) {
        if (cur.kind == TokenKind::Keyword_fn) {
            auto f = parseFunction();
            if (f) prog->functions.push_back(std::move(f));
            else {
                // try to recover: skip token
                next();
            }
            continue;
        }
        diag.error(cur.line, cur.col, "Top-level: expected 'fn'");
        next();
    }
    return prog;
}

std::unique_ptr<FunctionDecl> Parser::parseFunction() {
    // cur == 'fn'
    SourceLocation fnKwLoc = locFromToken(cur);
    next(); // consume 'fn'

    if (cur.kind != TokenKind::Identifier) {
        diag.error(cur.line, cur.col, "Expected function name");
        return nullptr;
    }
    SourceLocation fnNameLoc = locFromToken(cur);
    std::string name = cur.text;
    next(); // consume identifier

    auto func = std::make_unique<FunctionDecl>(name, fnNameLoc);

    expect(TokenKind::LParen, "(");

    // params
    func->params.clear();
    if (!accept(TokenKind::RParen)) {
        while (true) {
            if (cur.kind != TokenKind::Identifier) {
                diag.error(cur.line, cur.col, "Expected parameter name");
                break;
            }
            std::string pname = cur.text;
            SourceLocation pLoc = locFromToken(cur);
            next(); // consume identifier
            if (!expect(TokenKind::Colon, ":")) break;
            std::string tname = parseTypeName();
            func->params.push_back({pname, tname});
            if (accept(TokenKind::Comma)) continue;
            expect(TokenKind::RParen, ")");
            break;
        }
    }

    // return arrow
    if (!expect(TokenKind::Arrow, "->")) {
        // try to continue
    }
    func->returnType = parseTypeName();

    // parse body
    func->body = parseBlock();

    return func;
}

std::string Parser::parseTypeName() {
    if (cur.kind == TokenKind::Keyword_int) { next(); return "int"; }
    if (cur.kind == TokenKind::Keyword_bool) { next(); return "bool"; }
    diag.error(cur.line, cur.col, "Expected type name");
    // recover: if identifier treat as name anyway
    if (cur.kind == TokenKind::Identifier) {
        std::string fallback = cur.text;
        next();
        return fallback;
    }
    // default
    return "int";
}

std::unique_ptr<Block> Parser::parseBlock() {
    if (!expect(TokenKind::LBrace, "{")) return nullptr;
    SourceLocation blockLoc = SourceLocation(cur.line, cur.col); // after '{' consumption cur points at next token; however we can set block loc to previous token? keep basic
    auto block = std::make_unique<Block>(blockLoc);
    while (cur.kind != TokenKind::RBrace && cur.kind != TokenKind::EndOfFile) {
        auto s = parseStatement();
        if (s) block->statements.push_back(std::move(s));
        else {
            // try to recover: skip token
            next();
        }
    }
    expect(TokenKind::RBrace, "}");
    return block;
}



std::unique_ptr<Statement> Parser::parseStatement() {
    if (cur.kind == TokenKind::Keyword_let) return parseVarDecl();
    if (cur.kind == TokenKind::Keyword_return) return parseReturn();
   if (cur.kind == TokenKind::Keyword_if)return parseIf();


    // expr stmt
    SourceLocation loc = locFromToken(cur);
    auto e = parseExpression();
    // wrap into ExprStmt with location
    if (!expect(TokenKind::Semicolon, ";")) {
        // attempt to recover
    }
    return std::make_unique<ExprStmt>(std::move(e), loc);
}

std::unique_ptr<Statement> Parser::parseIf() {
    // current token is 'if'
    SourceLocation ifLoc = locFromToken(cur);
    next(); // consume 'if'

    // expect '('
    if (!expect(TokenKind::LParen, "(")) {
        // try to continue
    }
    auto cond = parseExpression();
    if (!expect(TokenKind::RParen, ")")) {
        // try to continue
    }

    // then block: prefer block, but allow single statement as shorthand
    std::unique_ptr<Block> thenBlock;
    if (cur.kind == TokenKind::LBrace) {
        thenBlock = parseBlock();
    } else {
        // single statement -> wrap in block
        auto stmt = parseStatement();
        thenBlock = std::make_unique<Block>(ifLoc);
        if (stmt) thenBlock->statements.push_back(std::move(stmt));
    }

    // optional else
    std::unique_ptr<Block> elseBlock;
    if (accept(TokenKind::Keyword_else)) {
        if (cur.kind == TokenKind::LBrace) {
            elseBlock = parseBlock();
        } else {
            auto stmt = parseStatement();
            elseBlock = std::make_unique<Block>(ifLoc);
            if (stmt) elseBlock->statements.push_back(std::move(stmt));
        }
    }

    return std::make_unique<IfStmt>(std::move(cond), std::move(thenBlock), std::move(elseBlock), ifLoc);
}

std::unique_ptr<Statement> Parser::parseVarDecl() {
    // current token is 'let'
    SourceLocation letLoc = locFromToken(cur);
    next(); // consume 'let'
    if (cur.kind != TokenKind::Identifier) {
        diag.error(cur.line, cur.col, "Expected variable name");
        // recover: skip tokens until semicolon
        while (cur.kind != TokenKind::Semicolon && cur.kind != TokenKind::EndOfFile) next();
        if (cur.kind == TokenKind::Semicolon) next();
        return nullptr;
    }
    std::string name = cur.text;
    SourceLocation nameLoc = locFromToken(cur);
    next(); // consume identifier

    if (!expect(TokenKind::Colon, ":")) {
        // try to continue
    }
    std::string tname = parseTypeName();

    std::unique_ptr<Expr> init;
    if (accept(TokenKind::Assign)) { // '=' initialization
        init = parseExpression();
    }

    // consume the trailing semicolon
    if (!expect(TokenKind::Semicolon, ";")) {
        while (cur.kind != TokenKind::Semicolon && cur.kind != TokenKind::EndOfFile &&
               cur.kind != TokenKind::Keyword_let && cur.kind != TokenKind::Keyword_return) {
            next();
        }
        if (cur.kind == TokenKind::Semicolon) next();
    }

    return std::make_unique<VarDecl>(name, tname, std::move(init), letLoc);
}

std::unique_ptr<Statement> Parser::parseReturn() {
    SourceLocation retLoc = locFromToken(cur);
    next(); // consume return
    std::unique_ptr<Expr> e;
    if (cur.kind != TokenKind::Semicolon) e = parseExpression();
    if (!expect(TokenKind::Semicolon, ";")) {
        // recover
    }
    return std::make_unique<ReturnStmt>(std::move(e), retLoc);
}

// Expression parsing (precedence climbing style with functions)
std::unique_ptr<Expr> Parser::parseExpression() { return parseAssignment(); }

std::unique_ptr<Expr> Parser::parseAssignment() {
    if (cur.kind == TokenKind::Identifier) {
        Token idTok = cur;
        Token nextTok = lex.peek();
        if (nextTok.kind == TokenKind::Assign) {
            // assignment
            SourceLocation idLoc = locFromToken(cur);
            next(); // consume id
            SourceLocation assignLoc = locFromToken(cur); // '=' location
            next(); // consume '='
            auto rhs = parseAssignment();
            ExprPtr left = std::make_unique<IdentifierExpr>(idTok.text, idLoc);
            return std::make_unique<BinaryExpr>("=", std::move(left), std::move(rhs), assignLoc);
        }
    }
    return parseLogicalOr();
}

std::unique_ptr<Expr> Parser::parseLogicalOr() {
    auto left = parseLogicalAnd();
    while (cur.kind == TokenKind::LogicalOr) {
        Token opTok = cur;
        std::string op = cur.text;
        SourceLocation opLoc = locFromToken(cur);
        next();
        auto right = parseLogicalAnd();
        left = std::make_unique<BinaryExpr>(op, std::move(left), std::move(right), opLoc);
    }
    return left;
}

std::unique_ptr<Expr> Parser::parseLogicalAnd() {
    auto left = parseEquality();
    while (cur.kind == TokenKind::LogicalAnd) {
        Token opTok = cur;
        std::string op = cur.text;
        SourceLocation opLoc = locFromToken(cur);
        next();
        auto right = parseEquality();
        left = std::make_unique<BinaryExpr>(op, std::move(left), std::move(right), opLoc);
    }
    return left;
}

std::unique_ptr<Expr> Parser::parseEquality() {
    auto left = parseRelational();
    while (cur.kind == TokenKind::EqualEqual || cur.kind == TokenKind::NotEqual) {
        std::string op = cur.text; SourceLocation opLoc = locFromToken(cur);
        next();
        auto right = parseRelational();
        left = std::make_unique<BinaryExpr>(op, std::move(left), std::move(right), opLoc);
    }
    return left;
}

std::unique_ptr<Expr> Parser::parseRelational() {
    auto left = parseAdditive();
    while (cur.kind == TokenKind::Less || cur.kind == TokenKind::Greater ||
           cur.kind == TokenKind::LessEqual || cur.kind == TokenKind::GreaterEqual) {
        std::string op = cur.text; SourceLocation opLoc = locFromToken(cur);
        next();
        auto right = parseAdditive();
        left = std::make_unique<BinaryExpr>(op, std::move(left), std::move(right), opLoc);
    }
    return left;
}

std::unique_ptr<Expr> Parser::parseAdditive() {
    auto left = parseMultiplicative();
    while (cur.kind == TokenKind::Plus || cur.kind == TokenKind::Minus) {
        std::string op = cur.text; SourceLocation opLoc = locFromToken(cur);
        next();
        auto right = parseMultiplicative();
        left = std::make_unique<BinaryExpr>(op, std::move(left), std::move(right), opLoc);
    }
    return left;
}

std::unique_ptr<Expr> Parser::parseMultiplicative() {
    auto left = parseUnary();
    while (cur.kind == TokenKind::Star || cur.kind == TokenKind::Slash || cur.kind == TokenKind::Percent) {
        std::string op = cur.text; SourceLocation opLoc = locFromToken(cur);
        next();
        auto right = parseUnary();
        left = std::make_unique<BinaryExpr>(op, std::move(left), std::move(right), opLoc);
    }
    return left;
}

std::unique_ptr<Expr> Parser::parseUnary() {
    if (cur.kind == TokenKind::Bang || cur.kind == TokenKind::Minus) {
        std::string op = cur.text; SourceLocation opLoc = locFromToken(cur);
        next();
        auto operand = parseUnary();
        // represent unary as Binary(op, 0, operand)
        ExprPtr zero = std::make_unique<IntegerExpr>(0, opLoc);
        return std::make_unique<BinaryExpr>(op, std::move(zero), std::move(operand), opLoc);
    }
    return parsePrimary();
}



std::unique_ptr<Expr> Parser::parsePrimary() {
    if (cur.kind == TokenKind::IntLiteral) {
        int v = 0;
        try { v = std::stoi(cur.text); } catch(...) { v = 0; }
        SourceLocation loc = locFromToken(cur);
        next();
        return std::make_unique<IntegerExpr>(v, loc);
    }
    if (cur.kind == TokenKind::Keyword_true) {
        SourceLocation loc = locFromToken(cur);
        next();
        return std::make_unique<BoolExpr>(true, loc);
    }
    if (cur.kind == TokenKind::Keyword_false) {
        SourceLocation loc = locFromToken(cur);
        next();
        return std::make_unique<BoolExpr>(false, loc);
    }
   if (cur.kind == TokenKind::Identifier) {
    std::string name = cur.text;
    SourceLocation idLoc = locFromToken(cur);
    next(); // consume identifier

    // If next token is '(' => it's a call
     if (accept(TokenKind::LParen)) {
        std::vector<ExprPtr> args;
        if (!accept(TokenKind::RParen)) {
            while (true) {
                auto arg = parseExpression();
                args.push_back(std::move(arg));
                if (accept(TokenKind::Comma)) continue;
                expect(TokenKind::RParen, ")");
                break;
            }
        }
        return std::make_unique<CallExpr>(name, std::move(args), idLoc);
      }

      // otherwise simple identifier expression
      return std::make_unique<IdentifierExpr>(name, idLoc);
     }

    if (accept(TokenKind::LParen)) {
        auto e = parseExpression();
        expect(TokenKind::RParen, ")");
        return e;
    }
    diag.error(cur.line, cur.col, "Unexpected token in expression: " + cur.text);
    // recover by returning zero literal at current token location
    SourceLocation loc = locFromToken(cur);
    next();
    return std::make_unique<IntegerExpr>(0, loc);
}
