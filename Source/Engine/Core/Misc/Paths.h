#pragma once

#include "CommandLine.h"
#include "Core/CoreDefines.h"
#include "RHICore/RHITypes.h"

#include <filesystem>

class AMETHYST_API CPaths
{
public:
    static void Initialize(const CCommandLine& CommandLine);

    static std::string ToUTF8(const std::filesystem::path& Path);

    static const std::filesystem::path& GetGameDirectory();
    static const std::filesystem::path& GetLogsDirectory();
    static const std::filesystem::path& GetAssetsDirectory();
    static const std::filesystem::path& GetShadersDirectory();
    static std::filesystem::path GetShaderCacheDirectory(ERHIBackend RHIBackend);
    static const std::filesystem::path& GetShaderCacheDirectory();
    static const std::filesystem::path& GetTextureCacheDirectory();
private:
    static std::filesystem::path ResolveAssetsDirectory(const CCommandLine& CommandLine, const std::filesystem::path& ExecutableDirectory);
    static std::filesystem::path ResolveGameDirectory(const CCommandLine& CommandLine);
    static bool MakeDirectory(const std::filesystem::path& Directory);

    static std::filesystem::path GetDefaultGameDirectory();
private:
    inline static std::filesystem::path m_GameDirectory = "";
    inline static std::filesystem::path m_LogsDirectory = "";
    inline static std::filesystem::path m_AssetsDirectory = "";
    inline static std::filesystem::path m_ShadersDirectory = "";
    inline static std::filesystem::path m_ShaderCacheDirectory = "";
    inline static std::filesystem::path m_TextureCacheDirectory = "";

    inline static bool bIsInitialized = false;
};
