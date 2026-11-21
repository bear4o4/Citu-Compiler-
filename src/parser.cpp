#include "parser.h"
#include <sstream>

// ─────────────────────────────────────────────────────────────────────────────
// Constructor
// ─────────────────────────────────────────────────────────────────────────────
Parser::Parser(std::vector<Token> tokens)
    : tokens_(std::move(tokens)), pos_(0) {}

// ─────────────────────────────────────────────────────────────────────────────
// Token stream helpers
// ─────────────────────────────────────────────────────────────────────────────
const Token& Parser::current() const {
    return tokens_[pos_];
}

const Token& Parser::peek(int offset) const {
    size_t idx = pos_ + static_cast<size_t>(offset);
    if (idx >= tokens_.size()) return tokens_.back();   // EOF
    return tokens_[idx];
}

bool Parser::check(TokenType t) const {
    return current().type == t;
}

Token Parser::advance() {
    Token t = current();
    if (!check(TokenType::END_OF_FILE)) ++pos_;
    return t;
}

Token Parser::expect(TokenType t, const std::string& context) {
    if (!check(t)) {
        std::ostringstream oss;
        oss << "Syntax error at line " << current().line
            << ", col "  << current().column
            << ": expected '" << tokenTypeName(t)
            << "' in " << context
            << " but found '" << current().lexeme << "' ("
            << tokenTypeName(current().type) << ")";
        throw ParseError(oss.str(), current().line, current().column);
    }
    return advance();
}

// ─────────────────────────────────────────────────────────────────────────────
// Symbol-table helpers
// ─────────────────────────────────────────────────────────────────────────────
void Parser::ensureVariable(const std::string& name) {
    if (!symtab_.lookup(name)) {
        SymbolEntry e;
        e.name     = name;
        e.kind     = SymbolKind::VARIABLE;
        e.dataType = "int";
        symtab_.insert(e);
    }
}

void Parser::ensureArray(const std::string& name) {
    SymbolEntry* existing = symtab_.lookup(name);
    if (!existing) {
        SymbolEntry e;
        e.name      = name;
        e.kind      = SymbolKind::ARRAY;
        e.dataType  = "int[]";
        e.arraySize = 0;    // size unknown at parse time
        symtab_.insert(e);
    } else if (existing->kind != SymbolKind::ARRAY) {
        // Upgrade to ARRAY if we see it used with brackets
        existing->kind     = SymbolKind::ARRAY;
        existing->dataType = "int[]";
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// parse()  — top-level entry point
//   Program → SHRO Block KHATAM EOF
// ─────────────────────────────────────────────────────────────────────────────
std::unique_ptr<ProgramNode> Parser::parse() {
    expect(TokenType::SHRO, "Program");
    auto block = parseBlock();
    expect(TokenType::KHATAM, "Program");
    expect(TokenType::END_OF_FILE, "Program");

    auto prog   = std::make_unique<ProgramNode>(std::move(block));
    prog->line  = 1;
    return prog;
}

// ─────────────────────────────────────────────────────────────────────────────
// parseBlock() — Block → Statement*
// A block ends when we see KHATAM or EOF.
// ─────────────────────────────────────────────────────────────────────────────
std::unique_ptr<BlockNode> Parser::parseBlock() {
    auto block = std::make_unique<BlockNode>();
    block->line = current().line;

    while (!check(TokenType::KHATAM) && !check(TokenType::END_OF_FILE)) {
        block->statements.push_back(parseStatement());
    }
    return block;
}

// ─────────────────────────────────────────────────────────────────────────────
// parseStatement()
//   Statement → AssignStmt SEMI | WhileStmt | IfStmt | PrintStmt SEMI
// ─────────────────────────────────────────────────────────────────────────────
std::unique_ptr<ASTNode> Parser::parseStatement() {
    if (check(TokenType::JABTAK)) {
        return parseWhile();
    }
    if (check(TokenType::AGAR)) {
        return parseIf();
    }
    if (check(TokenType::LIKHO)) {
        auto node = parsePrint();
        expect(TokenType::SEMI, "PrintStatement");
        return node;
    }
    if (check(TokenType::ID)) {
        auto node = parseAssignment();
        expect(TokenType::SEMI, "AssignmentStatement");
        return node;
    }

    std::ostringstream oss;
    oss << "Syntax error at line " << current().line
        << ", col " << current().column
        << ": unexpected token '" << current().lexeme << "'";
    throw ParseError(oss.str(), current().line, current().column);
}

// ─────────────────────────────────────────────────────────────────────────────
// parseAssignment()
//   AssignStmt → ID ( '[' Expr ']' )? '=' ( MIELO '(' Expr ')' | Expr )
// ─────────────────────────────────────────────────────────────────────────────
std::unique_ptr<AssignmentNode> Parser::parseAssignment() {
    Token idTok = expect(TokenType::ID, "Assignment");
    int   startLine = idTok.line;

    // Optional array index on the left-hand side: a[i] = ...
    std::unique_ptr<ASTNode> lhsIndex;
    if (check(TokenType::LBRACKET)) {
        advance();  // consume '['
        ensureArray(idTok.lexeme);
        lhsIndex = parseExpr();
        expect(TokenType::RBRACKET, "array index on LHS");
    } else {
        ensureVariable(idTok.lexeme);
    }

    expect(TokenType::ASSIGN, "Assignment");

    bool usesMielo = false;
    std::unique_ptr<ASTNode> value;

    if (check(TokenType::MIELO)) {
        usesMielo = true;
        advance();  // consume 'mielo'
        expect(TokenType::LPAREN, "mielo expression");
        value = parseExpr();
        expect(TokenType::RPAREN, "mielo expression");
    } else {
        value = parseExpr();
    }

    auto node = std::make_unique<AssignmentNode>(
        idTok.lexeme, std::move(lhsIndex), std::move(value), usesMielo);
    node->line = startLine;
    return node;
}

// ─────────────────────────────────────────────────────────────────────────────
// parseWhile()
//   WhileStmt → JABTAK '(' Condition ')' SHRO Block KHATAM
// ─────────────────────────────────────────────────────────────────────────────
std::unique_ptr<WhileNode> Parser::parseWhile() {
    int startLine = current().line;
    expect(TokenType::JABTAK, "WhileStatement");
    expect(TokenType::LPAREN,  "WhileStatement condition");
    auto cond = parseCondition();
    expect(TokenType::RPAREN,  "WhileStatement condition");
    expect(TokenType::SHRO,    "WhileStatement body");

    symtab_.enterScope();
    auto body = parseBlock();
    symtab_.exitScope();

    expect(TokenType::KHATAM, "WhileStatement body");

    auto node = std::make_unique<WhileNode>(std::move(cond), std::move(body));
    node->line = startLine;
    return node;
}

// ─────────────────────────────────────────────────────────────────────────────
// parseIf()
//   IfStmt → AGAR '(' Condition ')' SHRO Block KHATAM
// ─────────────────────────────────────────────────────────────────────────────
std::unique_ptr<IfNode> Parser::parseIf() {
    int startLine = current().line;
    expect(TokenType::AGAR,   "IfStatement");
    expect(TokenType::LPAREN, "IfStatement condition");
    auto cond = parseCondition();
    expect(TokenType::RPAREN, "IfStatement condition");
    expect(TokenType::SHRO,   "IfStatement body");

    symtab_.enterScope();
    auto body = parseBlock();
    symtab_.exitScope();

    expect(TokenType::KHATAM, "IfStatement body");

    auto node = std::make_unique<IfNode>(std::move(cond), std::move(body));
    node->line = startLine;
    return node;
}

// ─────────────────────────────────────────────────────────────────────────────
// parsePrint()
//   PrintStmt → LIKHO '(' Expr ')'
// ─────────────────────────────────────────────────────────────────────────────
std::unique_ptr<PrintNode> Parser::parsePrint() {
    int startLine = current().line;
    expect(TokenType::LIKHO,  "PrintStatement");
    expect(TokenType::LPAREN, "PrintStatement");
    auto expr = parseExpr();
    expect(TokenType::RPAREN, "PrintStatement");

    auto node = std::make_unique<PrintNode>(std::move(expr));
    node->line = startLine;
    return node;
}

// ─────────────────────────────────────────────────────────────────────────────
// parseCondition()
//   Condition → Expr RelOp Expr
// ─────────────────────────────────────────────────────────────────────────────
std::unique_ptr<ASTNode> Parser::parseCondition() {
    int startLine = current().line;
    auto left = parseExpr();

    // Expect a relational operator
    std::string op;
    switch (current().type) {
        case TokenType::RELOP_LT: op = "<";  break;
        case TokenType::RELOP_GT: op = ">";  break;
        case TokenType::RELOP_EQ: op = "=="; break;
        case TokenType::RELOP_LE: op = "<="; break;
        case TokenType::RELOP_GE: op = ">="; break;
        default: {
            std::ostringstream oss;
            oss << "Syntax error at line " << current().line
                << ", col " << current().column
                << ": expected relational operator in condition, found '"
                << current().lexeme << "'";
            throw ParseError(oss.str(), current().line, current().column);
        }
    }
    advance();   // consume the relop
    auto right = parseExpr();

    auto node = std::make_unique<BinaryOpNode>(op, std::move(left), std::move(right));
    node->line = startLine;
    return node;
}

// ─────────────────────────────────────────────────────────────────────────────
// parseExpr()   — left-to-right, left-associative
//   Expr → Term ( ('+' | '-') Term )*
// ─────────────────────────────────────────────────────────────────────────────
std::unique_ptr<ASTNode> Parser::parseExpr() {
    auto left = parseTerm();

    while (check(TokenType::PLUS) || check(TokenType::MINUS)) {
        std::string op  = current().lexeme;
        int         ln  = current().line;
        advance();
        auto right = parseTerm();
        auto bin   = std::make_unique<BinaryOpNode>(op, std::move(left), std::move(right));
        bin->line  = ln;
        left       = std::move(bin);
    }
    return left;
}

// ─────────────────────────────────────────────────────────────────────────────
// parseTerm()
//   Term → Factor ( ('*' | '/') Factor )*
// ─────────────────────────────────────────────────────────────────────────────
std::unique_ptr<ASTNode> Parser::parseTerm() {
    auto left = parseFactor();

    while (check(TokenType::STAR) || check(TokenType::SLASH)) {
        std::string op  = current().lexeme;
        int         ln  = current().line;
        advance();
        auto right = parseFactor();
        auto bin   = std::make_unique<BinaryOpNode>(op, std::move(left), std::move(right));
        bin->line  = ln;
        left       = std::move(bin);
    }
    return left;
}

// ─────────────────────────────────────────────────────────────────────────────
// parseFactor()
//   Factor → '(' Expr ')'
//          | ID '[' Expr ']'
//          | ID
//          | NUMBER
// ─────────────────────────────────────────────────────────────────────────────
std::unique_ptr<ASTNode> Parser::parseFactor() {
    if (check(TokenType::LPAREN)) {
        advance();
        auto expr = parseExpr();
        expect(TokenType::RPAREN, "parenthesised expression");
        return expr;
    }

    if (check(TokenType::ID)) {
        Token idTok = advance();
        // Array access?
        if (check(TokenType::LBRACKET)) {
            advance();   // consume '['
            ensureArray(idTok.lexeme);
            auto idx = parseExpr();
            expect(TokenType::RBRACKET, "array subscript");
            auto node = std::make_unique<ArrayAccessNode>(idTok.lexeme, std::move(idx));
            node->line = idTok.line;
            return node;
        }
        ensureVariable(idTok.lexeme);
        auto node = std::make_unique<IdentifierNode>(idTok.lexeme);
        node->line = idTok.line;
        return node;
    }

    if (check(TokenType::NUMBER)) {
        Token numTok = advance();
        auto node    = std::make_unique<NumberNode>(std::stoi(numTok.lexeme));
        node->line   = numTok.line;
        return node;
    }

    std::ostringstream oss;
    oss << "Syntax error at line " << current().line
        << ", col " << current().column
        << ": unexpected token '" << current().lexeme
        << "' in expression";
    throw ParseError(oss.str(), current().line, current().column);
}
