#include "parser.h"
#include "diag.h"
#include "sema.h"
#include "codegen/emit_llvm.h"
#include <fstream>
#include <iostream>

int main(int argc, char **argv) {
    if (argc < 2) {
        std::cerr << "Usage: navoc <source.nv> [--emit-ir out.ll]\n";
        return 1;
    }
    std::string path = argv[1];
    std::string outIr;
    for (int i = 2; i < argc; ++i) {
        if (std::string(argv[i]) == "--emit-ir" && i+1 < argc) {
            outIr = argv[++i];
        }
    }

    std::ifstream in(path);
    if (!in) { std::cerr << "Could not open " << path << "\n"; return 1; }
    std::string src((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());

    Diag diag;
    diag.setSource(src);

    Parser p(src, diag);
    auto program = p.parseProgram();
    if (diag.hasErrors()) { diag.print(); return 1; }

    Sema sem(diag);
    sem.analyze(program.get());
    if (diag.hasErrors()) { diag.print(); return 1; }

    program->dump();

    if (!outIr.empty()) {
        if (!emitLLVM(program.get(), outIr, diag)) {
            diag.print();
            return 1;
        } else {
            std::cout << "Wrote IR to " << outIr << "\n";
        }
    }

    return 0;
}
