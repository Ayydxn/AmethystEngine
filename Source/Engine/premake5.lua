project "Engine"
    location "%{IntermediateDir}/ProjectFiles"
    kind "SharedLib"
    language "C++"

    pchsource "%{SourceDir}/Engine/AmethystPCH.cpp"
    pchheader "AmethystPCH.h"

    IncludeDependencies({ "spdlog", "SDL3", "D3D12", "Slang", "D3D12 Memory Allocator" })

    files
    {
        "%{SourceDir}/Engine/**.cpp",
        "%{SourceDir}/Engine/**.h",

        "%{ThirdPartyDir}/D3D12MA/**.cpp"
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

    -- Hide any file dependency source files that we compile are part of the engine or else it makes the solution explorer look weird.
    -- We also disable PCHs on them so that we don't need to modify them to include our PCH file.
    filter "files:../ThirdParty/**.cpp"
        enablepch "Off"
        visible "false"
    filter {}
