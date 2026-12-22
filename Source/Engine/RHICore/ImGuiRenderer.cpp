#include "AmethystPCH.h"
#include "ImGuiRenderer.h"
#include "ImGui/ImGuiFonts.h"
#include "ImGui/ImGuiThemes.h"
#include "Misc/Paths.h"

#ifdef AMETHYST_PLATFORM_WIN64
    #include "D3D12RHI/D3D12ImGuiRenderer.h"
#endif

#include <imgui.h>
#include <backends/imgui_impl_sdl3.h>
#include <SDL3/SDL.h>

void IImGuiRenderer::CreateContext()
{
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO& ImGuiConfig = ImGui::GetIO();
    ImGuiConfig.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ImGuiConfig.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
    ImGuiConfig.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    ImGuiConfig.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;
    ImGuiConfig.ConfigWindowsMoveFromTitleBarOnly = true;

    // Setup fonts
    const std::filesystem::path& AssetsDirectory = CPaths::GetAssetsDirectory();

    // For menus and standard UI widgets
    CImGuiFonts::Add({
        .Name = "Geist Sans - Medium",
        .Filepath = AssetsDirectory / "Fonts/Geist-Medium.ttf",
        .Size = 17.0f
    }, true);

    // For tabular data and changing digits like frame stats.
    CImGuiFonts::Add({
        .Name = "Geist Mono - Medium",
        .Filepath = AssetsDirectory / "Fonts/GeistMono-Medium.ttf",
        .Size = 17.0f
    });

    // TODO: (Ayydxn) Apply either the dark or light theme based on a config setting.
    CImGuiThemes::ApplyDarkModeTheme();

    ImGuiStyle& Style = ImGui::GetStyle();
    if (ImGuiConfig.ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
    {
        Style.WindowRounding = 0.0f;
        Style.Colors[ImGuiCol_WindowBg].w = 1.0f;
    }

    ENGINE_LOG_DEBUG_TAG("ImGui", "Initialized ImGui v{}", IMGUI_VERSION);
}

void IImGuiRenderer::DestroyContext()
{
    ImGui::DestroyContext();
}

void IImGuiRenderer::ProcessNativeEvent(const SDL_Event& NativeEvent)
{
    ImGui_ImplSDL3_ProcessEvent(&NativeEvent);
}

IImGuiRenderer* CreateImGuiRenderer(ERHIBackend RHIBackend, IRHIContext& RHIContext)
{
    switch (RHIBackend)
    {
        case ERHIBackend::Vulkan: verifyEnginef(false, "Failed to create ImGui renderer! Vulkan isn't supported!") break;

        #ifdef AMETHYST_PLATFORM_WIN64
            case ERHIBackend::Direct3D11: verifyEnginef(false, "Failed to create ImGui renderer! DirectX 11 isn't supported!") break;
            case ERHIBackend::Direct3D12:
            {
                auto& D3D12Context = dynamic_cast<CD3D12Context&>(RHIContext);

                return new CD3D12ImGuiRenderer(D3D12Context);
            }
        #endif

        case ERHIBackend::Metal: verifyEnginef(false, "Failed to create ImGui renderer! Metal isn't supported!") break;
    }

    verifyEnginef(false, "Failed to create ImGui renderer! An unknown/unsupported RHI backend was requested!")
    return nullptr;
}
