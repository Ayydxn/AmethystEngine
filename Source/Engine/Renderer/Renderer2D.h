#pragma once

#include "Renderer.h"
#include "Renderer2DTypes.h"
#include "Camera/OrthographicCamera.h"
#include "RHICore/IndexBuffer.h"
#include "RHICore/Texture.h"
#include "RHICore/VertexBuffer.h"

#include <glm/glm.hpp>

class CSpriteAnimator;

// A rectangle within a texture, in pixels from the top-left. An empty one means the whole image.
struct FTextureRegion
{
    float X = 0.0f;
    float Y = 0.0f;
    float Width = 0.0f;
    float Height = 0.0f;

    bool bIsRotated = false;
};

class AMETHYST_API CRenderer2D
{
public:
    explicit CRenderer2D(CRenderer& Renderer);

    CRenderer2D(const CRenderer2D&) = delete;
    CRenderer2D& operator=(const CRenderer2D&) = delete;

    // Once per frame, around all of the scenes. Nothing is uploaded or drawn until EndFrame().
    void BeginFrame();
    void EndFrame();

    // Everything drawn between these two is seen through the camera. A later scene is drawn on top of an earlier one.
    void BeginScene(const COrthographicCamera& OrthographicCamera);
    void EndScene();

    // Draws a colored quad. Transform maps the unit square onto the quad, see QuadCorners in Renderer2DTypes.h. Color is (R, G, B, A) in [0, 1].
    // Quads on a higher layer are drawn on top of quads on a lower one. Within a layer, the quad submitted last is on top.
    void DrawQuad(uint32 Layer, const glm::mat4& Transform, const glm::vec4& Color);

    void DrawQuad(uint32 Layer, const glm::vec2& Position, const glm::vec2& Size, const glm::vec4& Color);

    void DrawRotatedQuad(uint32 Layer, const glm::vec2& Position, const glm::vec2& Size, float Rotation, const glm::vec4& Color);

    void DrawTexturedQuad(uint32 Layer, const glm::mat4& Transform, const std::shared_ptr<ITexture>& Texture, const FTextureRegion& Region = {},
        const glm::vec4& Tint = glm::vec4(1.0f));

    void DrawTexturedQuad(uint32 Layer, const glm::vec2& Position, const glm::vec2& Size, const std::shared_ptr<ITexture>& Texture,
        const FTextureRegion& Region = {}, const glm::vec4& Tint = glm::vec4(1.0f));

    void DrawAnimatedSprite(uint32 Layer, const glm::vec2& Position, const CSpriteAnimator& Animator, const glm::vec2& Scale = glm::vec2(1.0f), const glm::vec4& Tint = glm::vec4(1.0f));
public:
    static constexpr uint32 MaxQuadsPerFrame = 10000;
    static constexpr uint32 LayerCount = 16;
private:
    // One scene's range of quads within the frame, and the camera to draw it with.
    struct FSceneDrawContext
    {
        uint32 FirstQuad = 0;
        uint32 QuadCount = 0;
        glm::mat4 ViewProjectionMatrix = glm::mat4(1.0f);
    };
private:
    void SubmitQuad(uint32 Layer, const glm::mat4& Transform, const glm::vec4& Color, const ITexture& Texture, const glm::vec2& UVMin, const glm::vec2& UVMax);
private:
    // The index pattern is the same for every quad, so one buffer covers any frame.
    // Vertices change every frame, and the GPU may still be reading the previous frames' copies, so there's one vertex buffer per frame in flight.
    std::vector<std::shared_ptr<IVertexBuffer>> m_QuadVertexBuffers;
    std::shared_ptr<IIndexBuffer> m_QuadIndexBuffer;

    std::array<std::vector<FQuadVertex>, LayerCount> m_LayerVertices;
    std::vector<FQuadVertex> m_FrameVertices; // Every finished scene's vertices, in draw order.
    std::vector<FSceneDrawContext> m_SceneDrawContexts;

    std::shared_ptr<ITexture> m_WhiteTexture; // Colored quads sample this, so we don't have to give a separate pipeline from textured ones.
    std::vector<std::shared_ptr<ITexture>> m_FrameTextures; // Keeps this frame's textures alive.

    CRenderer& m_Renderer;

    uint32 m_QuadCount = 0; // Counts all quads drawn across the current frame.

    bool bIsInFrame = false;
    bool bIsInScene = false;
};
