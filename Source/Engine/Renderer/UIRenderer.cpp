#include "AmethystPCH.h"
#include "UIRenderer.h"

CUIRenderer::CUIRenderer(CRenderer2D& Renderer2D)
    : m_Renderer2D(Renderer2D) {}

void CUIRenderer::Begin() const
{
    m_Renderer2D.BeginScene(m_ScreenSpaceCamera, ERenderer2DTarget::UI);
}

void CUIRenderer::End() const
{
    m_Renderer2D.EndScene();
}
