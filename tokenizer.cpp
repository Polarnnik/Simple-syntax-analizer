#include "tokenizer.h"
#include <cctype>
#include <iostream>

const std::unordered_map<std::string, TokenType> Tokenizer::keywords = {
    {"Scanner", TokenType::ScannerKeyword},
    {"new", TokenType::NewKeyword}
};

Tokenizer::Tokenizer(std::string source)
    : source_(std::move(source)), currentLine_(1), lineStartPos_(0),
    tokenStartLine_(1), tokenStartColumn_(1)
{}

std::vector<LexicalToken> Tokenizer::Tokenize() {
    tokens_.clear();
    errors_.clear();
    currentPos_ = 0;
    currentLine_ = 1;
    lineStartPos_ = 0;

    while (!IsAtEnd()) {
        startPos_ = currentPos_;
        tokenStartLine_ = currentLine_;
        tokenStartColumn_ = (currentPos_ - lineStartPos_) + 1;
        ScanToken();
    }

    tokens_.emplace_back(TokenType::EndOfFile, "", source_.length(),
                         currentLine_, (currentPos_ - lineStartPos_) + 1);
    return tokens_;
}

bool Tokenizer::IsAtEnd() const {
    return currentPos_ >= source_.length();
}

char Tokenizer::Advance() {
    if (IsAtEnd()) return '\0';
    char currentChar = source_[currentPos_];
    currentPos_++;

    if (currentChar == '\n') {
        currentLine_++;
        lineStartPos_ = currentPos_;
    }

    return currentChar;
}

char Tokenizer::Peek() const {
    if (IsAtEnd()) return '\0';
    return source_[currentPos_];
}

char Tokenizer::PeekNext() const {
    if (currentPos_ + 1 >= source_.length()) return '\0';
    return source_[currentPos_ + 1];
}

void Tokenizer::AddToken(TokenType type, std::string value) {
    tokens_.emplace_back(type, std::move(value), startPos_, tokenStartLine_, tokenStartColumn_);
}

void Tokenizer::AddToken(TokenType type) {
    std::string text = source_.substr(startPos_, currentPos_ - startPos_);
    AddToken(type, std::move(text));
}


const std::vector<SyntaxError>& Tokenizer::GetErrors() const {
    return errors_;
}

void Tokenizer::ReportError(const std::string& message, size_t position, size_t length) {
    if (position > source_.length()) position = source_.length();
    if (position + length > source_.length()) {
        length = (position <= source_.length()) ? source_.length() - position : 0;
    }

    std::string offendingValue = (length > 0) ? source_.substr(position, length) : "[EOF]";

    errors_.emplace_back(message, position, tokenStartLine_, tokenStartColumn_, length,
                         TokenType::Unknown, offendingValue);
}

void Tokenizer::ScanToken() {
    char c = Advance();
    if (c == '\0' && IsAtEnd()) return;

    switch (c) {
    case '=': AddToken(TokenType::Equals); break;
    case ';': AddToken(TokenType::Semicolon); break;
    case '(': AddToken(TokenType::LParen); break;
    case ')': AddToken(TokenType::RParen); break;

    case '"': ScanString(); break;

    case ' ':
    case '\r':
    case '\t':
    case '\n':
        break;

    default:
        if (std::isalpha(c)) {
            currentPos_--;
            ScanIdentifier();
        } else if (std::isdigit(c)) {
            ReportError("Числа не поддерживаються этой граматикой", startPos_, 1);
            while(std::isdigit(Peek())) Advance();
        } else {
            ReportError("Неожиданный символ", startPos_, 1);
        }
        break;
    }
}


void Tokenizer::ScanIdentifier() {
    while (std::isalnum(Peek())) {
        Advance();
    }
    std::string text = source_.substr(startPos_, currentPos_ - startPos_);
    TokenType type = TokenType::Identifier;
    auto keywordIt = keywords.find(text);
    if (keywordIt != keywords.end()) {
        type = keywordIt->second;
    }
    AddToken(type);
}

void Tokenizer::ScanString() {

    while (Peek() != '"' && !IsAtEnd()) {
        if (Peek() == '\n') {
            Advance();
        } else {
            Advance();
        }
    }

    if (IsAtEnd()) {
        ReportError("Незавершенная строка", startPos_, currentPos_ - startPos_);
        return;
    }

    Advance();

    std::string value = source_.substr(startPos_ + 1, currentPos_ - startPos_ - 2);
    AddToken(TokenType::StringLiteral, std::move(value));
}
