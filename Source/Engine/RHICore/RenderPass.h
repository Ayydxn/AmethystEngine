#pragma once

#include "Core/CoreTypes.h"

#include <glm/vec4.hpp>

#include "Texture.h"

enum class ELoadOperation : uint8
{
    Load,
    Clear,
    Discard
};

struct FRenderPassDescription
{
    ITexture* ColorTarget = nullptr;

    ELoadOperation LoadOperation = ELoadOperation::Clear;

    glm::vec4 ClearColor = { 0.25f, 0.25f, 0.25f, 1.0f };

    std::string_view DebugName = "Render Pass";
};
