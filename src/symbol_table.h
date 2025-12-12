#pragma once
#include <string>
#include <unordered_map>
#include <vector>
#include "types.h"

// Simple symbol kinds
struct Symbol {
    std::string name;
    TypeKind type;
    bool isFunction = false;
    // for function: store return type and param types (simple)
    TypeKind returnType = TypeKind::Unknown;
    std::vector<TypeKind> paramTypes;
};

class SymbolTable {
    std::vector<std::unordered_map<std::string, Symbol>> scopes;
public:
    SymbolTable() { enterScope(); }
    void enterScope();
    void leaveScope();
    bool addSymbol(const Symbol &s); // returns false if already exists in current scope
    Symbol* lookup(const std::string &name); // lookup in nested scopes (top-down)
    bool existsInCurrentScope(const std::string &name) const;
        // const lookup (safe to call from const contexts)
    const Symbol* lookupConst(const std::string &name) const;

    // debug dump of symbol table
    void dump(std::ostream &os) const;

};
