#include "symbol_table.h"
#include <iostream>

void SymbolTable::enterScope() {
    scopes.emplace_back();
}

void SymbolTable::leaveScope() {
    if (!scopes.empty()) scopes.pop_back();
}

bool SymbolTable::addSymbol(const Symbol &s) {
    if (scopes.empty()) enterScope();
    auto &cur = scopes.back();
    if (cur.find(s.name) != cur.end()) return false;
    cur[s.name] = s;
    return true;
}

Symbol* SymbolTable::lookup(const std::string &name) {
    for (int i = (int)scopes.size()-1; i >= 0; --i) {
        auto &m = scopes[i];
        auto it = m.find(name);
        if (it != m.end()) return &it->second;
    }
    return nullptr;
}

bool SymbolTable::existsInCurrentScope(const std::string &name) const {
    if (scopes.empty()) return false;
    const auto &cur = scopes.back();
    return cur.find(name) != cur.end();
}
#include <iostream>

// const lookup: same semantics as lookup but const
const Symbol* SymbolTable::lookupConst(const std::string &name) const {
    for (int i = (int)scopes.size()-1; i >= 0; --i) {
        const auto &m = scopes[i];
        auto it = m.find(name);
        if (it != m.end()) return &it->second;
    }
    return nullptr;
}

void SymbolTable::dump(std::ostream &os) const {
    os << "SymbolTable (scopes = " << scopes.size() << ")\n";
    for (size_t i = 0; i < scopes.size(); ++i) {
        os << " Scope[" << i << "]\n";
        for (auto &p : scopes[i]) {
            const Symbol &s = p.second;
            os << "  " << p.first;
            if (s.isFunction) {
                os << " (fn) -> " << (s.returnType==TypeKind::Int ? "int" : (s.returnType==TypeKind::Bool ? "bool" : "unknown"));
                os << " params=[";
                for (size_t j=0;j<s.paramTypes.size();++j) {
                    if (j) os << ",";
                    os << (s.paramTypes[j]==TypeKind::Int ? "int" : (s.paramTypes[j]==TypeKind::Bool ? "bool":"?"));
                }
                os << "]";
            } else {
                os << " : " << (s.type==TypeKind::Int ? "int" : (s.type==TypeKind::Bool ? "bool" : "unknown"));
            }
            os << "\n";
        }
    }
}
