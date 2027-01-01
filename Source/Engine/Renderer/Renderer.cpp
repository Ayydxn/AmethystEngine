#include "AmethystPCH.h"
#include "Renderer.h"
#include "Renderer2DTypes.h"
#include "Misc/Paths.h"

void CRenderer::Initialize()
{
    m_ShaderCompiler.Initialize(m_RHIBackend);

    LoadShader(CPaths::GetShadersDirectory() / "Renderer2DQuad");
    LoadShader(CPaths::GetShadersDirectory() / "Composite");

    m_GraphicsPipelineManager.GetOrCreate("Renderer2DQuad", {
        .Shader = m_ShaderLibrary.GetShader("Renderer2DQuad"),
        .VertexBufferLayout = GetQuadVertexBufferLayout(),
        .RasterizerState = {
            .CullMode = ECullMode::None // Mirrored quads (negative scale) wind the other way, so nothing gets culled.
        },
        .DepthStencilState = {
            .bEnableDepthTesting = false,
            .bEnableDepthWriting = false
        },
        .BlendState = {
            .bEnableBlending = true
        },
        .ColorFormat = EPixelFormat::RGBA16Float,
        .DebugName = "Renderer2D - Quads"
    });

    m_GraphicsPipelineManager.GetOrCreate("Composite", {
        .Shader = m_ShaderLibrary.GetShader("Composite"),
        .VertexBufferLayout = {},
        .RasterizerState = {
            .CullMode = ECullMode::None
        },
        .DepthStencilState = {
            .bEnableDepthTesting = false,
            .bEnableDepthWriting = false
        },
        .BlendState = {},
        .ColorFormat = m_RHIContext.GetBackBufferFormat(),
        .DebugName = "Composite"
    });
}

void CRenderer::Shutdown()
{
    m_SceneColorTexture.reset();

    m_GraphicsPipelineManager.Clear();

    m_ShaderCompiler.Shutdown();
}

ERHIFrameStatus CRenderer::BeginFrame()
{
    const ERHIFrameStatus FrameStatus = m_DynamicRHI.BeginFrame();
    if (FrameStatus != ERHIFrameStatus::Ready)
        return FrameStatus;

    constexpr glm::vec4 ClearColor = { 0.0509f, 0.0509f, 0.0509f, 1.0f };
    const uint32 Width = m_DynamicRHI.GetBackBufferWidth();
    const uint32 Height = m_DynamicRHI.GetBackBufferHeight();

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

        m_SceneColorTexture = CreateTexture(m_RHIBackend, m_RHIContext, TextureDescription);
    }

    BeginRenderPass({
        .ColorTarget = m_SceneColorTexture.get(),
        .ClearColor = ClearColor
    });

    return FrameStatus;
}

bool CRenderer::EndFrame() const
{
    EndRenderPass();

    return m_DynamicRHI.EndFrame();
}

void CRenderer::BeginRenderPass(const FRenderPassDescription& Description) const
{
    m_DynamicRHI.BeginRenderPass(Description);
}

void CRenderer::EndRenderPass() const
{
    m_DynamicRHI.EndRenderPass();
}

void CRenderer::BindGraphicsPipeline(const IGraphicsPipeline& GraphicsPipeline) const
{
    m_DynamicRHI.BindGraphicsPipeline(GraphicsPipeline);
}

void CRenderer::BindVertexBuffer(const IVertexBuffer& VertexBuffer) const
{
    m_DynamicRHI.BindVertexBuffer(VertexBuffer);
}

void CRenderer::BindIndexBuffer(const IIndexBuffer& IndexBuffer) const
{
    m_DynamicRHI.BindIndexBuffer(IndexBuffer);
}

void CRenderer::SetConstants(const void* Data, uint32 SizeInBytes) const
{
    m_DynamicRHI.SetConstants(Data, SizeInBytes);
}

void CRenderer::DrawIndexed(uint32 IndexCount, uint32 InstanceCount, uint32 FirstIndex) const
{
    m_DynamicRHI.DrawIndexed(IndexCount, InstanceCount, FirstIndex);
}

void CRenderer::AddShader(const std::shared_ptr<IShader>& Shader)
{
    m_ShaderLibrary.Add(Shader);
}

void CRenderer::LoadShader(const std::filesystem::path& Filepath)
{
    m_ShaderLibrary.Load(MakeShaderLoadContext(), Filepath);
}

void CRenderer::LoadShader(const std::string& Name, const std::filesystem::path& Filepath)
{
    m_ShaderLibrary.Load(MakeShaderLoadContext(), Name, Filepath);
}

void CRenderer::CompositeScene() const
{
    EndRenderPass();

    // The EndRenderPass call to go with this is in EndFrame
    BeginRenderPass({
        .LoadOperation = ELoadOperation::Discard
    });

    const uint32 SceneTextureIndex = m_SceneColorTexture->GetDescriptorIndex();

    BindGraphicsPipeline(*GetGraphicsPipeline("Composite"));
    SetConstants(&SceneTextureIndex, sizeof(SceneTextureIndex));

    // TODO: (Ayydxn) Maybe add a forwarding function for this to this class?
    m_DynamicRHI.Draw(3);
}

FShaderLoadContext CRenderer::MakeShaderLoadContext()
{
    return
    {
        .RHIBackend = m_RHIBackend,
        .RHIContext = &m_RHIContext,
        .ShaderCompiler = &m_ShaderCompiler
    };
}
