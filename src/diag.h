#pragma once
#include <string>
#include <vector>

struct Diag {
    struct Item { int line; int col; std::string msg; };
    std::vector<Item> errors;
    std::string sourceText; // full source text, for context printing

    void setSource(const std::string &s) { sourceText = s; }
    void error(int line, int col, const std::string &msg) {
        errors.push_back({line, col, msg});
    }

    bool hasErrors() const { return !errors.empty(); }
    void print() const;
};
