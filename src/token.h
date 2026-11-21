#pragma once
#include <string>

enum class TokenType {
    // Keywords
    SHRO, KHATAM, JABTAK, AGAR, MIELO, LIKHO,
    // Literals & Identifiers
    ID, NUMBER,
    // Relational operators
    RELOP_LT, RELOP_GT, RELOP_EQ, RELOP_LE, RELOP_GE,
    // Assignment & Arithmetic operators
    ASSIGN, PLUS, MINUS, STAR, SLASH,
    // Delimiters
    LPAREN, RPAREN, LBRACKET, RBRACKET, SEMI,
    // Sentinel
    END_OF_FILE
};

// Returns the string name of a TokenType (for JSON output)
inline std::string tokenTypeName(TokenType t) {
    switch (t) {
        case TokenType::SHRO:        return "SHRO";
        case TokenType::KHATAM:      return "KHATAM";
        case TokenType::JABTAK:      return "JABTAK";
        case TokenType::AGAR:        return "AGAR";
        case TokenType::MIELO:       return "MIELO";
        case TokenType::LIKHO:       return "LIKHO";
        case TokenType::ID:          return "ID";
        case TokenType::NUMBER:      return "NUMBER";
        case TokenType::RELOP_LT:    return "RELOP_LT";
        case TokenType::RELOP_GT:    return "RELOP_GT";
        case TokenType::RELOP_EQ:    return "RELOP_EQ";
        case TokenType::RELOP_LE:    return "RELOP_LE";
        case TokenType::RELOP_GE:    return "RELOP_GE";
        case TokenType::ASSIGN:      return "ASSIGN";
        case TokenType::PLUS:        return "PLUS";
        case TokenType::MINUS:       return "MINUS";
        case TokenType::STAR:        return "STAR";
        case TokenType::SLASH:       return "SLASH";
        case TokenType::LPAREN:      return "LPAREN";
        case TokenType::RPAREN:      return "RPAREN";
        case TokenType::LBRACKET:    return "LBRACKET";
        case TokenType::RBRACKET:    return "RBRACKET";
        case TokenType::SEMI:        return "SEMI";
        case TokenType::END_OF_FILE: return "END_OF_FILE";
        default:                     return "UNKNOWN";
    }
}

struct Token {
    TokenType   type;
    std::string lexeme;   // original text
    int         line;
    int         column;
};
