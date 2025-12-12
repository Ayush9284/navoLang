#pragma once
#include <string>

enum class TypeKind {
    Int,
    Bool,
    Void,   // for functions maybe later
    Unknown
};

inline std::string to_string(TypeKind k) {
    switch(k) {
        case TypeKind::Int: return "int";
        case TypeKind::Bool: return "bool";
        case TypeKind::Void: return "void";
        default: return "unknown";
    }
}
