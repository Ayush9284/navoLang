#pragma once
#include <string>
#include "ast.h"
#include "diag.h"

// Emit LLVM IR for a Program AST into `outPath` (e.g. "out.ll").
// Returns true on success, false if there were errors (diagnostics will be populated).
bool emitLLVM(Program *prog, const std::string &outPath, Diag &diag);
