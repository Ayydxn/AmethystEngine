#include "AmethystPCH.h"
#include "CommandLineParser.h"

#include <cerrno>
#include <charconv>
#include <cstdlib>

namespace
{
    // Looks for an argument written as "-<Argument>=<value>" and returns the text after the first '='.
    // The name must match exactly. So, for example, "-MyNumberNamedX" never matches "-MyNumberNamedXY=5".
    // Returns false if the argument isn't present, has no '=', or has an empty value.
    bool FindValueString(const CCommandLineArguments& CommandLineArguments, const std::string& Argument, std::string& OutValueString)
    {
        const std::string ArgumentName = '-' + Argument;

        for (const std::string& CommandLineArgument : CommandLineArguments)
        {
            const size_t SeparatorIndex = CommandLineArgument.find('=');
            if (SeparatorIndex == std::string::npos)
                continue;

            if (std::string_view(CommandLineArgument).substr(0, SeparatorIndex) != ArgumentName)
                continue;

            OutValueString = CommandLineArgument.substr(SeparatorIndex + 1);

            return !OutValueString.empty();
        }

        return false;
    }

    // This functions and its overloads only write to OutValue on success and never throw.
    // The entire string must be a valid number, so something like "1920px" is rejected.
    bool TryParse(const std::string& ValueString, int32& OutValue)
    {
        int32 ParsedValue = 0;

        const char* Begin = ValueString.data();
        const char* End = Begin + ValueString.size();

        const auto [Pointer, ErrorCode] = std::from_chars(Begin, End, ParsedValue);
        if (ErrorCode != std::errc() || Pointer != End)
            return false;

        OutValue = ParsedValue;

        return true;
    }

    bool TryParse(const std::string& ValueString, float& OutValue)
    {
        char* End = nullptr;

        errno = 0;
        const float ParsedValue = std::strtof(ValueString.c_str(), &End);
        if (End == ValueString.c_str() || *End != '\0' || errno == ERANGE)
            return false;

        OutValue = ParsedValue;

        return true;
    }

    bool TryParse(const std::string& ValueString, double& OutValue)
    {
        char* End = nullptr;

        errno = 0;
        const double ParsedValue = std::strtod(ValueString.c_str(), &End);
        if (End == ValueString.c_str() || *End != '\0' || errno == ERANGE)
            return false;

        OutValue = ParsedValue;

        return true;
    }

    template<typename T>
    bool ParseValue(const CCommandLineArguments& CommandLineArguments, const std::string& Argument, T* Value)
    {
        if (Value == nullptr)
            return false;

        std::string ValueString;

        return FindValueString(CommandLineArguments, Argument, ValueString) && TryParse(ValueString, *Value);
    }
}

bool CCommandLineParser::Flag(const CCommandLineArguments& CommandLineArguments, const std::string& Argument)
{
    return std::ranges::find(CommandLineArguments, '-' + Argument) != CommandLineArguments.end();
}

bool CCommandLineParser::Value(const CCommandLineArguments& CommandLineArguments, const std::string& Argument, int32* Value)
{
    return ParseValue(CommandLineArguments, Argument, Value);
}

bool CCommandLineParser::Value(const CCommandLineArguments& CommandLineArguments, const std::string& Argument, float* Value)
{
    return ParseValue(CommandLineArguments, Argument, Value);
}

bool CCommandLineParser::Value(const CCommandLineArguments& CommandLineArguments, const std::string& Argument, double* Value)
{
    return ParseValue(CommandLineArguments, Argument, Value);
}

bool CCommandLineParser::Value(const CCommandLineArguments& CommandLineArguments, const std::string& Argument, std::string* Value)
{
    if (Value == nullptr)
        return false;

    std::string ValueString;
    if (!FindValueString(CommandLineArguments, Argument, ValueString))
        return false;

    *Value = std::move(ValueString);

    return true;
}
