#pragma once
#include "token.h"
#include "ast.h"
#include "symbol_table.h"
#include <vector>
#include <memory>
#include <stdexcept>
#include <string>

// ─────────────────────────────────────────────────────────────────────────────
// ParseError: thrown on a syntax error; holds location info for diagnostics
// ─────────────────────────────────────────────────────────────────────────────
struct ParseError : std::runtime_error {
    int line, column;
    ParseError(const std::string& msg, int l, int c)
        : std::runtime_error(msg), line(l), column(c) {}
};

// ─────────────────────────────────────────────────────────────────────────────
// Parser
//
// Implements a hand-written recursive-descent parser for the Citu grammar:
//
//   Program        → SHRO Block KHATAM EOF
//   Block          → Statement* 
//   Statement      → AssignStmt SEMI
//                  | WhileStmt
//                  | IfStmt
//                  | PrintStmt SEMI
//   AssignStmt     → ID ( LBRACKET Expr RBRACKET )? ASSIGN ( MIELO LPAREN Expr RPAREN | Expr )
//   WhileStmt      → JABTAK LPAREN Condition RPAREN SHRO Block KHATAM
//   IfStmt         → AGAR LPAREN Condition RPAREN SHRO Block KHATAM
//   PrintStmt      → LIKHO LPAREN Expr RPAREN
//   Condition      → Expr RelOp Expr
//   Expr           → Term ( (PLUS | MINUS) Term )*
//   Term           → Factor ( (STAR | SLASH) Factor )*
//   Factor         → LPAREN Expr RPAREN
//                  | ID LBRACKET Expr RBRACKET
//                  | ID
//                  | NUMBER
//
// The parser simultaneously populates a SymbolTable (inserting every new
// identifier it encounters, as a simple VARIABLE; arrays detected by []).
// ─────────────────────────────────────────────────────────────────────────────
class Parser {
public:
    explicit Parser(std::vector<Token> tokens);

    std::unique_ptr<ProgramNode> parse();

    // The symbol table is built as a by-product of parsing.
    SymbolTable& symbolTable() { return symtab_; }

private:
    std::vector<Token> tokens_;
    size_t             pos_;
    SymbolTable        symtab_;

    // ── Token stream helpers ───────────────────────────────────────────────
    const Token& current() const;
    const Token& peek(int offset = 0) const;
    bool         check(TokenType t) const;
    Token        advance();
    Token        expect(TokenType t, const std::string& context);

    // ── Symbol-table helpers ───────────────────────────────────────────────
    void ensureVariable(const std::string& name);
    void ensureArray(const std::string& name);

    // ── Grammar rules ──────────────────────────────────────────────────────
    std::unique_ptr<BlockNode>      parseBlock();
    std::unique_ptr<ASTNode>        parseStatement();
    std::unique_ptr<AssignmentNode> parseAssignment();
    std::unique_ptr<WhileNode>      parseWhile();
    std::unique_ptr<IfNode>         parseIf();
    std::unique_ptr<PrintNode>      parsePrint();

    std::unique_ptr<ASTNode>  parseCondition();
    std::unique_ptr<ASTNode>  parseExpr();
    std::unique_ptr<ASTNode>  parseTerm();
    std::unique_ptr<ASTNode>  parseFactor();
};
