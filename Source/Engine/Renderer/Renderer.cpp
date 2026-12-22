#include "AmethystPCH.h"
#include "Renderer.h"
#include "Renderer2DTypes.h"
#include "Misc/Paths.h"

void CRenderer::Initialize()
{
    m_ShaderCompiler.Initialize(m_RHIBackend);

    LoadShader(CPaths::GetShadersDirectory() / "Renderer2DQuad");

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
        .ColorFormat = m_RHIContext.GetBackBufferFormat(),
        .DebugName = "Renderer2D - Quads"
    });
}

void CRenderer::Shutdown()
{
    m_GraphicsPipelineManager.Clear();

    m_ShaderCompiler.Shutdown();
}

ERHIFrameStatus CRenderer::BeginFrame() const
{
    return m_DynamicRHI.BeginFrame();
}

bool CRenderer::EndFrame() const
{
    return m_DynamicRHI.EndFrame();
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

FShaderLoadContext CRenderer::MakeShaderLoadContext()
{
    return
    {
        .RHIBackend = m_RHIBackend,
        .RHIContext = &m_RHIContext,
        .ShaderCompiler = &m_ShaderCompiler
    };
}
