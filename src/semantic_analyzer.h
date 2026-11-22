#pragma once
#include "ast.h"
#include "symbol_table.h"
#include <string>
#include <vector>
#include <unordered_set>

// ─────────────────────────────────────────────────────────────────────────────
// SemanticIssue: one diagnostic produced by the semantic analyser
// ─────────────────────────────────────────────────────────────────────────────
struct SemanticIssue {
    enum class Kind { ERROR, WARNING };
    Kind        kind;
    std::string code;     // e.g. "TYPE_MISMATCH", "USE_BEFORE_INIT"
    std::string message;
    int         line;
};

// ─────────────────────────────────────────────────────────────────────────────
// SemanticAnalyzer
//
// Performs a single-pass AST walk and enforces the following rules:
//
//  ERRORS
//  ──────
//  TYPE_MISMATCH      – Array name used without [] in arithmetic, condition,
//                       or print expression; OR scalar name used with [].
//  USE_BEFORE_INIT    – Identifier appears in a RHS expression before any
//                       assignment has been made to it in a preceding statement.
//
//  WARNINGS
//  ────────
//  DIV_BY_ZERO        – The literal 0 appears as the right-hand operand of /.
//  UNUSED_VAR         – A variable is assigned but never read.
//
// The analyser does NOT modify the AST or the symbol table.
// ─────────────────────────────────────────────────────────────────────────────
class SemanticAnalyzer {
public:
    explicit SemanticAnalyzer(const SymbolTable& symtab);

    // Walk the AST; returns true if there are no ERRORs (warnings are OK).
    bool analyze(const ProgramNode* program);

    const std::vector<SemanticIssue>& issues() const { return issues_; }
    bool hasErrors()   const;
    bool hasWarnings() const;

private:
    const SymbolTable&        symtab_;
    std::vector<SemanticIssue> issues_;

    // Tracks names that have been assigned a value so far (linear walk)
    std::unordered_set<std::string> initialized_;
    // Tracks names that have been READ at least once
    std::unordered_set<std::string> read_;
    // Tracks names confirmed as arrays (used with [])
    std::unordered_set<std::string> arrayNames_;
    // Tracks names confirmed as scalars (used without [])
    std::unordered_set<std::string> scalarNames_;
    // Names identified as external inputs (never assigned in this program)
    std::unordered_set<std::string> externalNames_;

    // ── AST visitors ──────────────────────────────────────────────────────
    void visitBlock(const BlockNode* block);
    void visitStatement(const ASTNode* stmt);
    void visitAssignment(const AssignmentNode* node);
    void visitWhile(const WhileNode* node);
    void visitIf(const IfNode* node);
    void visitPrint(const PrintNode* node);

    // ── Expression helpers ────────────────────────────────────────────────
    // Returns "int", "int[]", or "unknown"
    std::string inferType(const ASTNode* expr);
    // Check that expr has the expected type; adds error if not
    void requireType(const ASTNode* expr,
                     const std::string& expected,
                     const std::string& context);

    // ── Issue helpers ─────────────────────────────────────────────────────
    void addError  (const std::string& code, const std::string& msg, int line);
    void addWarning(const std::string& code, const std::string& msg, int line);

    // ── Pre-pass: collect all names that appear on a LHS anywhere ─────────
    void collectLhsNames(const BlockNode* block,
                         std::unordered_set<std::string>& lhsNames);

    // ── Unused-variable scan (runs after the main walk) ───────────────────
    void checkUnused();
};
