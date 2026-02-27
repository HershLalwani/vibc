#include "Lexer.h"

namespace vibc
{

Lexer::Lexer(const juce::String& sourceCode)
    : source(sourceCode)
{
}

std::vector<Token> Lexer::tokenize()
{
    std::vector<Token> tokens;
    
    while (!isAtEnd())
    {
        skipWhitespace();
        if (isAtEnd()) break;
        
        char c = advance();
        
        switch (c)
        {
            case '{': tokens.push_back(makeToken(TokenType::LBrace, "{")); break;
            case '}': tokens.push_back(makeToken(TokenType::RBrace, "}")); break;
            case '(': tokens.push_back(makeToken(TokenType::LParen, "(")); break;
            case ')': tokens.push_back(makeToken(TokenType::RParen, ")")); break;
            case '[': tokens.push_back(makeToken(TokenType::LBracket, "[")); break;
            case ']': tokens.push_back(makeToken(TokenType::RBracket, "]")); break;
            case '<': tokens.push_back(makeToken(TokenType::LAngle, "<")); break;
            case '>': tokens.push_back(makeToken(TokenType::RAngle, ">")); break;
            case ',': tokens.push_back(makeToken(TokenType::Comma, ",")); break;
            case ';': tokens.push_back(makeToken(TokenType::Semicolon, ";")); break;
            case ':': tokens.push_back(makeToken(TokenType::Colon, ":")); break;
            case '/': 
                if (peek(0) == '/')
                {
                    // Single line comment
                    while (!isAtEnd() && peek() != '\n') advance();
                }
                else
                {
                    tokens.push_back(makeToken(TokenType::Slash, "/")); 
                }
                break;
            case '*': tokens.push_back(makeToken(TokenType::Asterisk, "*")); break;
            case '.':
                if (peek(0) == '.' && peek(1) == '.')
                {
                    advance();
                    advance();
                    tokens.push_back(makeToken(TokenType::Ellipsis, "..."));
                }
                else
                {
                    tokens.push_back(makeToken(TokenType::Dot, "."));
                }
                break;
            case '"':
                tokens.push_back(stringLiteral());
                break;
            default:
                if (std::isdigit(c))
                {
                    currentPos--; // un-advance
                    column--;
                    tokens.push_back(number());
                }
                else if (std::isalpha(c) || c == '#') // handle C#, F# etc.
                {
                    currentPos--;
                    column--;
                    tokens.push_back(identifierOrKeyword());
                }
                else
                {
                    tokens.push_back(makeToken(TokenType::Unknown, juce::String::charToString(c)));
                }
                break;
        }
    }
    
    tokens.push_back(makeToken(TokenType::EndOfFile, ""));
    return tokens;
}

char Lexer::peek(int offset) const
{
    if (currentPos + offset >= source.length()) return '\0';
    return source[currentPos + offset];
}

char Lexer::advance()
{
    char c = source[currentPos++];
    if (c == '\n')
    {
        line++;
        column = 1;
    }
    else
    {
        column++;
    }
    return c;
}

bool Lexer::match(char expected)
{
    if (isAtEnd()) return false;
    if (source[currentPos] != expected) return false;
    advance();
    return true;
}

bool Lexer::isAtEnd() const
{
    return currentPos >= source.length();
}

void Lexer::skipWhitespace()
{
    while (!isAtEnd())
    {
        char c = peek();
        if (c == ' ' || c == '\r' || c == '\t' || c == '\n')
        {
            advance();
        }
        else
        {
            break;
        }
    }
}

Token Lexer::makeToken(TokenType type, const juce::String& text)
{
    return {type, text, line, column - text.length()};
}

Token Lexer::number()
{
    int startCol = column;
    juce::String text;
    while (!isAtEnd() && std::isdigit(peek()))
    {
        text += advance();
    }
    return {TokenType::Number, text, line, startCol};
}

Token Lexer::stringLiteral()
{
    int startCol = column - 1; // includes quote
    juce::String text;
    while (!isAtEnd() && peek() != '"')
    {
        text += advance();
    }
    if (!isAtEnd()) advance(); // consume closing quote
    
    return {TokenType::StringLiteral, text, line, startCol};
}

Token Lexer::identifierOrKeyword()
{
    int startCol = column;
    juce::String text;
    
    // Allows alphanumerics and '#', 'b', 'n' for sharp/flat/natural in notes
    while (!isAtEnd() && (std::isalnum(peek()) || peek() == '#' || peek() == 'b' || peek() == 'n' || peek() == '_'))
    {
        // Safety to avoid consuming normal 'b' as flat if it's the start of a word
        if ((peek() == 'b' || peek() == 'n' || peek() == '#') && text.isEmpty()) {
             text += advance();
             continue;
        }
        text += advance();
    }
    
    TokenType type = TokenType::Identifier;
    if (text == "import" || text == "header" || text == "track" || text == "for" || text == "from" || text == "as")
    {
        type = TokenType::Keyword;
    }
    
    return {type, text, line, startCol};
}

} // namespace vibc
