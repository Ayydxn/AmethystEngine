#include "AmethystPCH.h"
#include "Renderer2D.h"
#include "Renderer2DTypes.h"
#include "Asset/Sprites/SpriteAnimator.h"

#include <glm/ext/matrix_transform.hpp>

CRenderer2D::CRenderer2D(CRenderer& Renderer)
    : m_Renderer(Renderer)
{
    // Every quad is two triangles over its four corners: (0, 1, 2) and (2, 3, 0), offset by four vertices per quad.
    std::vector<uint32> QuadIndices;
    QuadIndices.reserve(static_cast<size_t>(MaxQuadsPerFrame) * 6);

    for (uint32 QuadIndex = 0; QuadIndex < MaxQuadsPerFrame; ++QuadIndex)
    {
        const uint32 FirstVertex = QuadIndex * 4;

        QuadIndices.insert(QuadIndices.end(), { FirstVertex + 0, FirstVertex + 1, FirstVertex + 2, FirstVertex + 2, FirstVertex + 3, FirstVertex + 0 });
    }

    m_QuadIndexBuffer = CreateIndexBuffer(m_Renderer.GetRHIBackend(), m_Renderer.GetRHIContext(), {
        .SizeInBytes = QuadIndices.size() * sizeof(uint32),
        .InitialData = QuadIndices.data()
    });

    for (uint32 FrameIndex = 0; FrameIndex < m_Renderer.GetFramesInFlight(); ++FrameIndex)
    {
        m_QuadVertexBuffers.push_back(CreateVertexBuffer(m_Renderer.GetRHIBackend(), m_Renderer.GetRHIContext(), {
            .Usage = EVertexBufferUsage::Dynamic,
            .Layout = GetQuadVertexBufferLayout(),
            .SizeInBytes = static_cast<uint64>(MaxQuadsPerFrame) * 4 * sizeof(FQuadVertex)
        }));
    }

    m_FrameVertices.reserve(static_cast<size_t>(MaxQuadsPerFrame) * 4);

    constexpr uint8 WhiteTextureData[4] = { 255, 255, 255, 255 };

    m_WhiteTexture = CreateTexture(m_Renderer.GetRHIBackend(), m_Renderer.GetRHIContext(), { .DebugName = "Renderer2D - White" }, WhiteTextureData);
    verifyEnginef(m_WhiteTexture, "Failed to create the white texture for Renderer2D!")
}

void CRenderer2D::BeginFrame()
{
    verifyEnginef(!bIsInFrame, "CRenderer2D::BeginFrame() called while already inside a frame!")

    bIsInFrame = true;
    m_QuadCount = 0;

    m_FrameVertices.clear();
    m_SceneDrawContexts.clear();
}

void CRenderer2D::EndFrame()
{
    verifyEnginef(bIsInFrame, "CRenderer2D::EndFrame() called without a matching BeginFrame()!")
    verifyEnginef(!bIsInScene, "CRenderer2D::EndFrame() called while a scene is still open!")

    bIsInFrame = false;

    if (m_QuadCount == 0)
        return;

    const std::shared_ptr<IVertexBuffer>& QuadVertexBuffer = m_QuadVertexBuffers[m_Renderer.GetCurrentFrameIndex()];
    QuadVertexBuffer->SetData(m_FrameVertices.data(), m_FrameVertices.size() * sizeof(FQuadVertex));

    m_Renderer.BindGraphicsPipeline(*m_Renderer.GetGraphicsPipeline("Renderer2DQuad"));
    m_Renderer.BindVertexBuffer(*QuadVertexBuffer);
    m_Renderer.BindIndexBuffer(*m_QuadIndexBuffer);

    for (const auto& [FirstQuad, QuadCount, ViewProjectionMatrix] : m_SceneDrawContexts)
    {
        if (QuadCount == 0)
            continue;

        const FGlobalUniforms GlobalUniforms = {
            .ViewProjectionMatrix = ViewProjectionMatrix
        };

        m_Renderer.SetConstants(&GlobalUniforms, sizeof(FGlobalUniforms));
        m_Renderer.DrawIndexed(QuadCount * 6, 1, FirstQuad * 6);
    }
}

void CRenderer2D::BeginScene(const COrthographicCamera& OrthographicCamera)
{
    verifyEnginef(bIsInFrame, "CRenderer2D::BeginScene() called outside of BeginFrame()/EndFrame()!")
    verifyEnginef(!bIsInScene, "CRenderer2D::BeginScene() called while a scene is already active!")

    bIsInScene = true;

    m_SceneDrawContexts.push_back({
        .FirstQuad = m_QuadCount,
        .ViewProjectionMatrix = OrthographicCamera.GetViewProjectionMatrix()
    });

    for (std::vector<FQuadVertex>& LayerVertices : m_LayerVertices)
        LayerVertices.clear();
}

void CRenderer2D::EndScene()
{
    verifyEnginef(bIsInScene, "CRenderer2D::EndScene() called without a matching BeginScene()!")
    if (!bIsInScene)
        return;

    bIsInScene = false;

    FSceneDrawContext& SceneDrawContext = m_SceneDrawContexts.back();
    SceneDrawContext.QuadCount = m_QuadCount - SceneDrawContext.FirstQuad;

    // Lower layers first. Each layer already holds its quads in submission order.
    for (const std::vector<FQuadVertex>& LayerVertices : m_LayerVertices)
        m_FrameVertices.insert(m_FrameVertices.end(), LayerVertices.begin(), LayerVertices.end());
}

void CRenderer2D::DrawQuad(uint32 Layer, const glm::mat4& Transform, const glm::vec4& Color)
{
    SubmitQuad(Layer, Transform, Color, *m_WhiteTexture, { 0.0f, 0.0f }, { 1.0f, 1.0f });
}

void CRenderer2D::DrawQuad(uint32 Layer, const glm::vec2& Position, const glm::vec2& Size, const glm::vec4& Color)
{
    const glm::mat4 Transform = glm::translate(glm::mat4(1.0f), { Position.x, Position.y, 0.0f }) *
            glm::scale(glm::mat4(1.0f), { Size.x, Size.y, 1.0f });

    DrawQuad(Layer, Transform, Color);
}

void CRenderer2D::DrawRotatedQuad(uint32 Layer, const glm::vec2& Position, const glm::vec2& Size, float Rotation, const glm::vec4& Color)
{
    const glm::mat4 Transform = glm::translate(glm::mat4(1.0f), { Position.x, Position.y, 0.0f }) *
        glm::rotate(glm::mat4(1.0f), glm::radians(Rotation), { 0, 0, 1 }) *
        glm::scale(glm::mat4(1.0f), { Size.x, Size.y, 1.0f });

    DrawQuad(Layer, Transform, Color);
}

void CRenderer2D::DrawTexturedQuad(uint32 Layer, const glm::mat4& Transform, const std::shared_ptr<ITexture>& Texture, const FTextureRegion& Region, const glm::vec4& Tint)
{
    verifyEnginef(Texture, "Failed to draw a textured quad! The texture is null!")
    if (!Texture)
        return;

    const glm::vec2 TextureSize(static_cast<float>(Texture->GetWidth()), static_cast<float>(Texture->GetHeight()));

    glm::vec2 PixelMin(Region.X, Region.Y);
    glm::vec2 PixelSize(Region.Width, Region.Height);

    // The content size leaves out any padding the import added.
    if (PixelSize.x == 0.0f || PixelSize.y == 0.0f)
    {
        PixelMin = { 0.0f, 0.0f };
        PixelSize = { static_cast<float>(Texture->GetContentWidth()), static_cast<float>(Texture->GetContentHeight()) };
    }

    if (m_FrameTextures.empty() || m_FrameTextures.back() != Texture)
        m_FrameTextures.push_back(Texture);

    SubmitQuad(Layer, Transform, Tint, *Texture, PixelMin / TextureSize, (PixelMin + PixelSize) / TextureSize);
}

void CRenderer2D::DrawTexturedQuad(uint32 Layer, const glm::vec2& Position, const glm::vec2& Size, const std::shared_ptr<ITexture>& Texture,
    const FTextureRegion& Region, const glm::vec4& Tint)
{
    const glm::mat4 Transform = glm::translate(glm::mat4(1.0f), { Position.x, Position.y, 0.0f }) *
        glm::scale(glm::mat4(1.0f), { Size.x, Size.y, 1.0f });

    DrawTexturedQuad(Layer, Transform, Texture, Region, Tint);
}

void CRenderer2D::DrawAnimatedSprite(uint32 Layer, const glm::vec2& Position, const CSpriteAnimator& Animator, const glm::vec2& Scale, const glm::vec4& Tint)
{
    const FSpriteFrame* SpriteFrame = Animator.GetFrame();
    if (!SpriteFrame)
        return;

    const FTextureRegion& TextureRegion = SpriteFrame->Region;
    const glm::vec2 UprightSize = TextureRegion.bIsRotated ? glm::vec2(TextureRegion.Height, TextureRegion.Width) :
        glm::vec2(TextureRegion.Width, TextureRegion.Height);
    const glm::vec2 TopLeft = Position + (Animator.GetAnimation()->Offset + SpriteFrame->TrimOffset) * Scale;

    DrawTexturedQuad(Layer, TopLeft, UprightSize * Scale, Animator.GetSpriteSheet()->GetTexture(), TextureRegion, Tint);
}

void CRenderer2D::SubmitQuad(uint32 Layer, const glm::mat4& Transform, const glm::vec4& Color, const ITexture& Texture, const glm::vec2& UVMin, const glm::vec2& UVMax)
{
    verifyEnginef(bIsInScene, "Failed to draw a quad! DrawQuad() must be called between BeginScene() and EndScene()!")
    if (!bIsInScene)
        return;

    verifyEnginef(Layer < LayerCount, "Failed to draw a quad! Layer {} is out of range (there are {} layers)!", Layer, LayerCount)
    if (Layer >= LayerCount)
        return;

    verifyEnginef(m_QuadCount < MaxQuadsPerFrame, "Failed to draw a quad! More than {} quads were submitted in a single frame!", MaxQuadsPerFrame)
    if (m_QuadCount >= MaxQuadsPerFrame)
        return;

    std::vector<FQuadVertex>& LayerVertices = m_LayerVertices[Layer];

    const uint32 TextureData = Texture.GetDescriptorIndex() | (Texture.GetFilter() == ETextureFilter::Nearest ? NearestSamplingBit : 0u);

    for (const glm::vec2& QuadCorner : QuadCorners)
    {
        FQuadVertex QuadVertex;
        QuadVertex.Position = glm::vec3(Transform * glm::vec4(QuadCorner, 0.0f, 1.0f));
        QuadVertex.Color = Color;
        QuadVertex.TextureCoords = UVMin + QuadCorner * (UVMax - UVMin);
        QuadVertex.TextureData = TextureData;

        LayerVertices.push_back(QuadVertex);
    }

    m_QuadCount++;
}
