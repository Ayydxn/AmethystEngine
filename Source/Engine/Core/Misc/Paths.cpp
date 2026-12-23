#include "AmethystPCH.h"
#include "Paths.h"

#include <SDL3/SDL.h>

namespace
{
    std::string_view GetRHIBackendDirectoryName(const ERHIBackend RHIBackend)
    {
        switch (RHIBackend)
        {
            case ERHIBackend::Vulkan: return "Vulkan";
            case ERHIBackend::Direct3D11: return "D3D11";
            case ERHIBackend::Direct3D12: return "D3D12";
            case ERHIBackend::Metal: return "Metal";
        }

        verifyEnginef(false, "Failed to get the directory name of an unknown/unsupported RHI backend!")
        return "Unknown";
    }
}

void CPaths::Initialize(const CCommandLine& CommandLine)
{
    if (bIsInitialized)
        return;

    const char* BasePath = SDL_GetBasePath();
    verifyEnginef(BasePath, "Failed to query the executable's base path via SDL! ({})", SDL_GetError())

    const std::filesystem::path ExecutableDirectory = std::filesystem::path(BasePath).lexically_normal();

    m_GameDirectory = ResolveGameDirectory(CommandLine);
    m_LogsDirectory = m_GameDirectory / "Logs";
    m_ShaderCacheDirectory = m_GameDirectory / "ShaderCache";
    m_TextureCacheDirectory = m_GameDirectory / "TextureCache";

    m_AssetsDirectory = ResolveAssetsDirectory(CommandLine, ExecutableDirectory);
    m_ShadersDirectory = m_AssetsDirectory / "Shaders";

    verifyEnginef(MakeDirectory(m_LogsDirectory), "Failed to create logs directory!")
    verifyEnginef(MakeDirectory(m_ShaderCacheDirectory), "Failed to create shader cache directory!")

    bIsInitialized = true;
}

std::string CPaths::ToUTF8(const std::filesystem::path& Path)
{
    const std::u8string PathStringUTF8 = Path.u8string();

    return std::string(reinterpret_cast<const char*>(PathStringUTF8.data()), PathStringUTF8.size());
}

const std::filesystem::path& CPaths::GetGameDirectory()
{
    verifyEngine(bIsInitialized)

    return m_GameDirectory;
}

const std::filesystem::path& CPaths::GetLogsDirectory()
{
    verifyEngine(bIsInitialized)

    return m_LogsDirectory;
}

const std::filesystem::path& CPaths::GetAssetsDirectory()
{
    verifyEngine(bIsInitialized)

    return m_AssetsDirectory;
}

const std::filesystem::path& CPaths::GetShadersDirectory()
{
    verifyEngine(bIsInitialized)

    return m_ShadersDirectory;
}

std::filesystem::path CPaths::GetShaderCacheDirectory(ERHIBackend RHIBackend)
{
    verifyEngine(bIsInitialized)

    return m_ShaderCacheDirectory / GetRHIBackendDirectoryName(RHIBackend);
}

const std::filesystem::path& CPaths::GetShaderCacheDirectory()
{
    verifyEngine(bIsInitialized)

    return m_ShaderCacheDirectory;
}

const std::filesystem::path& CPaths::GetTextureCacheDirectory()
{
    verifyEngine(bIsInitialized)

    return m_TextureCacheDirectory;
}

std::filesystem::path CPaths::ResolveAssetsDirectory(const CCommandLine& CommandLine, const std::filesystem::path& ExecutableDirectory)
{
    // We look for the assets directory in 3 places in this order:
    //  1. If the user passes in a custom path via the AssetsDir command line argument, we run with that. If the game doesn't boot, that's on them.
    //  2. Next to the game executable.
    //  3. In development environments, we walk up from the executable's directory until we find the root of the repository, marked by the premake5.lua file
    //     and Assets directory.
    // #1 crashes the game if it either isn't a directory or can't locate anything it needs from it and the other two crash the game if they outright don't exist.

    std::string AssetsDirectoryOverride;
    if (CommandLine.Value("AssetsDir", &AssetsDirectoryOverride))
    {
        const std::filesystem::path OverrideAssetsPath = std::filesystem::path(AssetsDirectoryOverride).lexically_normal();
        verifyEnginef(std::filesystem::is_directory(OverrideAssetsPath), "-AssetsDir '{}' is not a directory!", OverrideAssetsPath.string())

        return OverrideAssetsPath;
    }

    if (std::filesystem::is_directory(ExecutableDirectory / "Assets"))
        return ExecutableDirectory / "Assets";

    #ifndef AMETHYST_BUILD_DISTRIBUTION
        std::filesystem::path Current = ExecutableDirectory;
        if (!Current.has_filename())
            Current = Current.parent_path(); // SDL_GetBasePath ends with a separator.

        while (true)
        {
            if (std::filesystem::exists(Current / "premake5.lua") && std::filesystem::is_directory(Current / "Assets"))
                return Current / "Assets";

            const std::filesystem::path Parent = Current.parent_path();
            if (Parent == Current)
                break;

            Current = Parent;
        }
    #endif

    verifyEnginef(false, "Failed to locate the Assets directory!")
    return {};
}

std::filesystem::path CPaths::ResolveGameDirectory(const CCommandLine& CommandLine)
{
    // This is the writable, per-game instance directory. We resolve it in 2 ways in this order:
    //  1. If the user passes in a custom path via the InstanceDir command line argument, we use that. This is how our future launcher gives every installed
    //     instance of the game its own data while they all share one assets directory.
    //  2. Otherwise, we fall back to the default per-user directory.

    std::string InstanceDirectoryOverride;
    if (CommandLine.Value("InstanceDir", &InstanceDirectoryOverride))
    {
        // Resolve relative paths against the current working directory now so the result doesn't depend on it later.
        const std::filesystem::path OverrideInstancePath = std::filesystem::absolute(InstanceDirectoryOverride).lexically_normal();
        verifyEnginef(MakeDirectory(OverrideInstancePath), "Failed to create -InstanceDir '{}'!", OverrideInstancePath.string())

        return OverrideInstancePath;
    }

    return GetDefaultGameDirectory();
}

bool CPaths::MakeDirectory(const std::filesystem::path& Directory)
{
    if (!std::filesystem::exists(Directory))
        return std::filesystem::create_directories(Directory);

    return true;
}

// TODO: (Ayydxn) Update this implementation to use SDL_GetCachePath once we update to that version of SDL.
std::filesystem::path CPaths::GetDefaultGameDirectory()
{
    char* RawRootGameDirectory = SDL_GetPrefPath("", "Friday Night Funkin' - Amethyst Engine");
    verifyEnginef(RawRootGameDirectory, "Failed to get the root of the game directory via SDL! ({})", SDL_GetError())

    const std::filesystem::path RootGameDirectory(RawRootGameDirectory);
    SDL_free(RawRootGameDirectory);

    #ifdef AMETHYST_PLATFORM_WIN64
        const auto GameDirectoryName = RootGameDirectory.parent_path().filename();
        const auto AppData = RootGameDirectory.parent_path().parent_path().parent_path();

        std::filesystem::path GameDirectory = AppData / "Local" / GameDirectoryName;

        if (!std::filesystem::exists(GameDirectory))
            verifyEngine(std::filesystem::create_directories(GameDirectory))

        return GameDirectory;
    #else
        return RootGameDirectory;
    #endif
}

