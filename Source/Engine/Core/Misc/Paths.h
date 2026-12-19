#pragma once

#include "Core/CoreDefines.h"

#include <filesystem>

class AMETHYST_API CPaths
{
public:
    static void Initialize();

    static const std::filesystem::path& GetLogsDirectory();
private:
    static std::filesystem::path GetGameDirectory();

    static bool MakeDirectory(const std::filesystem::path& Directory);
private:
    inline static std::filesystem::path m_LogsDirectory = "";

    inline static bool bIsInitialized = false;
};
