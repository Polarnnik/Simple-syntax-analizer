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

    while (Peek().type != TokenType::EndOfFile) {
        size_t indexBeforeParse = currentTokenIndex_;

        ParseSTART();

        if (Peek().type != TokenType::EndOfFile && currentTokenIndex_ == indexBeforeParse) {
            if (errors_.empty() || (errors_.back().position != Peek().position || errors_.back().foundType != Peek().type) ) {
                ReportError("Парсер не может продолжить с текущего токена, пропуск", Peek());
            }
            Consume();
        }
    }
}

const std::vector<SyntaxError>& SyntaxAnalyzer::GetErrors() const {
    return errors_;
}

void SyntaxAnalyzer::ParseSTART() {
    if (!Match(TokenType::ScannerKeyword)) {
        Synchronize({TokenType::Identifier, TokenType::Equals, TokenType::NewKeyword, TokenType::Semicolon, TokenType::ScannerKeyword, TokenType::EndOfFile});
        if (Peek().type != TokenType::Identifier &&
            Peek().type != TokenType::Equals &&
            Peek().type != TokenType::NewKeyword &&
            Peek().type != TokenType::Semicolon &&
            Peek().type != TokenType::ScannerKeyword) {
            return;
        }
    }
    ParseVAR();
}

void SyntaxAnalyzer::ParseVAR() {
    if (!Match(TokenType::Identifier)) {
        Synchronize({TokenType::Equals, TokenType::NewKeyword, TokenType::Semicolon, TokenType::ScannerKeyword, TokenType::EndOfFile});
        if (Peek().type != TokenType::Equals && Peek().type != TokenType::NewKeyword) {
            return;
        }
    }

    if (!Match(TokenType::Equals)) {
        Synchronize({TokenType::NewKeyword, TokenType::Semicolon, TokenType::ScannerKeyword, TokenType::EndOfFile});
        if (Peek().type != TokenType::NewKeyword) {
            return;
        }
    }
    ParseNEW();
}

void SyntaxAnalyzer::ParseNEW() {
    if (!Match(TokenType::NewKeyword)) {
        Synchronize({TokenType::ScannerKeyword, TokenType::LParen, TokenType::Semicolon, TokenType::EndOfFile});
        if (Peek().type != TokenType::ScannerKeyword) {
            return;
        }
    }
    ParseSCANNER_Rule();
}


void SyntaxAnalyzer::ParseSCANNER_Rule() {
    if (!Match(TokenType::ScannerKeyword)) {
        Synchronize({TokenType::LParen, TokenType::Semicolon, TokenType::EndOfFile});
        if (Peek().type != TokenType::LParen) {
            return;
        }
    }
    ParseOPENING_PARENTHESIS();
}

void SyntaxAnalyzer::ParseOPENING_PARENTHESIS() {
    if (!Match(TokenType::LParen)) {
        Synchronize({TokenType::Identifier, TokenType::StringLiteral, TokenType::RParen});
    }
    ParseARG_TYPE();
}

void SyntaxAnalyzer::ParseSECOND_VAR() {
    if (!Match(TokenType::Identifier)) {
        Synchronize({TokenType::RParen, TokenType::Semicolon, TokenType::EndOfFile});
        if (Peek().type != TokenType::RParen) {
            return;
        }
    }

    if (!Match(TokenType::RParen)) {
        Synchronize({TokenType::Semicolon, TokenType::EndOfFile});
    }
    ParseEND();
}

void SyntaxAnalyzer::ParseARG_TYPE() {
    if (Check(TokenType::Identifier)) {
        ParseVAR_IN_PARENS();
    } else if (Check(TokenType::StringLiteral)) {
        Consume(); // Пропускаем строковый литерал
        if (!Match(TokenType::RParen)) {
            ReportError("Ожидалась ')' после строкового литерала", Peek());
        }
        ParseEND();
    } else if (Match(TokenType::RParen)) {
        ParseEND();
    } else {
        ReportError("Ожидался идентификатор, строка или ')'", Peek());
        Synchronize({TokenType::Semicolon});
    }
}

void SyntaxAnalyzer::ParseVAR_IN_PARENS() {
    // Потребляем первый идентификатор
    if (!Match(TokenType::Identifier)) {
        ReportError("Ожидался идентификатор", Peek());
    }

    // Дополнительные идентификаторы (опционально)
    while (Check(TokenType::Identifier)) {
        Consume();
    }

    // Проверяем закрывающую скобку
    if (!Match(TokenType::RParen)) {
        ReportError("Ожидалась ')' после идентификаторов", Peek());
    }
    ParseEND();
}


void SyntaxAnalyzer::ParseEND() {
    if (!Match(TokenType::Semicolon)) {
        Synchronize({TokenType::EndOfFile});
        if (Check(TokenType::Semicolon)) {
            Consume();
        }
    }
}

bool SyntaxAnalyzer::Match(TokenType expectedType) {
    size_t indexBeforeSkip = currentTokenIndex_;
    SkipErrorTokens();
    bool anErrorTokenWasSkipped = (currentTokenIndex_ > indexBeforeSkip);

    if (expectedType == TokenType::EndOfFile) {
        if (Peek().type == TokenType::EndOfFile) {
            return true;
        }
        if (anErrorTokenWasSkipped) {
            LexicalToken lastSkipped = Previous();
            std::string msg = "Ожидался Конец файла, но получен ErrorToken ('" + lastSkipped.value + "') перед " + TokenTypeToString(Peek().type);
            ReportError(msg, Peek().position, Peek().line, Peek().column, Peek().value.length(), TokenType::ErrorToken, lastSkipped.value);
        } else {
            ReportError("Ожидался Конец файла", Peek());
        }
        return false;
    }

    if (Peek().type == TokenType::EndOfFile) {
        LexicalToken eofToken = Peek();
        if (anErrorTokenWasSkipped) {
            LexicalToken lastSkipped = Previous();
            std::string msg = "Ожидался " + TokenTypeToString(expectedType) +
                              ", но получен ErrorToken ('" + lastSkipped.value + "') и затем достигнут конец файла";
            ReportError(msg, eofToken.position, eofToken.line, eofToken.column, 1, TokenType::ErrorToken, lastSkipped.value);
        } else {
            LexicalToken errTokenForReport = PreviousOptional().value_or(eofToken);
            ReportError("Ожидался " + TokenTypeToString(expectedType) + ", но достигнут конец файла", errTokenForReport);
        }
        return false;
    }

    if (Check(expectedType)) {
        Consume();
        return true;
    }

    if (anErrorTokenWasSkipped) {
        LexicalToken lastSkippedErrorToken = Previous();

        std::string msg = "Ожидался " + TokenTypeToString(expectedType) +
                          ", но получен " + TokenTypeToString(TokenType::ErrorToken);

        std::string reportedFoundValue = lastSkippedErrorToken.value;
        if (Peek().type == TokenType::LParen && !Peek().value.empty()) {
            reportedFoundValue += Peek().value;
        }

        ReportError(msg, Peek().position, Peek().line, Peek().column,
                    Peek().value.length(),
                    TokenType::ErrorToken,
                    reportedFoundValue);
    } else {
        std::string errMsg = "Ожидался " + TokenTypeToString(expectedType) +
                             ", но получен " + TokenTypeToString(Peek().type);
        ReportError(errMsg, Peek());
    }
    return false;
}

void SyntaxAnalyzer::SkipErrorTokens() {
    while (!IsAtEndRaw() && tokens_[currentTokenIndex_].type == TokenType::ErrorToken) {
        currentTokenIndex_++;
    }
}


bool SyntaxAnalyzer::Check(TokenType type) const {
    if (IsAtEndRaw()) return type == TokenType::EndOfFile;
    return Peek().type == type;
}


LexicalToken SyntaxAnalyzer::Consume() {
    if (Peek().type != TokenType::EndOfFile) {
        currentTokenIndex_++;
    }
    return Previous();
}

const LexicalToken& SyntaxAnalyzer::Peek() const {
    if (currentTokenIndex_ >= tokens_.size()) {
        return tokens_.back();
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

bool SyntaxAnalyzer::IsAtEndRaw() const {
    return currentTokenIndex_ >= tokens_.size();
}


bool SyntaxAnalyzer::IsAtEnd() const {
    return Peek().type == TokenType::EndOfFile;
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
    if (Peek().type == TokenType::EndOfFile) return;

    if (recoverySet.find(Peek().type) == recoverySet.end()) {
        Consume();
    }

    while (Peek().type != TokenType::EndOfFile) {
        if (recoverySet.count(Peek().type)) {
            return;
        }
        if (Peek().type == TokenType::Semicolon) {
            return;
        }
        Consume();
    }
}
