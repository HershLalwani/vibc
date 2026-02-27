#pragma once

#include "AST.h"
#include "Lexer.h"
#include <vector>
#include <memory>
#include <stdexcept>

namespace vibc
{

class ParseError : public std::runtime_error
{
public:
    ParseError(const juce::String& message, int line, int col)
        : std::runtime_error(message.toStdString()), line(line), column(col)
    {}
    
    int line;
    int column;
};

class Parser
{
public:
    Parser(const std::vector<Token>& tokens);
    
    std::unique_ptr<Program> parse();

private:
    const Token& peek(int offset = 0) const;
    const Token& advance();
    const Token& consume(TokenType type, const juce::String& errorMessage);
    bool match(TokenType type);
    bool check(TokenType type) const;
    bool isAtEnd() const;

    std::unique_ptr<ImportStmt> parseImport();
    std::unique_ptr<HeaderStmt> parseHeader();
    std::unique_ptr<TrackStmt> parseTrack();
    std::unique_ptr<PlayStmt> parsePlayStmt();
    Note parseNote();

    std::vector<Token> tokens;
    int current = 0;
};

} // namespace vibc
