#include "lexer.h"
#include <cctype>
#include <unordered_map>
#include <sstream>

// ─────────────────────────────────────────────────────────────────────────────
// advance(): consume one character, update line/col tracking
// ─────────────────────────────────────────────────────────────────────────────
char Lexer::advance() {
    char c = src_[pos_++];
    if (c == '\n') { ++line_; col_ = 1; }
    else           { ++col_; }
    return c;
}

// ─────────────────────────────────────────────────────────────────────────────
// skipWhitespaceAndComments(): eat spaces, tabs, newlines, and # comments
// ─────────────────────────────────────────────────────────────────────────────
void Lexer::skipWhitespaceAndComments() {
    while (!atEnd()) {
        char c = peek();
        if (c == '#') {                        // single-line comment
            while (!atEnd() && peek() != '\n') advance();
        } else if (std::isspace(static_cast<unsigned char>(c))) {
            advance();
        } else {
            break;
        }
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// keyword(): map a word to its keyword token type, or ID if unknown
// ─────────────────────────────────────────────────────────────────────────────
TokenType Lexer::keyword(const std::string& word) {
    static const std::unordered_map<std::string, TokenType> kw = {
        {"shro",   TokenType::SHRO  },
        {"khatam", TokenType::KHATAM},
        {"jabtak", TokenType::JABTAK},
        {"agar",   TokenType::AGAR  },
        {"mielo",  TokenType::MIELO },
        {"likho",  TokenType::LIKHO },
    };
    auto it = kw.find(word);
    return (it != kw.end()) ? it->second : TokenType::ID;
}

Token Lexer::makeToken(TokenType t, const std::string& lexeme, int startLine, int startCol) const {
    return Token{ t, lexeme, startLine, startCol };
}

// ─────────────────────────────────────────────────────────────────────────────
// scanIdentifierOrKeyword()
// ─────────────────────────────────────────────────────────────────────────────
Token Lexer::scanIdentifierOrKeyword() {
    int startLine = line_, startCol = col_;
    std::string lexeme;
    while (!atEnd() && (std::isalnum(static_cast<unsigned char>(peek())) || peek() == '_'))
        lexeme += advance();
    TokenType t = keyword(lexeme);
    return makeToken(t, lexeme, startLine, startCol);
}

// ─────────────────────────────────────────────────────────────────────────────
// scanNumber(): integer literal [0-9]+
// ─────────────────────────────────────────────────────────────────────────────
Token Lexer::scanNumber() {
    int startLine = line_, startCol = col_;
    std::string lexeme;
    while (!atEnd() && std::isdigit(static_cast<unsigned char>(peek())))
        lexeme += advance();
    return makeToken(TokenType::NUMBER, lexeme, startLine, startCol);
}

// ─────────────────────────────────────────────────────────────────────────────
// scanOperatorOrDelimiter(): handles all operator / punctuation tokens
// ─────────────────────────────────────────────────────────────────────────────
Token Lexer::scanOperatorOrDelimiter() {
    int startLine = line_, startCol = col_;
    char c = advance();

    // Two-character operators
    if (c == '<' && peek() == '=') { advance(); return makeToken(TokenType::RELOP_LE, "<=", startLine, startCol); }
    if (c == '>' && peek() == '=') { advance(); return makeToken(TokenType::RELOP_GE, ">=", startLine, startCol); }
    if (c == '=' && peek() == '=') { advance(); return makeToken(TokenType::RELOP_EQ, "==", startLine, startCol); }

    // Single-character
    switch (c) {
        case '<': return makeToken(TokenType::RELOP_LT, "<",  startLine, startCol);
        case '>': return makeToken(TokenType::RELOP_GT, ">",  startLine, startCol);
        case '=': return makeToken(TokenType::ASSIGN,   "=",  startLine, startCol);
        case '+': return makeToken(TokenType::PLUS,     "+",  startLine, startCol);
        case '-': return makeToken(TokenType::MINUS,    "-",  startLine, startCol);
        case '*': return makeToken(TokenType::STAR,     "*",  startLine, startCol);
        case '/': return makeToken(TokenType::SLASH,    "/",  startLine, startCol);
        case '(': return makeToken(TokenType::LPAREN,   "(",  startLine, startCol);
        case ')': return makeToken(TokenType::RPAREN,   ")",  startLine, startCol);
        case '[': return makeToken(TokenType::LBRACKET, "[",  startLine, startCol);
        case ']': return makeToken(TokenType::RBRACKET, "]",  startLine, startCol);
        case ';': return makeToken(TokenType::SEMI,     ";",  startLine, startCol);
        default: {
            std::ostringstream oss;
            oss << "Unexpected character '" << c << "' at line " << startLine << ", col " << startCol;
            throw LexerError(oss.str(), startLine, startCol);
        }
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// tokenize(): main entry point — returns complete token list with EOF sentinel
// ─────────────────────────────────────────────────────────────────────────────
std::vector<Token> Lexer::tokenize() {
    std::vector<Token> tokens;

    while (true) {
        skipWhitespaceAndComments();
        if (atEnd()) break;

        char c = peek();
        if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
            tokens.push_back(scanIdentifierOrKeyword());
        } else if (std::isdigit(static_cast<unsigned char>(c))) {
            tokens.push_back(scanNumber());
        } else {
            tokens.push_back(scanOperatorOrDelimiter());
        }
    }

    // EOF sentinel
    tokens.push_back(makeToken(TokenType::END_OF_FILE, "", line_, col_));
    return tokens;
}
