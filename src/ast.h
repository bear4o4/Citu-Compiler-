#pragma once
#include <string>
#include <vector>
#include <memory>

// ─────────────────────────────────────────────────────────────────────────────
// Abstract base for all AST nodes
// ─────────────────────────────────────────────────────────────────────────────
struct ASTNode {
    virtual ~ASTNode() = default;
    int line = 0;   // source line for error reporting
};

// ─────────────────────────────────────────────────────────────────────────────
// Forward declarations (needed for BlockNode inside WhileNode / IfNode)
// ─────────────────────────────────────────────────────────────────────────────
struct BlockNode;

// ─────────────────────────────────────────────────────────────────────────────
// Leaf nodes
// ─────────────────────────────────────────────────────────────────────────────

struct NumberNode : ASTNode {
    int value;
    explicit NumberNode(int v) : value(v) {}
};

struct IdentifierNode : ASTNode {
    std::string name;
    explicit IdentifierNode(std::string n) : name(std::move(n)) {}
};

struct ArrayAccessNode : ASTNode {
    std::string              arrayName;
    std::unique_ptr<ASTNode> index;
    ArrayAccessNode(std::string name, std::unique_ptr<ASTNode> idx)
        : arrayName(std::move(name)), index(std::move(idx)) {}
};

// ─────────────────────────────────────────────────────────────────────────────
// Expression nodes
// ─────────────────────────────────────────────────────────────────────────────

struct BinaryOpNode : ASTNode {
    std::string              op;    // "+", "-", "*", "/", "<", ">", "==", "<=", ">="
    std::unique_ptr<ASTNode> left;
    std::unique_ptr<ASTNode> right;
    BinaryOpNode(std::string op,
                 std::unique_ptr<ASTNode> l,
                 std::unique_ptr<ASTNode> r)
        : op(std::move(op)), left(std::move(l)), right(std::move(r)) {}
};

// ─────────────────────────────────────────────────────────────────────────────
// Statement nodes
// ─────────────────────────────────────────────────────────────────────────────

struct AssignmentNode : ASTNode {
    std::string              target;
    std::unique_ptr<ASTNode> index;     // non-null for array element assignments
    std::unique_ptr<ASTNode> value;
    bool                     usesMielo; // true when "= mielo ( Expr )"

    AssignmentNode(std::string tgt,
                   std::unique_ptr<ASTNode> idx,
                   std::unique_ptr<ASTNode> val,
                   bool mielo)
        : target(std::move(tgt)), index(std::move(idx)),
          value(std::move(val)), usesMielo(mielo) {}
};

struct PrintNode : ASTNode {
    std::unique_ptr<ASTNode> expression;
    explicit PrintNode(std::unique_ptr<ASTNode> expr)
        : expression(std::move(expr)) {}
};

// ─────────────────────────────────────────────────────────────────────────────
// Block and compound nodes
// ─────────────────────────────────────────────────────────────────────────────

struct BlockNode : ASTNode {
    std::vector<std::unique_ptr<ASTNode>> statements;
};

struct WhileNode : ASTNode {
    std::unique_ptr<ASTNode>   condition;
    std::unique_ptr<BlockNode> body;
    WhileNode(std::unique_ptr<ASTNode> cond, std::unique_ptr<BlockNode> b)
        : condition(std::move(cond)), body(std::move(b)) {}
};

struct IfNode : ASTNode {
    std::unique_ptr<ASTNode>   condition;
    std::unique_ptr<BlockNode> thenBody;
    IfNode(std::unique_ptr<ASTNode> cond, std::unique_ptr<BlockNode> b)
        : condition(std::move(cond)), thenBody(std::move(b)) {}
};

// ─────────────────────────────────────────────────────────────────────────────
// Root
// ─────────────────────────────────────────────────────────────────────────────

struct ProgramNode : ASTNode {
    std::unique_ptr<BlockNode> block;
    explicit ProgramNode(std::unique_ptr<BlockNode> b) : block(std::move(b)) {}
};
