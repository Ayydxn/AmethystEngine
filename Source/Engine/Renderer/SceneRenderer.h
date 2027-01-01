#pragma once

#include "Renderer2D.h"

class AMETHYST_API CSceneRenderer
{
public:
    explicit CSceneRenderer(CRenderer& Renderer, CRenderer2D& Renderer2D);
    ~CSceneRenderer();

    void BeginScene(const COrthographicCamera& OrthographicCamera);
    void EndScene() const;

    CRenderer2D& GetRenderer2D() const { return m_Renderer2D; }
private:
    void CompositePass() const;
private:
    std::shared_ptr<ITexture> m_SceneColorTexture;

    CRenderer& m_Renderer;
    CRenderer2D& m_Renderer2D;
};
