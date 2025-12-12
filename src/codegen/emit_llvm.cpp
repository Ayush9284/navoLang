// codegen/emit_llvm.cpp
#include "emit_llvm.h"
#include "types.h"
#include "ast.h"
#include "diag.h"
#include <memory>
#include <unordered_map>
#include <vector>
#include <iostream>

#include "llvm/IR/IRBuilder.h"
#include "llvm/IR/LLVMContext.h"
#include "llvm/IR/Module.h"
#include "llvm/IR/Verifier.h"
#include "llvm/IR/DerivedTypes.h"
#include "llvm/Support/raw_ostream.h"
#include "llvm/Support/FileSystem.h"
#include "llvm/Support/TargetSelect.h"
#include "llvm/Transforms/Scalar.h"
#include "llvm/Transforms/Scalar/GVN.h"

#include "llvm/Transforms/Scalar/SimplifyCFG.h"

#include "llvm/IR/LegacyPassManager.h"

using namespace llvm;

namespace {

struct CodegenContext {
    LLVMContext ctx;
    std::unique_ptr<Module> module;
    IRBuilder<> builder;

    // mapping names -> LLVM functions (for calls)
    std::unordered_map<std::string, Function*> functions;

    // current function's local variable map (stack of scopes)
    std::vector<std::unordered_map<std::string, AllocaInst*>> varScopes;

    Diag *diag;

    CodegenContext(const std::string &modName, Diag *d)
      : module(std::make_unique<Module>(modName, ctx)), builder(ctx), diag(d) {}

    void enterScope() { varScopes.emplace_back(); }
    void leaveScope() { if (!varScopes.empty()) varScopes.pop_back(); }

    void setVar(const std::string &name, AllocaInst* a) {
        if (varScopes.empty()) enterScope();
        varScopes.back()[name] = a;
    }

    AllocaInst* lookupVar(const std::string &name) {
        for (int i = (int)varScopes.size()-1; i >= 0; --i) {
            auto &m = varScopes[i];
            auto it = m.find(name);
            if (it != m.end()) return it->second;
        }
        return nullptr;
    }
};

// Helpers
Type *llvmTypeFor(const std::string &tname, LLVMContext &ctx) {
    if (tname == "int") return Type::getInt32Ty(ctx);
    if (tname == "bool") return Type::getInt1Ty(ctx);
    return nullptr;
}

TypeKind typeKindFromName(const std::string &n) {
    if (n == "int") return TypeKind::Int;
    if (n == "bool") return TypeKind::Bool;
    return TypeKind::Unknown;
}

// create an alloca in the entry block of function (so mem2reg can promote)
AllocaInst* createEntryAlloca(Function *F, Type *ty, const std::string &name) {
    IRBuilder<> TmpB(&F->getEntryBlock(), F->getEntryBlock().begin());
    return TmpB.CreateAlloca(ty, 0, name.c_str());
}

} // namespace

// Forward declarations
static Value* codegenExpr(CodegenContext &C, Expr *e);
static void codegenStatement(CodegenContext &C, Statement *s);

// Top-level emitter
bool emitLLVM(Program *prog, const std::string &outPath, Diag &diag) {
    // Initialize native target components (optional for IR emission)
    InitializeNativeTarget();
    InitializeNativeTargetAsmPrinter();
    InitializeNativeTargetAsmParser();

    CodegenContext C("navolang_module", &diag);

    // First pass: declare all functions (signatures) so calls can reference them
    for (auto &fptr : prog->functions) {
        FunctionDecl *fd = fptr.get();
        // map return type
        Type *retTyLLVM = llvmTypeFor(fd->returnType, C.ctx);
        if (!retTyLLVM) {
            diag.error(fd->loc.line, fd->loc.col, "Unknown return type '" + fd->returnType + "' for function " + fd->name);
            return false;
        }
        // parameter types
        std::vector<Type*> params;
        for (auto &p : fd->params) {
            Type *pt = llvmTypeFor(p.second, C.ctx);
            if (!pt) {
                diag.error(fd->loc.line, fd->loc.col, "Unknown param type '" + p.second + "' in function " + fd->name);
                return false;
            }
            params.push_back(pt);
        }
        FunctionType *ft = FunctionType::get(retTyLLVM, params, false);
        Function *F = Function::Create(ft, Function::ExternalLinkage, fd->name, C.module.get());
        // optionally set parameter names
        unsigned idx = 0;
        for (auto &arg : F->args()) {
            if (idx < fd->params.size()) arg.setName(fd->params[idx].first);
            ++idx;
        }
        C.functions[fd->name] = F;
    }

    // Second pass: generate function bodies
    for (auto &fptr : prog->functions) {
        FunctionDecl *fd = fptr.get();
        Function *F = C.functions[fd->name];
        // create entry block and set builder
        BasicBlock *entry = BasicBlock::Create(C.ctx, "entry", F);
        C.builder.SetInsertPoint(entry);

        // create allocas for parameters and locals in entry
        C.enterScope();

        // allocas for params
        unsigned argIndex = 0;
        for (auto &arg : F->args()) {
            Type *pty = arg.getType();
            AllocaInst *alloc = createEntryAlloca(F, pty, std::string(arg.getName()).c_str());
            // store the incoming param into alloca
            C.builder.CreateStore(&arg, alloc);
            C.setVar(std::string(arg.getName()), alloc);
            ++argIndex;
        }

        // Walk statements in body
        if (fd->body) {
            for (auto &st : fd->body->statements) {
                codegenStatement(C, st.get());
            }
        }

        // ensure function has a terminator: if not, add a default return 0/false
        if (!entry->getTerminator()) {
            Type *retTy = F->getReturnType();
            if (retTy->isIntegerTy(32)) {
                C.builder.CreateRet(ConstantInt::get(retTy, 0));
            } else if (retTy->isIntegerTy(1)) {
                C.builder.CreateRet(ConstantInt::get(retTy, 0));
            } else {
                C.builder.CreateRetVoid();
            }
        }

        C.leaveScope();

        // verify function
        std::string err;
        raw_string_ostream ros(err);
        if (verifyFunction(*F, &ros)) {
            diag.error(fd->loc.line, fd->loc.col, "Function verification failed for " + fd->name + ": " + ros.str());
            return false;
        }
    }

    // run some optimization passes (legacy PM for brevity)
    // legacy::PassManager PM;
    // PassManagerBuilder PMBuilder;
    // PMBuilder.OptLevel = 3;
    // PMBuilder.populateModulePassManager(PM);
    // PM.run(*C.module);

    // write IR to file
    std::error_code EC;
    raw_fd_ostream Out(outPath, EC, sys::fs::OF_None);
    if (EC) {
        diag.error(0, 0, "Could not open output file: " + EC.message());
        return false;
    }
    C.module->print(Out, nullptr);
    return true;
}

// Expression codegen returns an LLVM Value* or nullptr on error
static Value* codegenExpr(CodegenContext &C, Expr *e) {
    if (!e) return nullptr;

    // Integer literal
    if (auto *il = dynamic_cast<IntegerExpr*>(e)) {
        return ConstantInt::get(Type::getInt32Ty(C.ctx), il->value, true);
    }

    // Bool literal
    if (auto *bl = dynamic_cast<BoolExpr*>(e)) {
        return ConstantInt::get(Type::getInt1Ty(C.ctx), bl->value ? 1 : 0);
    }

    // Identifier (load variable)
    if (auto *id = dynamic_cast<IdentifierExpr*>(e)) {
        AllocaInst *alloc = C.lookupVar(id->name);
        if (!alloc) {
            if (C.diag) C.diag->error(id->loc.line, id->loc.col, "Use of undeclared identifier '" + id->name + "'");
            return nullptr;
        }
        // load
        return C.builder.CreateLoad(alloc->getAllocatedType(), alloc, id->name.c_str());
    }

    // CallExpr
    if (auto *call = dynamic_cast<CallExpr*>(e)) {
        auto it = C.functions.find(call->callee);
        if (it == C.functions.end()) {
            if (C.diag) C.diag->error(call->loc.line, call->loc.col, "Call to undeclared function '" + call->callee + "'");
            return nullptr;
        }
        Function *callee = it->second;
        std::vector<Value*> args;
        for (auto &a : call->args) {
            Value *av = codegenExpr(C, a.get());
            if (!av) return nullptr;
            // if param types mismatch (e.g. bool vs int) we let LLVM coerce? better to check at sema time.
            args.push_back(av);
        }
        return C.builder.CreateCall(callee, args);
    }

    // BinaryExpr
    if (auto *bin = dynamic_cast<BinaryExpr*>(e)) {
        Value *L = codegenExpr(C, bin->left.get());
        Value *R = codegenExpr(C, bin->right.get());
        if (!L || !R) return nullptr;

        const std::string &op = bin->op;
        // arithmetic on i32
        if (op == "+") return C.builder.CreateAdd(L, R, "addtmp");
        if (op == "-") return C.builder.CreateSub(L, R, "subtmp");
        if (op == "*") return C.builder.CreateMul(L, R, "multmp");
        if (op == "/") return C.builder.CreateSDiv(L, R, "divtmp");
        if (op == "%") return C.builder.CreateSRem(L, R, "modtmp");

        // comparisons: produce i1
        if (op == "==" ) return C.builder.CreateICmpEQ(L, R, "eqtmp");
        if (op == "!=" ) return C.builder.CreateICmpNE(L, R, "netmp");
        if (op == "<"  ) return C.builder.CreateICmpSLT(L, R, "lttmp");
        if (op == ">"  ) return C.builder.CreateICmpSGT(L, R, "gttmp");
        if (op == "<=" ) return C.builder.CreateICmpSLE(L, R, "letmp");
        if (op == ">=" ) return C.builder.CreateICmpSGE(L, R, "getmp");

        // logical: ensure operands are i1
        if (op == "&&" || op == "||") {
            // if types are i32 (ints used as bool), compare != 0
            if (L->getType()->isIntegerTy(32) && R->getType()->isIntegerTy(32)) {
                Value *Lc = C.builder.CreateICmpNE(L, ConstantInt::get(L->getType(), 0), "boolL");
                Value *Rc = C.builder.CreateICmpNE(R, ConstantInt::get(R->getType(), 0), "boolR");
                if (op == "&&") return C.builder.CreateAnd(Lc, Rc, "andtmp");
                else return C.builder.CreateOr(Lc, Rc, "ortmp");
            }
            // else assume i1
            if (op == "&&") return C.builder.CreateAnd(L, R, "andtmp");
            else return C.builder.CreateOr(L, R, "ortmp");
        }

        // assignment "=" handled at statement level (Expr used here only if you allowed)
        if (op == "=") {
            // left must be IdentifierExpr
            auto *li = dynamic_cast<IdentifierExpr*>(bin->left.get());
            if (!li) {
                if (C.diag) C.diag->error(bin->loc.line, bin->loc.col, "Left side of assignment must be an identifier");
                return nullptr;
            }
            AllocaInst *alloc = C.lookupVar(li->name);
            if (!alloc) {
                if (C.diag) C.diag->error(li->loc.line, li->loc.col, "Assign to undeclared variable '" + li->name + "'");
                return nullptr;
            }
            // store R into alloc and return stored value (load)
            C.builder.CreateStore(R, alloc);
            return C.builder.CreateLoad(alloc->getAllocatedType(), alloc, li->name.c_str());
        }
    }

    // fallback
    if (C.diag) C.diag->error(e->loc.line, e->loc.col, "Unhandled expression in codegen");
    return nullptr;
}

static void codegenStatement(CodegenContext &C, Statement *s) {
    if (!s) return;

    if (auto *vd = dynamic_cast<VarDecl*>(s)) {
        // create alloca in entry block of current function
        Function *F = C.builder.GetInsertBlock()->getParent();
        Type *ty = nullptr;
        if (vd->typeName == "int") ty = Type::getInt32Ty(C.ctx);
        else if (vd->typeName == "bool") ty = Type::getInt1Ty(C.ctx);
        else {
            if (C.diag) C.diag->error(vd->loc.line, vd->loc.col, "Unknown type '" + vd->typeName + "'");
            return;
        }

        AllocaInst *alloc = createEntryAlloca(F, ty, vd->name);
        C.setVar(vd->name, alloc);

        // initializer
        if (vd->init) {
            Value *val = codegenExpr(C, vd->init.get());
            if (!val) return;
            // if value type differs (e.g. i1 vs i32), try simple cast: i1->i32 or i32->i1 (compare !=0)
            if (val->getType() != ty) {
                if (val->getType()->isIntegerTy(1) && ty->isIntegerTy(32)) {
                    // zext i1 -> i32
                    val = C.builder.CreateZExt(val, ty);
                } else if (val->getType()->isIntegerTy(32) && ty->isIntegerTy(1)) {
                    // icmp ne with 0
                    val = C.builder.CreateICmpNE(val, ConstantInt::get(val->getType(), 0));
                } else {
                    if (C.diag) C.diag->error(vd->loc.line, vd->loc.col, "Type mismatch in initializer for '" + vd->name + "'");
                    return;
                }
            }
            C.builder.CreateStore(val, alloc);
        }
        return;
    }

    if (auto *es = dynamic_cast<ExprStmt*>(s)) {
        codegenExpr(C, es->expr.get());
        return;
    }

    if (auto *rs = dynamic_cast<ReturnStmt*>(s)) {
        if (rs->expr) {
            Value *v = codegenExpr(C, rs->expr.get());
            if (!v) return;
            // ensure return type matches function return type: cast bool->int if needed etc.
            Function *F = C.builder.GetInsertBlock()->getParent();
            Type *retTy = F->getReturnType();
            if (v->getType() != retTy) {
                if (v->getType()->isIntegerTy(1) && retTy->isIntegerTy(32)) {
                    v = C.builder.CreateZExt(v, retTy);
                } else if (v->getType()->isIntegerTy(32) && retTy->isIntegerTy(1)) {
                    v = C.builder.CreateICmpNE(v, ConstantInt::get(v->getType(), 0));
                } else {
                    if (C.diag) C.diag->error(rs->loc.line, rs->loc.col, "Return type mismatch");
                    // still emit something
                }
            }
            C.builder.CreateRet(v);
        } else {
            C.builder.CreateRetVoid();
        }
        return;
    }

    if (auto *ifs = dynamic_cast<IfStmt*>(s)) {
        // cond
        Value *condV = codegenExpr(C, ifs->condition.get());
        if (!condV) return;
        // ensure i1
        if (condV->getType()->isIntegerTy(32)) {
            condV = C.builder.CreateICmpNE(condV, ConstantInt::get(condV->getType(), 0));
        } else if (!condV->getType()->isIntegerTy(1)) {
            if (C.diag) C.diag->error(ifs->loc.line, ifs->loc.col, "If condition is not boolean");
            return;
        }

        Function *F = C.builder.GetInsertBlock()->getParent();
        BasicBlock *thenBB = BasicBlock::Create(C.ctx, "then", F);
        BasicBlock *elseBB = ifs->elseBlock ? BasicBlock::Create(C.ctx, "else", F) : nullptr;
        BasicBlock *mergeBB = BasicBlock::Create(C.ctx, "ifcont", F);

        if (elseBB) C.builder.CreateCondBr(condV, thenBB, elseBB);
        else C.builder.CreateCondBr(condV, thenBB, mergeBB);

        // then
        C.builder.SetInsertPoint(thenBB);
        C.enterScope();
        for (auto &st : ifs->thenBlock->statements) codegenStatement(C, st.get());
        C.leaveScope();
        if (!C.builder.GetInsertBlock()->getTerminator()) C.builder.CreateBr(mergeBB);

        // else
        if (elseBB) {
            C.builder.SetInsertPoint(elseBB);
            C.enterScope();
            for (auto &st : ifs->elseBlock->statements) codegenStatement(C, st.get());
            C.leaveScope();
            if (!C.builder.GetInsertBlock()->getTerminator()) C.builder.CreateBr(mergeBB);
        }

        // continue at merge
        C.builder.SetInsertPoint(mergeBB);
        return;
    }

    // Not implemented statements (while, for, etc.)
    if (C.diag) C.diag->error(s->loc.line, s->loc.col, "Statement not supported by codegen yet");
    return;
}
