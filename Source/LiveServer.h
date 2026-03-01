#pragma once
#include <JuceHeader.h>
#include "VM.h"
#include "Compiler.h"
#include "Lexer.h"
#include "Parser.h"

namespace vibc
{

class LiveConnection : public juce::InterprocessConnection
{
public:
    LiveConnection(VirtualMachine& vm) : juce::InterprocessConnection(false), vm(vm) {}
    
    void connectionMade() override { std::cout << "Watcher connected!\n"; }
    void connectionLost() override { std::cout << "Watcher disconnected.\n"; }
    void messageReceived(const juce::MemoryBlock& message) override;

private:
    VirtualMachine& vm;
    Compiler compiler;
};

class LiveServer : public juce::InterprocessConnectionServer
{
public:
    LiveServer(VirtualMachine& vm);
    ~LiveServer() override;

    juce::InterprocessConnection* createConnectionObject() override;
    
    bool start(int port) { return beginWaitingForSocket(port); }
    void stop() { juce::InterprocessConnectionServer::stop(); }

private:
    VirtualMachine& vm;
};

} // namespace vibc
