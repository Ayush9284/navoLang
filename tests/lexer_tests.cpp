#include "../src/lexer.h"
#include "../src/diag.h"
#include "test_framework.h"
#include <vector>


TEST(lexer_keywords_and_ops) {
    std::string src = "fn foo() -> int { let x : int = 123; // comment\n }";
    Diag d;
    Lexer L(src, d);

    std::vector<TokenKind> expected = {
        TokenKind::Keyword_fn,
        TokenKind::Identifier,
        TokenKind::LParen,
        TokenKind::RParen,
        TokenKind::Arrow,
        TokenKind::Keyword_int,
        TokenKind::LBrace,
        TokenKind::Keyword_let,
        TokenKind::Identifier,
        TokenKind::Colon,
        TokenKind::Keyword_int,
        TokenKind::Assign,
        TokenKind::IntLiteral,
        TokenKind::Semicolon,
        TokenKind::RBrace,
        TokenKind::EndOfFile
    };

    for (auto ek : expected) {
        Token t = L.next();
        REQUIRE(t.kind == ek);
    }
    REQUIRE(!d.hasErrors());
}
