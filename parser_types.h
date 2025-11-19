// parser_types.h
#ifndef PARSER_TYPES_H
#define PARSER_TYPES_H

#include <string>
#include <vector>
#include <optional>

enum class TokenType {
    ScannerKeyword,
    NewKeyword,
    Identifier,
    Equals,
    Semicolon,
    LParen,
    RParen,
    StringLiteral,
    EndOfFile,
    Unknown,
    ErrorToken
};

inline std::string TokenTypeToString(TokenType type) {
    switch (type) {
    case TokenType::ScannerKeyword: return "'Scanner'";
    case TokenType::NewKeyword:     return "'new'";
    case TokenType::Identifier:     return "Identifier";
    case TokenType::Equals:         return "'='";
    case TokenType::Semicolon:      return "';'";
    case TokenType::LParen:         return "'LParen'";
    case TokenType::RParen:         return "'RParen'";
    case TokenType::StringLiteral:  return "String Literal";
    case TokenType::EndOfFile:      return "End of File";
    case TokenType::ErrorToken:     return "ErrorToken";
    case TokenType::Unknown:        return "Unknown Token";
    default:                        return "<?>";
    }
}

struct LexicalToken {
    TokenType type;
    std::string value;
    size_t position;
    size_t line;
    size_t column;

    LexicalToken(TokenType t = TokenType::Unknown, std::string v = "",
                 size_t pos = 0, size_t l = 1, size_t c = 1)
        : type(t), value(std::move(v)), position(pos), line(l), column(c) {}
};

struct SyntaxError {
    std::string message;
    size_t position;
    size_t line;
    size_t column;
    size_t length;
    TokenType foundType;
    std::string foundValue;

    SyntaxError(std::string msg, size_t pos, size_t l, size_t c, size_t len = 1,
                TokenType type = TokenType::Unknown, std::string val = "")
        : message(std::move(msg)), position(pos), line(l), column(c), length(len),
        foundType(type), foundValue(std::move(val)) {}

    SyntaxError(std::string msg, const LexicalToken& token, size_t len = 0)
        : message(std::move(msg)),
        position(token.position),
        line(token.line),
        column(token.column),
        length(len > 0 ? len : (token.value.empty() ? 1 : token.value.length())),
        foundType(token.type),
        foundValue(token.value)
    {}
};

#endif // PARSER_TYPES_H
