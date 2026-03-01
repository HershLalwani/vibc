#include "LiveServer.h"

namespace vibc
{

void LiveConnection::messageReceived(const juce::MemoryBlock& message)
{
    juce::String source = message.toString();
    std::cout << "Received update (" << source.length() << " chars). Re-compiling...\n";

    try
    {
        Lexer lexer(source);
        auto tokens = lexer.tokenize();
        Parser parser(tokens);
        auto program = parser.parse();
        auto data = compiler.compile(program.get());

        vm.setProgram(data);
        vm.setPlaying(true);
        std::cout << "Live Update successful!\n";
    }
    catch (const ParseError& e)
    {
        std::cerr << "Live Re-compile error (Parse): " << e.what() << "\n";
    }
    catch (const std::exception& e)
    {
        std::cerr << "Live Re-compile error: " << e.what() << "\n";
    }
}

LiveServer::LiveServer(VirtualMachine& vm)
    : vm(vm)
{
}

LiveServer::~LiveServer()
{
    juce::InterprocessConnectionServer::stop();
}

juce::InterprocessConnection* LiveServer::createConnectionObject()
{
    // JUCE takes ownership of this raw pointer and manages its lifecycle
    return new LiveConnection(vm);
}

} // namespace vibc
