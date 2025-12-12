// src/sema.cpp
#include "sema.h"
#include "ast.h"
#include "types.h"
#include <iostream>

// helper to get type from a type-name string
static TypeKind typeFromName(const std::string &n) {
    if (n == "int") return TypeKind::Int;
    if (n == "bool") return TypeKind::Bool;
    return TypeKind::Unknown;
}

// small helper to get a location safely
static SourceLocation locOrDefault(const SourceLocation &loc) {
    return loc; // already has defaults 0,0
}

void Sema::analyze(Program *prog) {
    std::cerr << "[sema] analyze() called, functions=" << (prog ? prog->functions.size() : 0) << "\n";

    // Ensure a global scope exists
    sym.enterScope();

    // First pass: register function signatures in global scope
    for (auto &fnptr : prog->functions) {
        FunctionDecl *f = fnptr.get();
        if (!f) continue;
        Symbol symb;
        symb.name = f->name;
        symb.isFunction = true;
        symb.returnType = typeFromName(f->returnType);
        symb.type = TypeKind::Unknown; // functions don't use `type` field for variables
        symb.paramTypes.clear();
        for (auto &p : f->params) {
            const std::string &t = p.second;
            TypeKind tk = typeFromName(t);
            symb.paramTypes.push_back(tk);
        }

        // Try to add function symbol; if duplicate, report error
        if (!sym.addSymbol(symb)) {
            diag.error(f->loc.line, f->loc.col, "Duplicate function '" + symb.name + "'");
        }
    }
     sym.dump(std::cerr);

    // Second pass: analyze each function body
    for (auto &fnptr : prog->functions) {
        processFunctionDecl(fnptr.get());
    }

    // leave global scope
    sym.leaveScope();
}

TypeKind Sema::checkExpr(Expr *e) {
    if (!e) return TypeKind::Unknown;

    if (auto *intLit = dynamic_cast<IntegerExpr*>(e)) {
        return TypeKind::Int;
    }
    if (auto *boolLit = dynamic_cast<BoolExpr*>(e)) {
        return TypeKind::Bool;
    }
    if (auto *ident = dynamic_cast<IdentifierExpr*>(e)) {
        Symbol *s = sym.lookup(ident->name);
        if (!s) {
            diag.error(ident->loc.line, ident->loc.col, "Use of undeclared identifier '" + ident->name + "'");
            return TypeKind::Unknown;
        }
        return s->type;
    }
    if (auto *call = dynamic_cast<CallExpr*>(e)) {
    // look up function symbol
    Symbol *s = sym.lookup(call->callee);
    if (!s) {
        diag.error(call->loc.line, call->loc.col, "Call to undeclared function '" + call->callee + "'");
        return TypeKind::Unknown;
    }
    if (!s->isFunction) {
        diag.error(call->loc.line, call->loc.col, "'" + call->callee + "' is not a function");
        return TypeKind::Unknown;
    }
    // check argument count
    if (call->args.size() != s->paramTypes.size()) {
        diag.error(call->loc.line, call->loc.col,
                   "Function '" + call->callee + "' expects " + std::to_string(s->paramTypes.size())
                   + " args, got " + std::to_string(call->args.size()));
        // still check args for cascading errors
    }
    // check each arg type
    for (size_t i = 0; i < call->args.size(); ++i) {
        TypeKind at = checkExpr(call->args[i].get());
        TypeKind pt = (i < s->paramTypes.size()) ? s->paramTypes[i] : TypeKind::Unknown;
        if (at != TypeKind::Unknown && pt != TypeKind::Unknown && at != pt) {
            diag.error(call->args[i]->loc.line, call->args[i]->loc.col,
                       "Type mismatch in call to '" + call->callee + "' for parameter " + std::to_string(i+1)
                       + ": expected " + to_string(pt) + " got " + to_string(at));
        }
    }
    // return function's return type
    return s->returnType;
    }

    if (auto *bin = dynamic_cast<BinaryExpr*>(e)) {
        const std::string &op = bin->op;

        // Assignment: left must be identifier
        if (op == "=") {
            auto *leftIdent = dynamic_cast<IdentifierExpr*>(bin->left.get());
            if (!leftIdent) {
                diag.error(bin->loc.line, bin->loc.col, "Left side of assignment must be an identifier");
                return TypeKind::Unknown;
            }
            Symbol *target = sym.lookup(leftIdent->name);
            if (!target) {
                diag.error(leftIdent->loc.line, leftIdent->loc.col, "Assign to undeclared variable '" + leftIdent->name + "'");
                return TypeKind::Unknown;
            }
            TypeKind rval = checkExpr(bin->right.get());
            if (rval == TypeKind::Unknown) return TypeKind::Unknown;
            if (target->type != rval) {
                diag.error(leftIdent->loc.line, leftIdent->loc.col,
                           "Type mismatch in assignment to '" + leftIdent->name + "': expected " +
                           to_string(target->type) + " got " + to_string(rval));
            }
            return target->type;
        }

        // Arithmetic: + - * / %
        if (op == "+" || op == "-" || op == "*" || op == "/" || op == "%") {
            TypeKind L = checkExpr(bin->left.get());
            TypeKind R = checkExpr(bin->right.get());
            if (L != TypeKind::Int || R != TypeKind::Int) {
                diag.error(bin->loc.line, bin->loc.col, "Arithmetic operator on non-int operands");
                return TypeKind::Unknown;
            }
            return TypeKind::Int;
        }

        // Logical: && ||
        if (op == "&&" || op == "||") {
            TypeKind L = checkExpr(bin->left.get());
            TypeKind R = checkExpr(bin->right.get());
            if (L != TypeKind::Bool || R != TypeKind::Bool) {
                diag.error(bin->loc.line, bin->loc.col, "Logical operator on non-bool operands");
                return TypeKind::Unknown;
            }
            return TypeKind::Bool;
        }

        // Comparisons: == !=
        if (op == "==" || op == "!=") {
            TypeKind L = checkExpr(bin->left.get());
            TypeKind R = checkExpr(bin->right.get());
            if (L == TypeKind::Unknown || R == TypeKind::Unknown) return TypeKind::Unknown;
            if (L != R) {
                diag.error(bin->loc.line, bin->loc.col, "Equality operands have different types");
                return TypeKind::Unknown;
            }
            return TypeKind::Bool;
        }

        // Relational: < > <= >=
        if (op == "<" || op == ">" || op == "<=" || op == ">=") {
            TypeKind L = checkExpr(bin->left.get());
            TypeKind R = checkExpr(bin->right.get());
            if (L != TypeKind::Int || R != TypeKind::Int) {
                diag.error(bin->loc.line, bin->loc.col, "Relational operator on non-int operands");
                return TypeKind::Unknown;
            }
            return TypeKind::Bool;
        }
    }

    // fallback
    return TypeKind::Unknown;
}

void Sema::checkStatement(Statement *s) {
    if (!s) return;

    if (auto *vd = dynamic_cast<VarDecl*>(s)) {
        Symbol symb;
        symb.name = vd->name;
        symb.type = typeFromName(vd->typeName);
        symb.isFunction = false;

        // Check duplicate in current scope
        if (!sym.addSymbol(symb)) {
            diag.error(vd->loc.line, vd->loc.col, "Duplicate variable '" + vd->name + "'");
            return;
        }

        // If initializer exists, check types
        if (vd->init) {
            TypeKind t = checkExpr(vd->init.get());
            if (t == TypeKind::Unknown) return;
            if (t != symb.type) {
                diag.error(vd->loc.line, vd->loc.col,
                           "Type mismatch in initializer for '" + vd->name + "': expected " +
                           to_string(symb.type) + " got " + to_string(t));
            }
        }
        return;
    }

    if (auto *es = dynamic_cast<ExprStmt*>(s)) {
        checkExpr(es->expr.get());
        return;
    }

    if (auto *rs = dynamic_cast<ReturnStmt*>(s)) {
        if (rs->expr) checkExpr(rs->expr.get());
        return;
    }
        if (auto *ifs = dynamic_cast<IfStmt*>(s)) {
        // check condition is boolean
        TypeKind ct = checkExpr(ifs->condition.get());
        if (ct != TypeKind::Bool && ct != TypeKind::Unknown) {
            diag.error(ifs->condition->loc.line, ifs->condition->loc.col, "Condition of if must be bool");
        }
        // then branch: new scope
        if (ifs->thenBlock) {
            sym.enterScope();
            for (auto &st : ifs->thenBlock->statements) checkStatement(st.get());
            sym.leaveScope();
        }
        // else branch
        if (ifs->elseBlock) {
            sym.enterScope();
            for (auto &st : ifs->elseBlock->statements) checkStatement(st.get());
            sym.leaveScope();
        }
        return;
    }

   
}

void Sema::processFunctionDecl(FunctionDecl *f) {
    if (!f) return;

    // Enter function scope
    sym.enterScope();

    // Add parameters to scope
    for (auto &p : f->params) {
        Symbol s;
        s.name = p.first;
        s.type = typeFromName(p.second);
        s.isFunction = false;
        if (!sym.addSymbol(s)) {
            // we don't have Param AST node loc, so use function loc for diagnostic
            diag.error(f->loc.line, f->loc.col, "Duplicate parameter name '" + p.first + "' in function " + f->name);
        }
    }

    // Walk statements in function body
    if (f->body) {
        for (auto &st : f->body->statements) {
            checkStatement(st.get());
        }
    }

    // Leave function scope
    sym.leaveScope();
}
