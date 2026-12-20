#include "AmethystPCH.h"
#include "Renderer.h"

void CRenderer::Initialize()
{
    m_ShaderCompiler.Initialize(m_RHIBackend);
}

void CRenderer::Shutdown()
{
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
