#pragma once

#include "CommandLineArguments.h"
#include "Core/CoreDefines.h"

class AMETHYST_API CCommandLine
{
public:
    CCommandLine() = default;
    CCommandLine(int32 ArgumentCount, char** Arguments);

    bool Flag(const std::string& Argument) const;

    bool Value(const std::string& Argument, int32* Value) const;
    bool Value(const std::string& Argument, float* Value) const;
    bool Value(const std::string& Argument, double* Value) const;
    bool Value(const std::string& Argument, std::string* Value) const;
private:
    CCommandLineArguments m_CommandLineArguments;
};
