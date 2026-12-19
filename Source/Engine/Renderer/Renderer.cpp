#include "AmethystPCH.h"
#include "Renderer.h"

void CRenderer::Initialize()
{
}

ERHIFrameStatus CRenderer::BeginFrame() const
{
    return m_DynamicRHI.BeginFrame();
}

bool CRenderer::EndFrame() const
{
    return m_DynamicRHI.EndFrame();
}
