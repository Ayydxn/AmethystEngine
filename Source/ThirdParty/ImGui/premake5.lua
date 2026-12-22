local ImGuiFolder = "%{ThirdPartyDir}/ImGui"

project "ImGui"
    location "%{IntermediateDir}/ProjectFiles"
	kind "StaticLib"
	language "C++"
	cppdialect "C++20"
    staticruntime "off"

	files
	{
		"%{ImGuiFolder}/imgui.h",
		"%{ImGuiFolder}/imgui.cpp",
		"%{ImGuiFolder}/imgui_draw.cpp",
		"%{ImGuiFolder}/imgui_internal.h",
		"%{ImGuiFolder}/imgui_tables.cpp",
		"%{ImGuiFolder}/imgui_widgets.cpp",
		"%{ImGuiFolder}/imstb_rectpack.h",
		"%{ImGuiFolder}/imstb_textedit.h",
		"%{ImGuiFolder}/imstb_truetype.h",
		"%{ImGuiFolder}/imgui_demo.cpp",
		"%{ImGuiFolder}/imconfig.h",

		"%{ImGuiFolder}/backends/imgui_impl_sdl3.cpp",
		"%{ImGuiFolder}/backends/imgui_impl_sdl3.h"
	}

    includedirs
    {
        "%{ImGuiFolder}",

        "%{wks.location}/Source/ThirdParty/SDL3/Include"
    }

	filter "system:windows"
		systemversion "latest"

		targetdir("%{BinariesDir}/ThirdParty/Win64")
		objdir("%{IntermediateDir}/Win64/%{prj.name}/%{cfg.buildcfg}")

		files
		{
            "%{ImGuiFolder}/backends/imgui_impl_dx11.cpp",
            "%{ImGuiFolder}/backends/imgui_impl_dx11.h",
            "%{ImGuiFolder}/backends/imgui_impl_dx12.cpp",
            "%{ImGuiFolder}/backends/imgui_impl_dx12.h"
        }

    filter "system:macosx"
		targetdir("%{BinariesDir}/Mac")
		objdir("%{IntermediateDir}/Mac/%{prj.name}/%{cfg.buildcfg}")

        files
        {
            "%{ImGuiFolder}/backends/imgui_impl_metal.mm",
            "%{ImGuiFolder}/backends/imgui_impl_osx.mm",
            "%{ImGuiFolder}/backends/imgui_impl_osx.h",
        }

	filter "system:linux"
		pic "On"
		systemversion "latest"

		targetdir("%{BinariesDir}/Linux")
		objdir("%{IntermediateDir}/Linux/%{prj.name}/%{cfg.buildcfg}")

	filter "configurations:Debug"
		runtime "Debug"
		symbols "On"

	filter "configurations:Release"
		runtime "Release"
		optimize "On"

    filter "configurations:Distribution"
		runtime "Release"
		optimize "On"
        symbols "Off"
