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
        
        char c = peek();
        
        switch (c)
        {
            case '{': advance(); tokens.push_back(makeToken(TokenType::LBrace, "{")); break;
            case '}': advance(); tokens.push_back(makeToken(TokenType::RBrace, "}")); break;
            case '(': advance(); tokens.push_back(makeToken(TokenType::LParen, "(")); break;
            case ')': advance(); tokens.push_back(makeToken(TokenType::RParen, ")")); break;
            case '[': advance(); tokens.push_back(makeToken(TokenType::LBracket, "[")); break;
            case ']': advance(); tokens.push_back(makeToken(TokenType::RBracket, "]")); break;
            case '<': advance(); tokens.push_back(makeToken(TokenType::LAngle, "<")); break;
            case '>': advance(); tokens.push_back(makeToken(TokenType::RAngle, ">")); break;
            case ',': advance(); tokens.push_back(makeToken(TokenType::Comma, ",")); break;
            case ';': advance(); tokens.push_back(makeToken(TokenType::Semicolon, ";")); break;
            case ':': advance(); tokens.push_back(makeToken(TokenType::Colon, ":")); break;
            case '/': 
                advance(); // consume first '/'
                if (peek() == '/')
                {
                    // Single line comment
                    while (!isAtEnd() && peek() != '\n') advance();
                }
                else
                {
                    tokens.push_back(makeToken(TokenType::Slash, "/")); 
                }
                break;
            case '*': advance(); tokens.push_back(makeToken(TokenType::Asterisk, "*")); break;
            case '.':
                advance(); // consume '.'
                if (peek() == '.' && peek(1) == '.')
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
                advance(); // consume '"'
                tokens.push_back(stringLiteral());
                break;
            default:
                if (std::isdigit(c))
                {
                    tokens.push_back(number());
                }
                else if (std::isalpha(c) || c == '#') // handle C#, F# etc.
                {
                    tokens.push_back(identifierOrKeyword());
                }
                else
                {
                    advance();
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
    
    if (isAtEnd())
    {
        throw std::runtime_error("Unterminated string literal at line " + std::to_string(line));
    }
    
    advance(); // consume closing quote
    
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
