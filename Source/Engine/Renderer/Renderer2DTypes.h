#pragma once

#include "RHICore/VertexBuffer.h"

#include <glm/glm.hpp>

#include <cstddef>

// One corner of a quad, already in world space. CRenderer2D writes four of these per quad.
struct FQuadVertex
{
    glm::vec3 Position;
    glm::vec4 Color;
    glm::vec2 TextureCoords;
    uint32 TextureData; // Descriptor index + NearestSamplingBit
};

static_assert(sizeof(FQuadVertex) == 40, "FQuadVertex is not 40 bytes: 12 (position) + 16 (color) + 8 (UV) + 4 (texture)! Is GLM_FORCE_DEFAULT_ALIGNED_GENTYPES enabled?");
static_assert(offsetof(FQuadVertex, Position) == 0);
static_assert(offsetof(FQuadVertex, Color) == 12);
static_assert(offsetof(FQuadVertex, TextureCoords) == 28);
static_assert(offsetof(FQuadVertex, TextureData) == 36);

// Must match GlobalUniforms in Renderer2DQuad.slang.
struct FGlobalUniforms
{
    glm::mat4 ViewProjectionMatrix;
    uint32 bShouldConvertToLinear = 0;
};

static_assert(sizeof(FGlobalUniforms) == 68, "FGlobalUniforms must match GlobalUniforms in Renderer2DQuad.slang!");

// The buffer vertex layout of FQuadVertex. This is the one place it's defined, both the pipeline and the vertex buffers get it from here.
inline FVertexBufferLayout GetQuadVertexBufferLayout()
{
    return {
        { "Position", EShaderDataType::Float3 },
        { "Color", EShaderDataType::Float4 },
        { "TextureCoords", EShaderDataType::Float2 },
        { "TextureData", EShaderDataType::UInt }
    };
}

// Must match NearestSamplingBit in Renderer2DQuad.slang.
inline constexpr uint32 NearestSamplingBit = 0x80000000u;

// Where a quad's four corners sit before its transform is applied: the unit square, with the origin at the top-left and +Y pointing down.
// A quad's transform maps this square onto the quad's place in the world, so a sprite's position is where its top-left corner ends up.
// The order is top-left, top-right, bottom-right, bottom-left, which is what the index buffer in CRenderer2D expects.
inline constexpr glm::vec2 QuadCorners[4] =
{
    { 0.0f, 0.0f },
    { 1.0f, 0.0f },
    { 1.0f, 1.0f },
    { 0.0f, 1.0f }
};
