#include "AmethystPCH.h"
#include "Renderer.h"

void CRenderer::Initialize()
{
    m_ShaderCompiler.Initialize(m_RHIBackend);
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
