#include "../src/parser.h"
#include "../src/diag.h"
#include "test_framework.h"

TEST(parser_simple_function) {
    std::string src = R"(
fn main() -> int {
  let x : int = 5;
  return x;
}
)";
    Diag d;
    Parser p(src, d);
    auto prog = p.parseProgram();
    REQUIRE(!d.hasErrors());
    REQUIRE(prog->functions.size() == 1);
    REQUIRE(prog->functions[0]->name == "main");
    REQUIRE(prog->functions[0]->body->statements.size() == 2);
}
