#include "AmethystPCH.h"
#include "Paths.h"

#include <SDL3/SDL.h>

void CPaths::Initialize()
{
    if (bIsInitialized)
        return;

    const char* BasePath = SDL_GetBasePath();
    verifyEnginef(BasePath, "Failed to query the executable's base path via SDL! ({})", SDL_GetError())

    const std::filesystem::path ExecutableDirectory = std::filesystem::path(BasePath).lexically_normal();

    m_LogsDirectory = GetGameDirectory() / "Logs";

    verifyEnginef(MakeDirectory(m_LogsDirectory), "Failed to create logs directory!")

    bIsInitialized = true;
}

const std::filesystem::path& CPaths::GetLogsDirectory()
{
    verifyEngine(bIsInitialized)

    return m_LogsDirectory;
}

// TODO: (Ayydxn) Update this implementation to use SDL_GetCachePath once we update to that version of SDL.
std::filesystem::path CPaths::GetGameDirectory()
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

bool CPaths::MakeDirectory(const std::filesystem::path& Directory)
{
    if (!std::filesystem::exists(Directory))
        return std::filesystem::create_directories(Directory);

    return true;
}
