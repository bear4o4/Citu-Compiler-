struct ASTNode {
    virtual ~ASTNode() = default;
    int line = 0;
};

struct ProgramNode : ASTNode {
    std::unique_ptr<ASTNode> block;
};

struct BlockNode : ASTNode {
    std::vector<std::unique_ptr<ASTNode>> statements;
};

struct AssignmentNode : ASTNode {
    std::string target;
    std::unique_ptr<ASTNode> index;   // null if not array element
    std::unique_ptr<ASTNode> value;
    bool usesMielo = false;           // true if "= mielo (...)"
};

struct WhileNode : ASTNode {
    std::unique_ptr<ASTNode> condition;
    std::unique_ptr<BlockNode> body;
};

struct IfNode : ASTNode {
    std::unique_ptr<ASTNode> condition;
    std::unique_ptr<BlockNode> thenBody;
};

struct PrintNode : ASTNode {
    std::unique_ptr<ASTNode> expression;
};

struct BinaryOpNode : ASTNode {
    std::string op;   // "+", "-", "*", "/", "<", ">", "==", etc.
    std::unique_ptr<ASTNode> left, right;
};

struct ArrayAccessNode : ASTNode {
    std::string arrayName;
    std::unique_ptr<ASTNode> index;
};

struct IdentifierNode : ASTNode {
    std::string name;
};

struct NumberNode : ASTNode {
    int value;
};