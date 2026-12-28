#pragma once

#include "Renderer/Renderer2D.h"

#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

struct FSpriteFrame
{
    FTextureRegion Region;

    glm::vec2 TrimOffset = { 0.0f, 0.0f };
    glm::vec2 SourceSize = { 0.0f, 0.0f };
};

struct FSpriteAnimation
{
    std::vector<uint32> Frames;
    float FramesPerSecond = 24.0f;
    bool bShouldLoop = true;
    glm::vec2 Offset = { 0.0f, 0.0f };
};

class AMETHYST_API CSpriteSheet
{
public:
    static std::shared_ptr<CSpriteSheet> Load(const std::filesystem::path& Filepath, ERHIBackend RHIBackend, IRHIContext& RHIContext);

    const FSpriteAnimation* FindAnimation(std::string_view Name) const;

    const FSpriteFrame& GetFrame(uint32 Index) const { return m_Frames[Index]; }
    const std::shared_ptr<ITexture>& GetTexture() const { return m_Texture; }
private:
    std::vector<FSpriteFrame> m_Frames;
    std::map<std::string, FSpriteAnimation, std::less<>> m_Animations;

    std::shared_ptr<ITexture> m_Texture;
};
