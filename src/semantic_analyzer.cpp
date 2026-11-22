#include "semantic_analyzer.h"
#include <sstream>
#include <algorithm>

// ─────────────────────────────────────────────────────────────────────────────
// Constructor
// ─────────────────────────────────────────────────────────────────────────────
SemanticAnalyzer::SemanticAnalyzer(const SymbolTable& symtab)
    : symtab_(symtab) {}

// ─────────────────────────────────────────────────────────────────────────────
// Issue helpers
// ─────────────────────────────────────────────────────────────────────────────
void SemanticAnalyzer::addError(const std::string& code,
                                const std::string& msg, int line) {
    issues_.push_back({ SemanticIssue::Kind::ERROR, code, msg, line });
}

void SemanticAnalyzer::addWarning(const std::string& code,
                                  const std::string& msg, int line) {
    issues_.push_back({ SemanticIssue::Kind::WARNING, code, msg, line });
}

bool SemanticAnalyzer::hasErrors() const {
    return std::any_of(issues_.begin(), issues_.end(),
        [](const SemanticIssue& i){ return i.kind == SemanticIssue::Kind::ERROR; });
}

bool SemanticAnalyzer::hasWarnings() const {
    return std::any_of(issues_.begin(), issues_.end(),
        [](const SemanticIssue& i){ return i.kind == SemanticIssue::Kind::WARNING; });
}

// ─────────────────────────────────────────────────────────────────────────────
// collectLhsNames() — pre-pass: recursively gathers every name that ever
// appears on the left-hand side of an assignment across the whole program.
// Variables NOT in this set are considered externally-provided inputs
// (like function parameters) and are pre-marked as initialized.
// ─────────────────────────────────────────────────────────────────────────────
void SemanticAnalyzer::collectLhsNames(const BlockNode* block,
                                        std::unordered_set<std::string>& lhsNames) {
    if (!block) return;
    for (const auto& stmt : block->statements) {
        if (auto* a = dynamic_cast<const AssignmentNode*>(stmt.get())) {
            lhsNames.insert(a->target);
        } else if (auto* w = dynamic_cast<const WhileNode*>(stmt.get())) {
            collectLhsNames(w->body.get(), lhsNames);
        } else if (auto* f = dynamic_cast<const IfNode*>(stmt.get())) {
            collectLhsNames(f->thenBody.get(), lhsNames);
        }
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// analyze() — entry point
// ─────────────────────────────────────────────────────────────────────────────
bool SemanticAnalyzer::analyze(const ProgramNode* program) {
    if (!program || !program->block) return true;

    // Pre-pass: find all names that are ever assigned inside this program.
    // Any name that is NEVER assigned is an external input (pre-initialized).
    std::unordered_set<std::string> lhsNames;
    collectLhsNames(program->block.get(), lhsNames);

    // Mark all symbols in the symbol table that are NOT assigned as externals
    for (const auto& scope : symtab_.scopes()) {
        for (const auto& [name, entry] : scope) {
            if (!lhsNames.count(name)) {
                initialized_.insert(name);   // treat as pre-initialized external
                externalNames_.insert(name);
            }
        }
    }

    visitBlock(program->block.get());
    checkUnused();
    return !hasErrors();
}

// ─────────────────────────────────────────────────────────────────────────────
// visitBlock()
// ─────────────────────────────────────────────────────────────────────────────
void SemanticAnalyzer::visitBlock(const BlockNode* block) {
    if (!block) return;
    for (const auto& stmt : block->statements)
        visitStatement(stmt.get());
}

// ─────────────────────────────────────────────────────────────────────────────
// visitStatement() — dispatches to the correct visitor
// ─────────────────────────────────────────────────────────────────────────────
void SemanticAnalyzer::visitStatement(const ASTNode* stmt) {
    if (!stmt) return;
    if (auto* n = dynamic_cast<const AssignmentNode*>(stmt)) { visitAssignment(n); return; }
    if (auto* n = dynamic_cast<const WhileNode*>(stmt))      { visitWhile(n);      return; }
    if (auto* n = dynamic_cast<const IfNode*>(stmt))         { visitIf(n);         return; }
    if (auto* n = dynamic_cast<const PrintNode*>(stmt))      { visitPrint(n);      return; }
}

// ─────────────────────────────────────────────────────────────────────────────
// visitAssignment()
//
//  LHS checks:
//    • If the target has previously been seen as a scalar and is now indexed → error
//    • If the target has previously been seen as an array and is now bare → error
//  RHS is checked first (before marking target as initialized).
// ─────────────────────────────────────────────────────────────────────────────
void SemanticAnalyzer::visitAssignment(const AssignmentNode* node) {
    const std::string& name = node->target;

    // ── LHS consistency check ─────────────────────────────────────────────
    if (node->index) {
        // Array element on LHS: a[i] = ...
        arrayNames_.insert(name);
        if (scalarNames_.count(name)) {
            std::ostringstream msg;
            msg << "'" << name << "' was previously used as a scalar but is now indexed as an array";
            addError("TYPE_MISMATCH", msg.str(), node->line);
        }
        // The index expression must be int
        requireType(node->index.get(), "int", "array index");
    } else {
        // Plain scalar on LHS
        scalarNames_.insert(name);
        if (arrayNames_.count(name)) {
            std::ostringstream msg;
            msg << "'" << name << "' was previously used as an array but is now assigned as a scalar";
            addError("TYPE_MISMATCH", msg.str(), node->line);
        }
    }

    // ── RHS checks ───────────────────────────────────────────────────────
    // Analyse RHS before marking target as initialized (can't use itself yet)
    requireType(node->value.get(), "int", "assignment RHS");

    // ── Mark target as initialized ────────────────────────────────────────
    initialized_.insert(name);
}

// ─────────────────────────────────────────────────────────────────────────────
// visitWhile()
// ─────────────────────────────────────────────────────────────────────────────
void SemanticAnalyzer::visitWhile(const WhileNode* node) {
    // Condition: both sides must be int
    if (auto* bin = dynamic_cast<const BinaryOpNode*>(node->condition.get())) {
        requireType(bin->left.get(),  "int", "while condition LHS");
        requireType(bin->right.get(), "int", "while condition RHS");
    } else {
        requireType(node->condition.get(), "int", "while condition");
    }
    // Body: visit normally. Variables initialized inside the body are
    // considered potentially initialized afterwards (optimistic analysis).
    visitBlock(node->body.get());
}

// ─────────────────────────────────────────────────────────────────────────────
// visitIf()
// ─────────────────────────────────────────────────────────────────────────────
void SemanticAnalyzer::visitIf(const IfNode* node) {
    if (auto* bin = dynamic_cast<const BinaryOpNode*>(node->condition.get())) {
        requireType(bin->left.get(),  "int", "if condition LHS");
        requireType(bin->right.get(), "int", "if condition RHS");
    } else {
        requireType(node->condition.get(), "int", "if condition");
    }
    visitBlock(node->thenBody.get());
}

// ─────────────────────────────────────────────────────────────────────────────
// visitPrint()
// ─────────────────────────────────────────────────────────────────────────────
void SemanticAnalyzer::visitPrint(const PrintNode* node) {
    requireType(node->expression.get(), "int", "likho argument");
}

// ─────────────────────────────────────────────────────────────────────────────
// inferType()
//
// Returns the inferred Citu type of an expression node:
//   "int"    — scalar integer (variable, number, array element, arithmetic)
//   "int[]"  — un-indexed array name
//   "unknown"— cannot determine (error already reported elsewhere)
// ─────────────────────────────────────────────────────────────────────────────
std::string SemanticAnalyzer::inferType(const ASTNode* expr) {
    if (!expr) return "unknown";

    // ── NumberNode ────────────────────────────────────────────────────────
    if (dynamic_cast<const NumberNode*>(expr)) {
        return "int";
    }

    // ── IdentifierNode ────────────────────────────────────────────────────
    if (auto* n = dynamic_cast<const IdentifierNode*>(expr)) {
        const std::string& name = n->name;
        read_.insert(name);
        scalarNames_.insert(name);   // used without [] → note as scalar

        // Use-before-initialization check
        if (!initialized_.count(name)) {
            std::ostringstream msg;
            msg << "Variable '" << name
                << "' is used before it has been assigned a value";
            addError("USE_BEFORE_INIT", msg.str(), n->line);
        }

        // Array/scalar consistency check
        if (arrayNames_.count(name)) {
            std::ostringstream msg;
            msg << "'" << name
                << "' is an array but is used here without an index — did you mean "
                << name << "[i]?";
            addError("TYPE_MISMATCH", msg.str(), n->line);
            return "int[]";
        }
        return "int";
    }

    // ── ArrayAccessNode ───────────────────────────────────────────────────
    if (auto* n = dynamic_cast<const ArrayAccessNode*>(expr)) {
        const std::string& name = n->arrayName;
        read_.insert(name);
        arrayNames_.insert(name);    // used with [] → note as array

        // Scalar/array consistency check
        if (scalarNames_.count(name)) {
            std::ostringstream msg;
            msg << "'" << name
                << "' was used as a scalar elsewhere but is indexed here as an array";
            addError("TYPE_MISMATCH", msg.str(), n->line);
        }

        // Index must be int
        requireType(n->index.get(), "int", "array index");
        return "int";   // element type is always int
    }

    // ── BinaryOpNode ──────────────────────────────────────────────────────
    if (auto* n = dynamic_cast<const BinaryOpNode*>(expr)) {
        // Division-by-zero check
        if (n->op == "/") {
            if (auto* rNum = dynamic_cast<const NumberNode*>(n->right.get())) {
                if (rNum->value == 0) {
                    addWarning("DIV_BY_ZERO",
                        "Division by literal zero - this will cause a runtime error",
                        n->line);
                }
            }
        }

        std::string lt = inferType(n->left.get());
        std::string rt = inferType(n->right.get());

        // Both operands must be int for arithmetic & relational ops
        if (lt == "int[]") {
            std::ostringstream msg;
            msg << "Left operand of '" << n->op
                << "' is an array — use array[index] to get a scalar value";
            addError("TYPE_MISMATCH", msg.str(), n->line);
        }
        if (rt == "int[]") {
            std::ostringstream msg;
            msg << "Right operand of '" << n->op
                << "' is an array — use array[index] to get a scalar value";
            addError("TYPE_MISMATCH", msg.str(), n->line);
        }
        return "int";
    }

    return "unknown";
}

// ─────────────────────────────────────────────────────────────────────────────
// requireType(): calls inferType and emits an error if the type doesn't match
// ─────────────────────────────────────────────────────────────────────────────
void SemanticAnalyzer::requireType(const ASTNode* expr,
                                   const std::string& expected,
                                   const std::string& context) {
    if (!expr) return;
    std::string actual = inferType(expr);
    if (actual != "unknown" && actual != expected) {
        std::ostringstream msg;
        msg << "In " << context << ": expected type '" << expected
            << "' but got '" << actual << "'";
        addError("TYPE_MISMATCH", msg.str(), expr->line);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// checkUnused(): warn about variables that were assigned but never read.
// External inputs are excluded — they're consumed by the host, not this block.
// ─────────────────────────────────────────────────────────────────────────────
void SemanticAnalyzer::checkUnused() {
    for (const auto& name : initialized_) {
        if (externalNames_.count(name)) continue;   // skip external inputs
        if (!read_.count(name)) {
            std::ostringstream msg;
            msg << "Variable '" << name
                << "' is assigned but its value is never read";
            addWarning("UNUSED_VAR", msg.str(), 0);
        }
    }
}
