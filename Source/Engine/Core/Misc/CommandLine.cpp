#include "AmethystPCH.h"
#include "CommandLine.h"
#include "CommandLineParser.h"

CCommandLine::CCommandLine(int32 ArgumentCount, char** Arguments)
    : m_CommandLineArguments(ArgumentCount, Arguments) {}

bool CCommandLine::Flag(const std::string& Argument) const
{
    return CCommandLineParser::Flag(m_CommandLineArguments, Argument);
}

bool CCommandLine::Value(const std::string& Argument, int32* Value) const
{
    return CCommandLineParser::Value(m_CommandLineArguments, Argument, Value);
}

bool CCommandLine::Value(const std::string& Argument, float* Value) const
{
    return CCommandLineParser::Value(m_CommandLineArguments, Argument, Value);
}

bool CCommandLine::Value(const std::string& Argument, double* Value) const
{
    return CCommandLineParser::Value(m_CommandLineArguments, Argument, Value);
}

bool CCommandLine::Value(const std::string& Argument, std::string* Value) const
{
    return CCommandLineParser::Value(m_CommandLineArguments, Argument, Value);
}
