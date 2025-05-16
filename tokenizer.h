// tokenizer.h
#ifndef TOKENIZER_H
#define TOKENIZER_H

#include "parser_types.h"
#include <string>
#include <vector>
#include <unordered_map>

class Tokenizer {
public:
    explicit Tokenizer(std::string source);
    std::vector<LexicalToken> Tokenize();
    const std::vector<SyntaxError>& GetErrors() const;

private:
    std::string source_;
    std::vector<LexicalToken> tokens_;
    std::vector<SyntaxError> errors_;

    size_t startPos_ = 0;
    size_t currentPos_ = 0;
    size_t currentLine_ = 1;
    size_t lineStartPos_ = 0;

    size_t tokenStartLine_ = 1;
    size_t tokenStartColumn_ = 1;

    static const std::unordered_map<std::string, TokenType> keywords;

    bool IsAtEnd() const;
    char Advance();
    char Peek() const;
    char PeekNext() const;

    void ScanToken();
    void ScanIdentifierOrKeyword();
    void ScanString();

    // Вспомогательные функции
    bool IsValidIdentifierChar(char ch) const;
    bool IsTokenDelimiter(char ch) const;

    void AddToken(TokenType type);
    void AddToken(TokenType type, std::string value);

    void ReportError(const std::string& message, size_t position, size_t length = 1);
};

#endif // TOKENIZER_H
