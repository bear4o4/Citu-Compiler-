enum class TokenType {
    SHRO, KHATAM, JABTAK, AGAR, MIELO, LIKHO,
    ID, NUMBER,
    RELOP_LT, RELOP_GT, RELOP_EQ, RELOP_LE, RELOP_GE,
    ASSIGN, PLUS, MINUS, STAR, SLASH,
    LPAREN, RPAREN, LBRACKET, RBRACKET, SEMI,
    END_OF_FILE
};

struct Token {
    TokenType type;
    std::string lexeme;   // original text
    int line;
    int column;
    // optional: int numericValue; // for NUMBER tokens
};