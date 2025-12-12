#pragma once
#include "ast.h"
#include "diag.h"
#include "symbol_table.h"

class Sema {
    Diag &diag;
    SymbolTable sym;
public:
    Sema(Diag &d) : diag(d) {}
    void analyze(Program *prog);
private:
    void processFunctionDecl(FunctionDecl *f);
    TypeKind checkExpr(Expr *e);
    void checkStatement(Statement *s);
};
