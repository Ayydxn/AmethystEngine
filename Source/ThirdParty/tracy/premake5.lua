local TracyFolder = "%{ThirdPartyDir}/tracy/"

project "tracy"
    location "%{IntermediateDir}/ProjectFiles"
	kind "StaticLib"
	language "C++"
	cppdialect "C++20"
	staticruntime "Off"

	files
	{
        TracyFolder .. "public/TracyClient.cpp",

        TracyFolder .. "public/client/**.h",
        TracyFolder .. "public/client/**.hpp",
        TracyFolder .. "public/common/**.h",
        TracyFolder .. "public/common/**.hpp",
        TracyFolder .. "public/tracy/**.h",
        TracyFolder .. "public/tracy/**.hpp"
	}

	includedirs
	{
        "%{TracyFolder}",

        TracyFolder .. "public"
    }

    removefiles
    {
        TracyFolder .. "public/client/TracyRocprof.cpp"
    }

	filter "system:windows"
		systemversion "latest"

		targetdir("%{BinariesDir}/ThirdParty/Win64")
		objdir("%{IntermediateDir}/Win64/%{prj.name}/%{cfg.buildcfg}")

	filter "system:macosx"
		targetdir("%{BinariesDir}/ThirdParty/Mac")
		objdir("%{IntermediateDir}/Mac/%{prj.name}/%{cfg.buildcfg}")

	filter "system:linux"
	    targetdir("%{BinariesDir}/Linux")
	    objdir("%{IntermediateDir}/Linux/%{prj.name}/%{cfg.buildcfg}")

    filter "system:not windows"
        removefiles
        {
            TracyFolder .. "public/client/windows/**.h",
        }

	filter "configurations:Debug"
		runtime "Debug"
		symbols "On"

		defines
		{
		    "TRACY_ENABLE",
		    "TRACY_ON_DEMAND"
		}

	filter "configurations:Development or configurations:Release"
	    runtime "Release"
	    symbols "On"
	    optimize "Speed"

	    defines
	    {
	        "TRACY_ENABLE",
	        "TRACY_ON_DEMAND"
	    }

	filter "configurations:Distribution"
		runtime "Release"
		symbols "Off"
        optimize "Speed"
    filter {}
