#include "diag.h"
#include <iostream>
#include <sstream>

static void printLineWithCaret(const std::string &src, int line, int col) {
    if (line <= 0) return;
    int curLine = 1;
    size_t i = 0;
    size_t start = 0, end = src.size();
    // find start of requested line
    while (i < src.size() && curLine < line) {
        if (src[i] == '\n') ++curLine;
        ++i;
    }
    if (i >= src.size()) return;
    start = i;
    // find end of line
    size_t j = start;
    while (j < src.size() && src[j] != '\n') ++j;
    end = j;
    std::string lineStr = src.substr(start, end - start);
    std::cerr << lineStr << "\n";
    // caret (col is 1-based)
    int caretPos = std::max(0, col - 1);
    for (int k = 0; k < caretPos; ++k) std::cerr << (k < (int)lineStr.size() ? (lineStr[k] == '\t' ? '\t' : ' ') : ' ');
    std::cerr << "^\n";
}

void Diag::print() const {
    for (auto &e : errors) {
        std::cerr << "error:" << e.line << ":" << e.col << ": " << e.msg << "\n";
        if (!sourceText.empty()) {
            printLineWithCaret(sourceText, e.line, e.col);
        }
    }
}
