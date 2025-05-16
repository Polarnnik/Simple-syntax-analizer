#include "syntac_analizer.h"
#include <stdexcept>
#include <iostream>

SyntaxAnalyzer::SyntaxAnalyzer() : currentTokenIndex_(0) {}

void SyntaxAnalyzer::Parse(const std::vector<LexicalToken>& tokens) {
    tokens_ = tokens;
    if (tokens_.empty() || tokens_.back().type != TokenType::EndOfFile) {
        size_t lastPos = tokens_.empty() ? 0 : tokens_.back().position + tokens_.back().value.length();
        size_t lastLine = tokens_.empty() ? 1 : tokens_.back().line;
        size_t lastCol = tokens_.empty() ? 1 : tokens_.back().column + tokens_.back().value.length();
        tokens_.emplace_back(TokenType::EndOfFile, "", lastPos, lastLine, lastCol);
    }
    currentTokenIndex_ = 0;
    errors_.clear();

    while (!IsAtEnd() && Peek().type != TokenType::EndOfFile) {
        size_t indexBeforeParseS = currentTokenIndex_;

        ParseS();

        if (!IsAtEnd() && currentTokenIndex_ == indexBeforeParseS) {
            ReportError("Парсер не может продолжить с текущего токена, пропуск", Peek());
            Consume();
        }
    }
}


const std::vector<SyntaxError>& SyntaxAnalyzer::GetErrors() const {
    return errors_;
}

void SyntaxAnalyzer::ParseS() {
    ParseV();

    if (Match(TokenType::Equals)) {
        ParseI();
    } else {
        Synchronize({TokenType::NewKeyword, TokenType::Semicolon});
        if (Check(TokenType::NewKeyword)) {
            ParseI();
        }
        else if (!errors_.empty() && errors_.back().foundType == TokenType::Equals && Peek().type == TokenType::NewKeyword) {
            ParseI();
        } else {
            return;
        }
    }

    if (!Match(TokenType::Semicolon)) {
    }
}


void SyntaxAnalyzer::ParseV() {
    if (!Match(TokenType::ScannerKeyword)) {
        Consume();
        Synchronize({TokenType::Identifier, TokenType::Equals});
        if (Check(TokenType::Identifier)) {
            Match(TokenType::Identifier);
        } else if (!Check(TokenType::Equals)) {
            return;
        }
        return;
    }

    if (!Match(TokenType::Identifier)) {
        Synchronize({TokenType::Equals});
        return;
    }
}


void SyntaxAnalyzer::ParseI() {
    if (!Match(TokenType::NewKeyword)) {
        Synchronize({TokenType::ScannerKeyword, TokenType::Semicolon});
        if (Check(TokenType::ScannerKeyword)) {
            ParseC();
        } else {
            return;
        }
    } else {
        ParseC();
    }
}


void SyntaxAnalyzer::ParseC() {
    if (!Match(TokenType::ScannerKeyword)) {
        Synchronize({TokenType::LParen, TokenType::Semicolon});
        if (!Check(TokenType::LParen)) {
            return;
        }
    }

    if (!Match(TokenType::LParen)) {
        Synchronize({TokenType::Identifier, TokenType::StringLiteral, TokenType::RParen, TokenType::Semicolon});
        if (Check(TokenType::Identifier) || Check(TokenType::StringLiteral)) {
            ParseR();
        } else if (Check(TokenType::RParen)) {
            Match(TokenType::RParen);
            return;
        } else {
            return;
        }
    } else {
        ParseR();
    }


    if (!Match(TokenType::RParen)) {
        Synchronize({TokenType::Semicolon});
    }
}


void SyntaxAnalyzer::ParseR() {
    if (Check(TokenType::Identifier)) {
        Match(TokenType::Identifier);
    } else if (Check(TokenType::StringLiteral)) {
        Match(TokenType::StringLiteral);
    } else if (Check(TokenType::RParen)) {
    } else {
        ReportError("Ожидался Идентификатор, Строковый литерал или ')' внутри Scanner()", Peek());
        Synchronize({TokenType::RParen, TokenType::Semicolon});
    }
}

bool SyntaxAnalyzer::Match(TokenType expectedType) {
    if (expectedType == TokenType::EndOfFile) {
        if (IsAtEnd() || Peek().type == TokenType::EndOfFile) {
            return true;
        } else {
            ReportError("Ожидался Конец файла", Peek());
            return false;
        }
    }

    if (IsAtEnd() || Peek().type == TokenType::EndOfFile) {
        LexicalToken errToken = Previous();
        if (errToken.type == TokenType::Unknown && errToken.value == "ErrorNoPrevious") {
            errToken = Peek();
            if (errToken.type != TokenType::EndOfFile) {
                errToken = LexicalToken(TokenType::Unknown, "", 0, 1, 1);
            }
        }
        ReportError("Ожидался " + TokenTypeToString(expectedType) + ", но достигнут конец файла", errToken);
        return false;
    }

    if (Check(expectedType)) {
        Consume();
        return true;
    }

    std::string errMsg = "Ожидался " + TokenTypeToString(expectedType) +
                         ", но получен " + TokenTypeToString(Peek().type);
    if (Peek().type == TokenType::Identifier && !Peek().value.empty()) {
        errMsg += " ('" + Peek().value + "')";
    }
    ReportError(errMsg, Peek());
    return false;
}


bool SyntaxAnalyzer::Check(TokenType type) const {
    if (IsAtEnd()) {
        return type == TokenType::EndOfFile;
    }
    return Peek().type == type;
}


LexicalToken SyntaxAnalyzer::Consume() {
    if (!IsAtEnd() && Peek().type != TokenType::EndOfFile) {
        currentTokenIndex_++;
    }
    return Previous();
}

const LexicalToken& SyntaxAnalyzer::Peek() const {
    if (currentTokenIndex_ >= tokens_.size()) {
        static LexicalToken staticEof(TokenType::EndOfFile, "",
                                      (tokens_.empty() ? 0 : tokens_.back().position + tokens_.back().value.length()),
                                      (tokens_.empty() ? 1 : tokens_.back().line),
                                      (tokens_.empty() ? 1 : tokens_.back().column + tokens_.back().value.length()));
        return tokens_.empty() ? staticEof : tokens_.back();
    }
    return tokens_[currentTokenIndex_];
}

std::optional<LexicalToken> SyntaxAnalyzer::PreviousOptional() const {
    if (currentTokenIndex_ == 0 || tokens_.empty()) {
        return std::nullopt;
    }
    if (currentTokenIndex_ <= tokens_.size()) {
        return tokens_[currentTokenIndex_ - 1];
    }
    return std::nullopt;
}

LexicalToken SyntaxAnalyzer::Previous() const {
    auto optPrev = PreviousOptional();
    if (optPrev) {
        return *optPrev;
    }
    return LexicalToken(TokenType::Unknown, "ErrorNoPrevious", 0, 1, 1);
}

bool SyntaxAnalyzer::IsAtEnd() const {
    return currentTokenIndex_ >= tokens_.size() || (tokens_[currentTokenIndex_].type == TokenType::EndOfFile);
}

void SyntaxAnalyzer::ReportError(const std::string& message, const LexicalToken& offendingToken) {
    size_t length = offendingToken.value.empty() ? 1 : offendingToken.value.length();
    if (offendingToken.type == TokenType::EndOfFile) {
        length = 1;
    }
    if (offendingToken.type == TokenType::Unknown && offendingToken.value == "ErrorNoPrevious") {
        errors_.emplace_back(message, 0, 1, 1, 1, offendingToken.type, "");
        return;
    }

    errors_.emplace_back(message, offendingToken.position, offendingToken.line, offendingToken.column,
                         length,
                         offendingToken.type, offendingToken.value);
}

void SyntaxAnalyzer::ReportError(const std::string& message, size_t position, size_t line, size_t column, size_t length, TokenType foundType, const std::string& foundValue) {
    errors_.emplace_back(message, position, line, column, length, foundType, foundValue);
}


void SyntaxAnalyzer::Synchronize(const std::set<TokenType>& recoverySet) {
    if (IsAtEnd() || Peek().type == TokenType::EndOfFile) return;

    if (recoverySet.find(Peek().type) == recoverySet.end()) {
        Consume();
    }


    while (!IsAtEnd() && Peek().type != TokenType::EndOfFile) {
        if (recoverySet.count(Peek().type)) {
            return;
        }

        if (Peek().type == TokenType::Semicolon) {
            return;
        }
        Consume();
    }
}
