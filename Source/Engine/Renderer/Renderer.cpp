#include "AmethystPCH.h"
#include "Renderer.h"

void CRenderer::Initialize()
{
}

bool CRenderer::BeginFrame() const
{
    return m_DynamicRHI.BeginFrame();
}

void CRenderer::EndFrame() const
{
    m_DynamicRHI.EndFrame();
}
