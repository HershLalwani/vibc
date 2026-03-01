#pragma once
#include "AST.h"
#include "Instruction.h"
#include "CustomInstrument.h"
#include <JuceHeader.h>
#include <map>
#include <vector>

namespace vibc
{

class Compiler
{
public:
    Compiler();
    
    ProgramData compile(const Program* program);

};

} // namespace vibc
