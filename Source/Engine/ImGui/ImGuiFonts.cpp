#include "AmethystPCH.h"
#include "ImGuiFonts.h"
#include "Misc/Paths.h"

#include <imgui.h>

namespace
{
    std::unordered_map<std::string, ImFont*> LoadedFonts;
}

void CImGuiFonts::Add(const FFontConfiguration& Configuration, bool bIsDefault)
{
    if (LoadedFonts.contains(Configuration.Name))
    {
        ENGINE_LOG_WARN_TAG("ImGui", "Tried to add font with name '{}' but a font with that name is already present!", Configuration.Name);
        return;
    }

    const std::string UTF8Filepath = CPaths::ToUTF8(Configuration.Filepath);

    if (!std::filesystem::exists(Configuration.Filepath))
    {
        ENGINE_LOG_ERROR_TAG("ImGui", "Font file '{}' does not exist!", UTF8Filepath);
        return;
    }

    ImGuiIO& ImGuiConfig = ImGui::GetIO();

    ImFont* Font = ImGuiConfig.Fonts->AddFontFromFileTTF(UTF8Filepath.c_str(), Configuration.Size);
    if (!Font)
    {
        ENGINE_LOG_ERROR_TAG("ImGui", "Failed to load font '{}' from '{}'", Configuration.Name, UTF8Filepath);
        return;
    }

    LoadedFonts.emplace(Configuration.Name, Font);

    if (bIsDefault)
        ImGuiConfig.FontDefault = Font;
}
