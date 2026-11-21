#pragma once
#include "token.h"
#include <string>
#include <vector>
#include <stdexcept>

// ─────────────────────────────────────────────────────────────────────────────
// LexerError: thrown when an unrecognised character is encountered
// ─────────────────────────────────────────────────────────────────────────────
struct LexerError : std::runtime_error {
    int line, column;
    LexerError(const std::string& msg, int l, int c)
        : std::runtime_error(msg), line(l), column(c) {}
};

// ─────────────────────────────────────────────────────────────────────────────
// Lexer: transforms source text into a flat vector of Token objects.
//
// Algorithm: single-pass, hand-written DFA.
//   • Whitespace (space, tab, \r, \n) is skipped.
//   • '#' begins a single-line comment, rest of line is skipped.
//   • Identifiers are matched longest-first; keyword table converts reserved
//     words to their specific token type.
//   • Multi-char operators (<= >= ==) are tried before single-char ones.
//   • A synthetic END_OF_FILE token is appended so the parser never reads
//     past the end of the token stream.
// ─────────────────────────────────────────────────────────────────────────────
class Lexer {
public:
    explicit Lexer(std::string source)
        : src_(std::move(source)), pos_(0), line_(1), col_(1) {}

    // Tokenise the entire source and return the token list.
    std::vector<Token> tokenize();

private:
    std::string src_;
    size_t      pos_;
    int         line_, col_;

    // ── character helpers ──────────────────────────────────────────────────
    bool   atEnd()         const { return pos_ >= src_.size(); }
    char   peek()          const { return atEnd() ? '\0' : src_[pos_]; }
    char   peekNext()      const { return (pos_+1 >= src_.size()) ? '\0' : src_[pos_+1]; }
    char   advance();
    void   skipWhitespaceAndComments();

    // ── token scanners ─────────────────────────────────────────────────────
    Token  scanIdentifierOrKeyword();
    Token  scanNumber();
    Token  scanOperatorOrDelimiter();

    // ── keyword table ─────────────────────────────────────────────────────
    static TokenType keyword(const std::string& word);

    // ── make a token at the saved start position ───────────────────────────
    Token makeToken(TokenType t, const std::string& lexeme, int startLine, int startCol) const;
};
