// SyntaxAnalyzer.h
#ifndef SYNTAX_ANALYZER_H
#define SYNTAX_ANALYZER_H

#include "parser_types.h"
#include <vector>
#include <string>
#include <set>
#include <optional>

class SyntaxAnalyzer {
public:
    SyntaxAnalyzer();

    void Parse(const std::vector<LexicalToken>& tokens);

    const std::vector<SyntaxError>& GetErrors() const;

private:
    std::vector<LexicalToken> tokens_;
    size_t currentTokenIndex_;
    std::vector<SyntaxError> errors_;

    void ParseS();
    void ParseV();
    void ParseI();
    void ParseC();
    void ParseR();

    bool Match(TokenType expectedType);
    bool Check(TokenType type) const;
    LexicalToken Consume();
    const LexicalToken& Peek() const;
    std::optional<LexicalToken> PreviousOptional() const;
    LexicalToken Previous() const;
    bool IsAtEnd() const;
    void ReportError(const std::string& message, const LexicalToken& offendingToken);
    void ReportError(const std::string& message, size_t position, size_t line, size_t column, size_t length, TokenType foundType, const std::string& foundValue = "");

    void Synchronize(const std::set<TokenType>& expected);
};

#endif
