#include "Parser.h"
#include <map>

namespace vibc
{

Parser::Parser(std::vector<Token> tokens)
    : tokens(std::move(tokens))
{
}

std::unique_ptr<Program> Parser::parse()
{
    auto program = std::make_unique<Program>();
    
    while (!isAtEnd())
    {
        if (check(TokenType::Keyword))
        {
            if (peek().text == "import")
            {
                program->imports.push_back(parseImport());
            }
            else if (peek().text == "header")
            {
                program->header = parseHeader();
            }
            else if (peek().text == "track")
            {
                program->tracks.push_back(parseTrack());
            }
            else
            {
                throw ParseError("Unexpected keyword: " + peek().text, peek().line, peek().column);
            }
        }
        else
        {
            throw ParseError("Unexpected token: " + peek().text, peek().line, peek().column);
        }
    }
    
    return program;
}

std::unique_ptr<ImportStmt> Parser::parseImport()
{
    consume(TokenType::Keyword, "Expected 'import'");
    
    auto stmt = std::make_unique<ImportStmt>();
    
    stmt->instrumentType = consume(TokenType::Identifier, "Expected instrument name").text;
    
    if ((check(TokenType::Keyword) || check(TokenType::Identifier)) && peek().text == "from") {
        advance(); // consume 'from'
        stmt->sourceFile = consume(TokenType::StringLiteral, "Expected file path after 'from'").text;
        stmt->isCustom = true;
    }
    
    if ((check(TokenType::Keyword) || check(TokenType::Identifier)) && peek().text == "as") {
        advance(); // consume 'as'
    }
    
    stmt->alias = consume(TokenType::Identifier, "Expected instrument alias").text;
    
    consume(TokenType::Semicolon, "Expected ';' after import statement");
    
    return stmt;
}

std::unique_ptr<HeaderStmt> Parser::parseHeader()
{
    consume(TokenType::Keyword, "Expected 'header'");
    consume(TokenType::LBrace, "Expected '{' after header");
    
    auto stmt = std::make_unique<HeaderStmt>();
    
    while (!check(TokenType::RBrace) && !isAtEnd())
    {
        juce::String key = consume(TokenType::Identifier, "Expected property name").text;
        consume(TokenType::Colon, "Expected ':' after property name");
        
        if (key == "title")
        {
            stmt->title = consume(TokenType::StringLiteral, "Expected string literal for title").text;
        }
        else if (key == "tempo")
        {
            stmt->tempo = consume(TokenType::Number, "Expected number for tempo").text.getIntValue();
            if (stmt->tempo <= 0 || stmt->tempo > 999)
            {
                throw ParseError("Tempo must be between 1 and 999", peek().line, peek().column);
            }
        }
        else
        {
            throw ParseError("Unknown header property: " + key, peek().line, peek().column);
        }
        
        consume(TokenType::Semicolon, "Expected ';' after property value");
    }
    
    consume(TokenType::RBrace, "Expected '}' after header properties");
    
    return stmt;
}

std::unique_ptr<TrackStmt> Parser::parseTrack()
{
    consume(TokenType::Keyword, "Expected 'track'");
    
    auto stmt = std::make_unique<TrackStmt>();
    stmt->alias = consume(TokenType::Identifier, "Expected track alias").text;
    
    consume(TokenType::LParen, "Expected '(' after track alias");
    
    stmt->timeSigNumerator = consume(TokenType::Number, "Expected time signature numerator").text.getIntValue();
    consume(TokenType::Slash, "Expected '/' in time signature");
    stmt->timeSigDenominator = consume(TokenType::Number, "Expected time signature denominator").text.getIntValue();
    
    if (stmt->timeSigNumerator <= 0)
    {
        throw ParseError("Time signature numerator must be positive", peek().line, peek().column);
    }
    
    int d = stmt->timeSigDenominator;
    if (d <= 0 || (d & (d - 1)) != 0) // check if positive power of 2
    {
        throw ParseError("Time signature denominator must be a positive power of 2 (1, 2, 4, 8...)", peek().line, peek().column);
    }
    
    consume(TokenType::Comma, "Expected ',' after time signature");
    stmt->keySignature = consume(TokenType::Identifier, "Expected key signature").text;
    
    consume(TokenType::RParen, "Expected ')' after track arguments");
    consume(TokenType::LBrace, "Expected '{' before track body");
    
    while (!check(TokenType::RBrace) && !isAtEnd())
    {
        stmt->statements.push_back(parsePlayStmt());
    }
    
    consume(TokenType::RBrace, "Expected '}' after track body");
    
    return stmt;
}

std::unique_ptr<PlayStmt> Parser::parsePlayStmt()
{
    auto stmt = std::make_unique<PlayStmt>();
    
    consume(TokenType::LBracket, "Expected '[' to start note sequence");
    
    if (!check(TokenType::RBracket))
    {
        do
        {
            stmt->notes.push_back(parseNote());
        } while (match(TokenType::Comma));
    }
    
    consume(TokenType::RBracket, "Expected ']' to end note sequence");
    
    if (match(TokenType::Asterisk))
    {
        stmt->repeats = consume(TokenType::Number, "Expected repeat count after '*'").text.getIntValue();
        if (stmt->repeats <= 0)
        {
            throw ParseError("Repeat count must be >= 1", peek().line, peek().column);
        }
    }
    
    consume(TokenType::Dot, "Expected '.' before 'for'");
    
    Token forTok = consume(TokenType::Keyword, "Expected 'for'");
    if (forTok.text != "for")
    {
        throw ParseError("Expected 'for', got: " + forTok.text, forTok.line, forTok.column);
    }
    
    consume(TokenType::LParen, "Expected '(' after 'for'");
    
    stmt->measureStart = consume(TokenType::Number, "Expected start measure").text.getIntValue();
    stmt->measureEnd = stmt->measureStart;
    
    if (match(TokenType::Ellipsis)) // ...
    {
        stmt->measureEnd = consume(TokenType::Number, "Expected end measure").text.getIntValue();
    }
    
    if (stmt->measureStart < 1)
    {
        throw ParseError("Measure start must be >= 1", peek().line, peek().column);
    }
    if (stmt->measureEnd < stmt->measureStart)
    {
        throw ParseError("Measure end cannot be less than measure start", peek().line, peek().column);
    }
    
    consume(TokenType::RParen, "Expected ')' after measures");
    consume(TokenType::Semicolon, "Expected ';' after statement");
    
    return stmt;
}

Note Parser::parseNote()
{
    Note note;
    
    if (match(TokenType::LAngle))
    {
        // Chord
        do
        {
            Pitch p;
            p.name = consume(TokenType::Identifier, "Expected pitch name").text;
            note.pitches.push_back(p);
        } while (match(TokenType::Comma));
        
        consume(TokenType::RAngle, "Expected '>' to end chord");
    }
    else
    {
        // Single note or colon chord
        juce::String rootName = consume(TokenType::Identifier, "Expected pitch name").text;
        
        if (match(TokenType::Colon))
        {
            juce::String chordType = consume(TokenType::Identifier, "Expected chord type").text;
            
            // Define semitone offsets for common chord types
            static const std::map<juce::String, std::vector<int>> chordTypes = {
                {"maj", {0, 4, 7}},
                {"min", {0, 3, 7}},
                {"dim", {0, 3, 6}},
                {"aug", {0, 4, 8}},
                {"maj7", {0, 4, 7, 11}},
                {"min7", {0, 3, 7, 10}},
                {"dom7", {0, 4, 7, 10}},
                {"7", {0, 4, 7, 10}},
                {"dim7", {0, 3, 6, 9}},
                {"m7b5", {0, 3, 6, 10}},
                {"halfdim", {0, 3, 6, 10}},
                {"maj9", {0, 4, 7, 11, 14}},
                {"min9", {0, 3, 7, 10, 14}},
                {"9", {0, 4, 7, 10, 14}},
                {"dom9", {0, 4, 7, 10, 14}},
                {"sus2", {0, 2, 7}},
                {"sus4", {0, 5, 7}}
            };
            
            if (auto it = chordTypes.find(chordType); it != chordTypes.end())
            {
                for (int offset : it->second)
                {
                    Pitch p;
                    p.name = rootName;
                    p.semitoneOffset = offset;
                    note.pitches.push_back(p);
                }
            }
            else
            {
                throw ParseError("Unknown chord type: " + chordType, peek().line, peek().column);
            }
        }
        else
        {
            Pitch p;
            p.name = rootName;
            p.semitoneOffset = 0;
            note.pitches.push_back(p);
        }
    }
    
    consume(TokenType::Dot, "Expected '.' before duration");
    note.duration = consume(TokenType::Identifier, "Expected duration identifier (e.g., q, h)").text;
    
    return note;
}

const Token& Parser::peek(int offset) const
{
    if (current + offset >= tokens.size()) return tokens.back();
    return tokens[current + offset];
}

const Token& Parser::advance()
{
    if (!isAtEnd()) current++;
    return tokens[current - 1];
}

const Token& Parser::consume(TokenType type, const juce::String& errorMessage)
{
    if (check(type)) return advance();
    throw ParseError(errorMessage, peek().line, peek().column);
}

bool Parser::match(TokenType type)
{
    if (check(type))
    {
        advance();
        return true;
    }
    return false;
}

bool Parser::check(TokenType type) const
{
    if (isAtEnd()) return false;
    return peek().type == type;
}

bool Parser::isAtEnd() const
{
    return peek().type == TokenType::EndOfFile;
}

} // namespace vibc
