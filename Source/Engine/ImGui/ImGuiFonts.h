#pragma once

#include <filesystem>

struct FFontConfiguration
{
    std::string Name;
    std::filesystem::path Filepath;
    float Size;
};

class CImGuiFonts
{
public:
    static void Add(const FFontConfiguration& Configuration, bool bIsDefault = false);
};
