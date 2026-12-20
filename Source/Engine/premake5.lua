project "Engine"
    location "%{IntermediateDir}/ProjectFiles"
    kind "SharedLib"
    language "C++"

    pchsource "%{SourceDir}/Engine/AmethystPCH.cpp"
    pchheader "AmethystPCH.h"

    IncludeDependencies({ "spdlog", "SDL3", "D3D12", "Slang" })

    files
    {
        "%{SourceDir}/Engine/**.cpp",
        "%{SourceDir}/Engine/**.h"
    }

    includedirs
    {
        "%{SourceDir}/Engine",
        "%{SourceDir}/Engine/Core"
    }

    defines
    {
        "AMETHYST_EXPORT_LIBRARY",

        'PROJECT_ROOT="%{wks.location}"'
    }

    filter "system:windows"
        targetname "AmethystEngine-Win64-%{cfg.buildcfg}"

    -- Everything in Launch is actually built in the Game project so that it can get a main function.
    -- So, of course given that, we don't compile those files here.
    filter "files:Launch/**.cpp"
        buildaction "None"
    filter {}
