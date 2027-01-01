#pragma once

#include "Renderer2D.h"

class AMETHYST_API CUIRenderer
{
public:
    explicit CUIRenderer(CRenderer2D& Renderer2D);

    void Begin() const;
    void End() const;

    CRenderer2D& GetRenderer2D() const { return m_Renderer2D; }
private:
    CRenderer2D& m_Renderer2D;
    COrthographicCamera m_ScreenSpaceCamera;
};
