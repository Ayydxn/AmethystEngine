#include "AmethystPCH.h"
#include "Renderer.h"
#include "Renderer2DTypes.h"
#include "Misc/Paths.h"

void CRenderer::Initialize()
{
    m_ShaderCompiler.Initialize(m_RHIBackend);

    LoadShader(CPaths::GetShadersDirectory() / "Renderer2DQuad");
    LoadShader(CPaths::GetShadersDirectory() / "SceneComposite");

    FGraphicsPipelineDescription QuadGraphicsPipelineDescription = {};
    QuadGraphicsPipelineDescription.Shader = m_ShaderLibrary.GetShader("Renderer2DQuad");
    QuadGraphicsPipelineDescription.VertexBufferLayout = GetQuadVertexBufferLayout();
    QuadGraphicsPipelineDescription.RasterizerState = {
        .CullMode = ECullMode::None // Mirrored quads (negative scale) wind the other way, so nothing gets culled.
    };
    QuadGraphicsPipelineDescription.DepthStencilState = {
        .bEnableDepthTesting = false,
        .bEnableDepthWriting = false
    };
    QuadGraphicsPipelineDescription.BlendState = {
        .bEnableBlending = true
    };
    QuadGraphicsPipelineDescription.ColorFormat = EPixelFormat::RGBA16Float;
    QuadGraphicsPipelineDescription.DebugName = "Renderer2D - Quads";

    m_GraphicsPipelineManager.GetOrCreate("Renderer2DQuad", QuadGraphicsPipelineDescription);

    QuadGraphicsPipelineDescription.ColorFormat = m_RHIContext.GetBackBufferFormat();
    QuadGraphicsPipelineDescription.DebugName = "Renderer2D - Quads (UI)";

    m_GraphicsPipelineManager.GetOrCreate("Renderer2DQuadUI", QuadGraphicsPipelineDescription);

    m_GraphicsPipelineManager.GetOrCreate("SceneComposite", {
        .Shader = m_ShaderLibrary.GetShader("SceneComposite"),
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
        .DebugName = "Scene Composite"
    });
}

void CRenderer::Shutdown()
{
    m_ShaderCompiler.Shutdown();
}

ERHIFrameStatus CRenderer::BeginFrame() const
{
    const ERHIFrameStatus FrameStatus = m_DynamicRHI.BeginFrame();
    if (FrameStatus == ERHIFrameStatus::Ready)
    {
        BeginRenderPass({
            .ClearColor = { 0.0f, 0.0f, 0.0f, 1.0f }
        });
        EndRenderPass();
    }

    return FrameStatus;
}

bool CRenderer::EndFrame() const
{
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

void CRenderer::Draw(uint32 VertexCount) const
{
    m_DynamicRHI.Draw(VertexCount);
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

FShaderLoadContext CRenderer::MakeShaderLoadContext()
{
    return
    {
        .RHIBackend = m_RHIBackend,
        .RHIContext = &m_RHIContext,
        .ShaderCompiler = &m_ShaderCompiler
    };
}
