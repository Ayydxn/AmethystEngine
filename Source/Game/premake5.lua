project "Game"
    location "%{IntermediateDir}/ProjectFiles"
    kind "ConsoleApp"
    language "C++"

    pchsource "%{SourceDir}/Engine/AmethystPCH.cpp"
    pchheader "AmethystPCH.h"

    IncludeDependencies({ "spdlog" })

    files
    {
        "%{SourceDir}/Game/**.cpp",
        "%{SourceDir}/Game/**.h",

        "%{SourceDir}/Engine/Launch/**.cpp",
        "%{SourceDir}/Engine/Launch/**.h",

        "%{SourceDir}/Engine/AmethystPCH.cpp"
    }

    includedirs
    {
        "%{SourceDir}/Game",
        "%{SourceDir}/Engine",
        "%{SourceDir}/Engine/Core"
    }

    links
    {
        "Engine"
    }

    filter "configurations:Distribution"
        kind "WindowedApp"

    filter "system:windows"
        entrypoint "WinMainCRTStartup"
        targetname "FridayNightFunkin-Win64-%{cfg.buildcfg}"

        postbuildcommands
        {
            '{COPYFILE} "%{wks.location}/Source/ThirdParty/SDL3/Binaries/Win64/*.dll" "%{cfg.buildtarget.directory}"'
        }

    -- For organzation's sake in the Solution Explorer, we hide the files here so that they only appear underneath the Engine project.
    filter "files:**/Launch/** or files:**/AmethystPCH.cpp"
        visible "false"
    filter {}
