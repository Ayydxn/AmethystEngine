#pragma once

#include "Renderer.h"
#include "Renderer2DTypes.h"
#include "RHICore/IndexBuffer.h"
#include "RHICore/VertexBuffer.h"

#include <glm/glm.hpp>

class AMETHYST_API CRenderer2D
{
public:
    explicit CRenderer2D(CRenderer& Renderer);

    CRenderer2D(const CRenderer2D&) = delete;
    CRenderer2D& operator=(const CRenderer2D&) = delete;

    // WorldToClip maps world space to clip space.
    void BeginFrame(const glm::mat4& WorldToClip);
    void EndFrame();

    // Draws a colored quad. Transform maps the unit square onto the quad, see QuadCorners in Renderer2DTypes.h. Color is (R, G, B, A) in [0, 1].
    // Quads on a higher layer are drawn on top of quads on a lower one. Within a layer, the quad submitted last is on top.
    void DrawQuad(uint32 Layer, const glm::mat4& Transform, const glm::vec4& Color);

    void DrawQuad(uint32 Layer, const glm::vec2& Position, const glm::vec2& Size, const glm::vec4& Color);

    void DrawRotatedQuad(uint32 Layer, const glm::vec2& Position, const glm::vec2& Size, float Rotation, const glm::vec4& Color);
public:
    static constexpr uint32 MaxQuadsPerFrame = 10000;
    static constexpr uint32 LayerCount = 16;
private:
    // The index pattern is the same for every quad, so one buffer covers any frame.
    // Vertices change every frame, and the GPU may still be reading the previous frames' copies, so there's one vertex buffer per frame in flight.
    std::vector<std::shared_ptr<IVertexBuffer>> m_QuadVertexBuffers;
    std::shared_ptr<IIndexBuffer> m_QuadIndexBuffer;

    std::array<std::vector<FQuadVertex>, LayerCount> m_LayerVertices;
    std::vector<FQuadVertex> m_SortedVertices;

    CRenderer& m_Renderer;

    glm::mat4 m_WorldToClip = glm::mat4(1.0f);

    uint32 m_QuadCount = 0;
};
