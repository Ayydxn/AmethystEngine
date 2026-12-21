#include "AmethystPCH.h"
#include "Renderer.h"
#include "Misc/Paths.h"

void CRenderer::Initialize()
{
    m_ShaderCompiler.Initialize(m_RHIBackend);

    LoadShader(CPaths::GetShadersDirectory() / "Triangle");

    m_GraphicsPipelineManager.GetOrCreate("Triangle", {
        .Shader = m_ShaderLibrary.GetShader("Triangle"),
        .VertexBufferLayout = {
            { "Position", EShaderDataType::Float3 },
            { "Color", EShaderDataType::Float3 }
        },
        .DepthStencilState = {
            .bEnableDepthTesting = false,
            .bEnableDepthWriting = false
        },
        .ColorFormat = m_RHIContext.GetBackBufferFormat(),
        .DebugName = "Triangle"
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

void CRenderer::DrawIndexed(uint32 IndexCount, uint32 InstanceCount) const
{
    m_DynamicRHI.DrawIndexed(IndexCount, InstanceCount);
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
