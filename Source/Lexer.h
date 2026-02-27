#pragma once

#include <JuceHeader.h>
#include <vector>

namespace vibc
{

enum class TokenType
{
    Keyword,      // import, header, track, for
    Identifier,   // ep, bass, C3, Eb3, ElectricPiano1, etc.
    Number,       // 4, 120, etc.
    StringLiteral,// "Lofi Study"
    
    LBrace,       // {
    RBrace,       // }
    LParen,       // (
    RParen,       // )
    LBracket,     // [
    RBracket,     // ]
    LAngle,       // <
    RAngle,       // >
    
    Comma,        // ,
    Semicolon,    // ;
    Colon,        // :
    Dot,          // .
    Slash,        // /
    Asterisk,     // *
    Ellipsis,     // ...
    
    EndOfFile,
    Unknown
};

struct Token
{
    TokenType type;
    juce::String text;
    int line;
    int column;
};

class Lexer
{
public:
    Lexer(const juce::String& sourceCode);
    
    std::vector<Token> tokenize();

private:
    char peek(int offset = 0) const;
    char advance();
    bool match(char expected);
    bool isAtEnd() const;
    void skipWhitespace();
    
    Token makeToken(TokenType type, const juce::String& text);
    Token number();
    Token stringLiteral();
    Token identifierOrKeyword();

    juce::String source;
    int currentPos = 0;
    int line = 1;
    int column = 1;
};

} // namespace vibc
