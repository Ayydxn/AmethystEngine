#include "AmethystPCH.h"
#include "SpriteSheet.h"
#include "Asset/TextureImporter.h"
#include "Core/Logging/Logging.h"
#include "Utils/FileUtils.h"

#include <nlohmann/json.hpp>

namespace
{
    constexpr int32 SupportedSpriteSheetVersion = 1;

    glm::vec2 ReadVec2(const nlohmann::json& Object, const char* Key, const glm::vec2& Default)
    {
        if (!Object.contains(Key))
            return Default;

        return { Object.at(Key).at(0).get<float>(), Object.at(Key).at(1).get<float>() };
    }
}

std::shared_ptr<CSpriteSheet> CSpriteSheet::Load(const std::filesystem::path& Filepath, const ERHIBackend RHIBackend, IRHIContext& RHIContext)
{
    const std::string DebugName = CFileUtils::RedactUserFolderFromFilepath(Filepath);
    const std::vector<uint8> Contents = CFileUtils::ReadBinaryFile(Filepath);

    if (Contents.empty())
    {
        ENGINE_LOG_ERROR_TAG("Asset Manager", "Failed to read sprite sheet '{}'!", DebugName);
        return nullptr;
    }

    try
    {
        const nlohmann::json Root = nlohmann::json::parse(Contents.begin(), Contents.end());

        if (Root.at("version").get<int32>() != SupportedSpriteSheetVersion)
        {
            ENGINE_LOG_ERROR_TAG("Asset Manager", "Sprite sheet '{}' uses an unsupported version!", DebugName);
            return nullptr;
        }

        FTextureImportSettings TextureImportSettings;

        if (Root.value<std::string>("filter", "linear") == "nearest")
            TextureImportSettings.Filter = ETextureFilter::Nearest;

        const std::string TextureName = Root.at("texture").get<std::string>();
        const std::filesystem::path TextureFilepath = Filepath.parent_path() / std::u8string(TextureName.begin(), TextureName.end());

        const FTextureData TextureData = CTextureImporter::ImportFromFile(TextureFilepath, TextureImportSettings);
        if (!TextureData.IsValid())
            return nullptr;

        std::shared_ptr<CSpriteSheet> SpriteSheet = std::make_shared<CSpriteSheet>();
        std::map<std::string, uint32> FrameIndices;

        for (const auto& [Name, Frame] : Root.at("frames").items())
        {
            const nlohmann::json& Rect = Frame.at("rect");

            FSpriteFrame SpriteFrame;
            SpriteFrame.Region = {
                .X = Rect.at(0).get<float>(),
                .Y = Rect.at(1).get<float>(),
                .Width = Rect.at(2).get<float>(),
                .Height = Rect.at(3).get<float>(),
                .bIsRotated = Frame.value("rotated", false)
            };

            const auto& [X, Y, Width, Height, bIsRotated] = SpriteFrame.Region;
            if (X < 0.0f || Y < 0.0f || Width <= 0.0f || Height <= 0.0f || X + Width > static_cast<float>(TextureData.ContentWidth)
                || Y + Height > static_cast<float>(TextureData.ContentHeight))
            {
                ENGINE_LOG_ERROR_TAG("Asset Manager", "Frame '{}' in sprite sheet '{}' doesn't fit inside the texture!", Name, DebugName);
                return nullptr;
            }

            const glm::vec2 UprightSize = bIsRotated ? glm::vec2(Height, Width) : glm::vec2(Width, Height);
            SpriteFrame.TrimOffset = ReadVec2(Frame, "trimOffset", { 0.0f, 0.0f });
            SpriteFrame.SourceSize = ReadVec2(Frame, "sourceSize", UprightSize);

            FrameIndices[Name] = static_cast<uint32>(SpriteSheet->m_Frames.size());
            SpriteSheet->m_Frames.push_back(SpriteFrame);
        }

        for (const auto& [Name, Animation] : Root.at("animations").items())
        {
            FSpriteAnimation SpriteAnimation;
            SpriteAnimation.FramesPerSecond = Animation.value("fps", 24.0f);
            SpriteAnimation.bShouldLoop = Animation.value("loop", true);
            SpriteAnimation.Offset = ReadVec2(Animation, "offset", { 0.0f, 0.0f });

            for (const nlohmann::json& FrameName : Animation.at("frames"))
            {
                const auto FoundFrame = FrameIndices.find(FrameName.get<std::string>());
                if (FoundFrame == FrameIndices.end())
                {
                    ENGINE_LOG_ERROR_TAG("Asset Manager", "Animation '{}' in sprite sheet '{}' uses an unknown frame!", Name, DebugName);
                    return nullptr;
                }

                SpriteAnimation.Frames.push_back(FoundFrame->second);
            }

            if (SpriteAnimation.Frames.empty() || SpriteAnimation.FramesPerSecond <= 0.0f)
            {
                ENGINE_LOG_ERROR_TAG("Asset Manager", "Animation '{}' in sprite sheet '{}' needs frames and a positive fps!", Name, DebugName);
                return nullptr;
            }

            SpriteSheet->m_Animations.emplace(Name, std::move(SpriteAnimation));
        }

        SpriteSheet->m_Texture = CreateTexture(RHIBackend, RHIContext, TextureData.GetDescription(TextureName), TextureData.Pixels);
        if (!SpriteSheet->m_Texture)
            return nullptr;

        ENGINE_LOG_INFO_TAG("Asset Manager", "Loaded sprite sheet '{}' ({} frames, {} animations)", DebugName, SpriteSheet->m_Frames.size(),
            SpriteSheet->m_Animations.size());

        return SpriteSheet;
    }
    catch (const nlohmann::json::exception& Exception)
    {
        ENGINE_LOG_ERROR_TAG("Asset Manager", "Failed to parse sprite sheet '{}': {}", DebugName, Exception.what());
        return nullptr;
    }
}

const FSpriteAnimation* CSpriteSheet::FindAnimation(const std::string_view Name) const
{
    const auto FoundAnimation = m_Animations.find(Name);

    return FoundAnimation != m_Animations.end() ? &FoundAnimation->second : nullptr;
}
