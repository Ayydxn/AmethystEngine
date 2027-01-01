#include "AmethystPCH.h"
#include "SceneRenderer.h"

CSceneRenderer::CSceneRenderer(CRenderer& Renderer, CRenderer2D& Renderer2D)
    : m_Renderer(Renderer), m_Renderer2D(Renderer2D) {}

CSceneRenderer::~CSceneRenderer()
{
    m_SceneColorTexture.reset();
}

void CSceneRenderer::BeginScene(const COrthographicCamera& OrthographicCamera)
{
    constexpr glm::vec4 ClearColor = { 0.0509f, 0.0509f, 0.0509f, 1.0f };
    const uint32 Width = m_Renderer.GetDynamicRHI().GetBackBufferWidth();
    const uint32 Height = m_Renderer.GetDynamicRHI().GetBackBufferHeight();

    // Created on the first frame, and again after a resize.
    if (!m_SceneColorTexture || m_SceneColorTexture->GetWidth() != Width || m_SceneColorTexture->GetHeight() != Height)
    {
        FTextureDescription TextureDescription = {};
        TextureDescription.Width = Width;
        TextureDescription.Height = Height;
        TextureDescription.ContentWidth = Width;
        TextureDescription.ContentHeight = Height;
        TextureDescription.Format = ETextureFormat::RGBA16Float;
        TextureDescription.ClearColor = ClearColor;
        TextureDescription.bIsRenderTarget = true;
        TextureDescription.DebugName = "Scene Color";

        m_SceneColorTexture = CreateTexture(m_Renderer.GetRHIBackend(), m_Renderer.GetRHIContext(), TextureDescription);
    }

    m_Renderer.BeginRenderPass({
        .ColorTarget = m_SceneColorTexture.get(),
        .ClearColor = ClearColor
    });
    m_Renderer2D.BeginScene(OrthographicCamera, ERenderer2DTarget::Scene);
}

void CSceneRenderer::EndScene() const
{
    m_Renderer2D.EndScene();
    m_Renderer.EndRenderPass();

    // The render passes for any enabled post-processing effects go here before we composite the scene.

    CompositePass();
}

void CSceneRenderer::CompositePass() const
{
    m_Renderer.BeginRenderPass({
        .LoadOperation = ELoadOperation::Discard
    });

    const uint32 SceneTextureIndex = m_SceneColorTexture->GetDescriptorIndex();

    m_Renderer.BindGraphicsPipeline(*m_Renderer.GetGraphicsPipeline("SceneComposite"));
    m_Renderer.SetConstants(&SceneTextureIndex, sizeof(SceneTextureIndex));
    m_Renderer.Draw(3);

    m_Renderer.EndRenderPass();
}
