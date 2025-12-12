#pragma once
#include <memory>
#include <string>
#include <vector>
#include <iostream>

// Source location for diagnostics
struct SourceLocation {
    int line = 0;
    int col = 0;
    SourceLocation() = default;
    SourceLocation(int l, int c): line(l), col(c) {}
};

struct AstNode {
    SourceLocation loc;
    virtual ~AstNode() = default;
    virtual void dump(int indent = 0) const = 0;
};

using AstNodePtr = std::unique_ptr<AstNode>;
using ExprPtr = std::unique_ptr<struct Expr>;
using StmtPtr = std::unique_ptr<struct Statement>;

struct Expr : AstNode { };

struct IntegerExpr : Expr {
    int value;
    IntegerExpr(int v, SourceLocation loc_) : value(v) { loc = loc_; }
    void dump(int indent=0) const override {
        std::cout << std::string(indent, ' ') << "Integer(" << value << ") [" << loc.line << ":" << loc.col << "]\n";
    }
};

struct BoolExpr : Expr {
    bool value;
    BoolExpr(bool v, SourceLocation loc_) : value(v) { loc = loc_; }
    void dump(int indent=0) const override {
        std::cout << std::string(indent, ' ') << "Bool(" << (value? "true":"false") << ") [" << loc.line << ":" << loc.col << "]\n";
    }
};

struct IdentifierExpr : Expr {
    std::string name;
    IdentifierExpr(std::string n, SourceLocation loc_) : name(std::move(n)) { loc = loc_; }
    void dump(int indent=0) const override {
        std::cout << std::string(indent, ' ') << "Ident(" << name << ") [" << loc.line << ":" << loc.col << "]\n";
    }
};

struct CallExpr : Expr {
    std::string callee;           // function name
    std::vector<ExprPtr> args;
    CallExpr(std::string c, std::vector<ExprPtr> a, SourceLocation loc_) : callee(std::move(c)), args(std::move(a)) { loc = loc_; }
    void dump(int indent=0) const override {
        std::cout << std::string(indent, ' ') << "Call(" << callee << ") [" << loc.line << ":" << loc.col << "]\n";
        for (auto &a : args) if (a) a->dump(indent+2);
    }
};

struct BinaryExpr : Expr {
    std::string op;
    ExprPtr left, right;
    BinaryExpr(std::string o, ExprPtr l, ExprPtr r, SourceLocation loc_) : op(std::move(o)), left(std::move(l)), right(std::move(r)) { loc = loc_; }
    void dump(int indent=0) const override {
        std::cout << std::string(indent, ' ') << "Binary(" << op << ") [" << loc.line << ":" << loc.col << "]\n";
        if (left) left->dump(indent+2);
        if (right) right->dump(indent+2);
    }
};

struct Statement : AstNode { };

struct VarDecl : Statement {
    std::string name;
    std::string typeName;
    ExprPtr init; // optional
    VarDecl(std::string n, std::string t, ExprPtr i, SourceLocation loc_) : name(std::move(n)), typeName(std::move(t)), init(std::move(i)) { loc = loc_; }
    void dump(int indent=0) const override {
        std::cout << std::string(indent, ' ') << "VarDecl " << name << ":" << typeName << " [" << loc.line << ":" << loc.col << "]\n";
        if (init) init->dump(indent+2);
    }
};

struct ExprStmt : Statement {
    ExprPtr expr;
    ExprStmt(ExprPtr e, SourceLocation loc_) : expr(std::move(e)) { loc = loc_; }
    void dump(int indent=0) const override {
        std::cout << std::string(indent, ' ') << "ExprStmt [" << loc.line << ":" << loc.col << "]\n";
        if (expr) expr->dump(indent+2);
    }
};



struct ReturnStmt : Statement {
    ExprPtr expr; // optional
    ReturnStmt(ExprPtr e, SourceLocation loc_) : expr(std::move(e)) { loc = loc_; }
    void dump(int indent=0) const override {
        std::cout << std::string(indent, ' ') << "Return [" << loc.line << ":" << loc.col << "]\n";
        if (expr) expr->dump(indent+2);
    }
};

struct Block : AstNode {
    std::vector<StmtPtr> statements;
    Block(SourceLocation loc_ = SourceLocation{}) { loc = loc_; }
    void dump(int indent=0) const override {
        std::cout << std::string(indent, ' ') << "Block [" << loc.line << ":" << loc.col << "]\n";
        for (auto &s : statements) if (s) s->dump(indent+2);
    }
};

struct FunctionDecl : AstNode {
    std::string name;
    std::vector<std::pair<std::string,std::string>> params; // (name, type)
    std::string returnType;
    std::unique_ptr<Block> body;
    FunctionDecl(std::string n, SourceLocation loc_) : name(std::move(n)) { loc = loc_; }
    void dump(int indent=0) const override {
        std::cout << std::string(indent, ' ') << "Function " << name << " -> " << returnType << " [" << loc.line << ":" << loc.col << "]\n";
        std::cout << std::string(indent+2, ' ') << "Params:\n";
        for (auto &p : params) std::cout << std::string(indent+4, ' ') << p.first << ":" << p.second << "\n";
        if (body) body->dump(indent+2);
    }
};

struct IfStmt : Statement {
    ExprPtr condition;
    std::unique_ptr<Block> thenBlock;
    std::unique_ptr<Block> elseBlock; // optional, can be nullptr
    IfStmt(ExprPtr cond, std::unique_ptr<Block> thenB, std::unique_ptr<Block> elseB, SourceLocation loc_)
        : condition(std::move(cond)), thenBlock(std::move(thenB)), elseBlock(std::move(elseB)) { loc = loc_; }
    void dump(int indent=0) const override {
        std::cout << std::string(indent, ' ') << "If [" << loc.line << ":" << loc.col << "]\n";
        if (condition) {
            std::cout << std::string(indent+2, ' ') << "Cond:\n";
            condition->dump(indent+4);
        }
        if (thenBlock) {
            std::cout << std::string(indent+2, ' ') << "Then:\n";
            thenBlock->dump(indent+4);
        }
        if (elseBlock) {
            std::cout << std::string(indent+2, ' ') << "Else:\n";
            elseBlock->dump(indent+4);
        }
    }
};

struct Program : AstNode {
    std::vector<std::unique_ptr<FunctionDecl>> functions;
    void dump(int indent=0) const override {
        std::cout << "Program\n";
        for (auto &f : functions) if (f) f->dump(2);
    }
};
