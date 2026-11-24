#include "tac_generator.h"
#include <sstream>
#include <stdexcept>

// ─────────────────────────────────────────────────────────────────────────────
// Instruction emitters
// ─────────────────────────────────────────────────────────────────────────────

void TACGenerator::emitAssign(const std::string& dest, const std::string& src) {
    emit({ TACOp::ASSIGN, dest, src, "", "" });
}

void TACGenerator::emitBinaryOp(const std::string& dest,
                                const std::string& l,
                                const std::string& op,
                                const std::string& r) {
    emit({ TACOp::BINARY_OP, dest, l, r, op });
}

void TACGenerator::emitArrayRead(const std::string& dest,
                                 const std::string& arr,
                                 const std::string& idx) {
    emit({ TACOp::ARRAY_READ, dest, arr, idx, "" });
}

void TACGenerator::emitArrayWrite(const std::string& arr,
                                  const std::string& val,
                                  const std::string& idx) {
    emit({ TACOp::ARRAY_WRITE, arr, val, idx, "" });
}

void TACGenerator::emitLabel(const std::string& lbl) {
    emit({ TACOp::LABEL, lbl, "", "", "" });
}

void TACGenerator::emitGoto(const std::string& lbl) {
    emit({ TACOp::GOTO, lbl, "", "", "" });
}

void TACGenerator::emitIfGoto(const std::string& l, const std::string& relop,
                               const std::string& r, const std::string& lbl) {
    emit({ TACOp::IF_GOTO, lbl, l, r, relop });
}

void TACGenerator::emitPrint(const std::string& val) {
    emit({ TACOp::PRINT, "", val, "", "" });
}

// ─────────────────────────────────────────────────────────────────────────────
// negateRelop() — logical negation of a relational operator
//   Used in: if (cond) body  →  if NOT(cond) goto end; body; end:
// ─────────────────────────────────────────────────────────────────────────────
std::string TACGenerator::negateRelop(const std::string& op) {
    if (op == "<")  return ">=";
    if (op == ">")  return "<=";
    if (op == "==") return "!=";
    if (op == "<=") return ">";
    if (op == ">=") return "<";
    if (op == "!=") return "==";
    return "!=";   // fallback
}

// ─────────────────────────────────────────────────────────────────────────────
// generate() — entry point
// ─────────────────────────────────────────────────────────────────────────────
TACProgram TACGenerator::generate(const std::string& sourceName,
                                   const ProgramNode* program) {
    prog_.source = sourceName;
    if (program && program->block)
        genBlock(program->block.get());
    return std::move(prog_);
}

// ─────────────────────────────────────────────────────────────────────────────
// genBlock()
// ─────────────────────────────────────────────────────────────────────────────
void TACGenerator::genBlock(const BlockNode* block) {
    if (!block) return;
    for (const auto& stmt : block->statements)
        genStatement(stmt.get());
}

// ─────────────────────────────────────────────────────────────────────────────
// genStatement() — dispatch
// ─────────────────────────────────────────────────────────────────────────────
void TACGenerator::genStatement(const ASTNode* stmt) {
    if (!stmt) return;
    if (auto* n = dynamic_cast<const AssignmentNode*>(stmt)) { genAssignment(n); return; }
    if (auto* n = dynamic_cast<const WhileNode*>(stmt))      { genWhile(n);      return; }
    if (auto* n = dynamic_cast<const IfNode*>(stmt))         { genIf(n);         return; }
    if (auto* n = dynamic_cast<const PrintNode*>(stmt))      { genPrint(n);      return; }
}

// ─────────────────────────────────────────────────────────────────────────────
// genAssignment()
//
//  Plain scalar:   x = expr
//    → t = genExpr(expr)
//    → ASSIGN x, t
//
//  Array element:  a[idx] = expr
//    → ti = genExpr(idx)
//    → tv = genExpr(expr)
//    → ARRAY_WRITE a, tv, ti
//
//  mielo is syntactic sugar — treated identically to plain assign.
// ─────────────────────────────────────────────────────────────────────────────
void TACGenerator::genAssignment(const AssignmentNode* node) {
    if (node->index) {
        // LHS is an array element: a[idx] = expr
        std::string tidx = genExpr(node->index.get());
        std::string tval = genExpr(node->value.get());
        emitArrayWrite(node->target, tval, tidx);
    } else {
        // LHS is a plain scalar variable
        std::string tval = genExpr(node->value.get());
        // If tval is already a simple name/literal, emit direct assign.
        // This avoids useless "x = x" when genExpr returns the name itself.
        emitAssign(node->target, tval);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// genWhile()
//
//   L_start:
//   if NOT(cond) goto L_end
//   <body>
//   goto L_start
//   L_end:
// ─────────────────────────────────────────────────────────────────────────────
void TACGenerator::genWhile(const WhileNode* node) {
    std::string lStart = newLabel();
    std::string lEnd   = newLabel();

    emitLabel(lStart);

    // Condition must be a BinaryOpNode (relational)
    auto* cond = dynamic_cast<const BinaryOpNode*>(node->condition.get());
    if (cond) {
        std::string tl = genExpr(cond->left.get());
        std::string tr = genExpr(cond->right.get());
        emitIfGoto(tl, negateRelop(cond->op), tr, lEnd);
    }

    genBlock(node->body.get());
    emitGoto(lStart);
    emitLabel(lEnd);
}

// ─────────────────────────────────────────────────────────────────────────────
// genIf()
//
//   if NOT(cond) goto L_end
//   <thenBody>
//   L_end:
// ─────────────────────────────────────────────────────────────────────────────
void TACGenerator::genIf(const IfNode* node) {
    std::string lEnd = newLabel();

    auto* cond = dynamic_cast<const BinaryOpNode*>(node->condition.get());
    if (cond) {
        std::string tl = genExpr(cond->left.get());
        std::string tr = genExpr(cond->right.get());
        emitIfGoto(tl, negateRelop(cond->op), tr, lEnd);
    }

    genBlock(node->thenBody.get());
    emitLabel(lEnd);
}

// ─────────────────────────────────────────────────────────────────────────────
// genPrint()
//
//   t = genExpr(expr)
//   print t
// ─────────────────────────────────────────────────────────────────────────────
void TACGenerator::genPrint(const PrintNode* node) {
    std::string tval = genExpr(node->expression.get());
    emitPrint(tval);
}

// ─────────────────────────────────────────────────────────────────────────────
// genExpr() — recursively generates code for an expression subtree.
// Returns the name of the variable / temporary / literal holding the result.
//
//  NumberNode(v)             → returns "v" (literal string)
//  IdentifierNode(n)         → returns "n"
//  ArrayAccessNode(a, idx)   → emits: t = a[i],  returns "t"
//  BinaryOpNode(op, l, r)    → emits: t = tl op tr, returns "t"
// ─────────────────────────────────────────────────────────────────────────────
std::string TACGenerator::genExpr(const ASTNode* expr) {
    if (!expr) return "";

    // ── Number literal ────────────────────────────────────────────────────
    if (auto* n = dynamic_cast<const NumberNode*>(expr)) {
        return std::to_string(n->value);
    }

    // ── Identifier ───────────────────────────────────────────────────────
    if (auto* n = dynamic_cast<const IdentifierNode*>(expr)) {
        return n->name;
    }

    // ── Array access: a[idx] ─────────────────────────────────────────────
    if (auto* n = dynamic_cast<const ArrayAccessNode*>(expr)) {
        std::string tidx = genExpr(n->index.get());
        std::string dest = newTemp();
        emitArrayRead(dest, n->arrayName, tidx);
        return dest;
    }

    // ── Binary operation ─────────────────────────────────────────────────
    if (auto* n = dynamic_cast<const BinaryOpNode*>(expr)) {
        std::string tl   = genExpr(n->left.get());
        std::string tr   = genExpr(n->right.get());
        std::string dest = newTemp();
        emitBinaryOp(dest, tl, n->op, tr);
        return dest;
    }

    // Fallback (should not happen with valid AST)
    return "?";
}
