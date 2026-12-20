#pragma once

#include "Core/CoreDefines.h"
#include "RHICore/DynamicRHI.h"
#include "RHICore/RHIContext.h"
#include "Shaders/ShaderCompiler.h"

class AMETHYST_API CRenderer
{
public:
    explicit CRenderer(ERHIBackend RHIBackend, IRHIContext& RHIContext, IDynamicRHI& DynamicRHI)
        : m_RHIBackend(RHIBackend), m_RHIContext(RHIContext), m_DynamicRHI(DynamicRHI) {}

    CRenderer(const CRenderer&) = delete;
    CRenderer& operator=(const CRenderer&) = delete;

    void Initialize();
    void Shutdown();

    ERHIFrameStatus BeginFrame() const;
    bool EndFrame() const;

    ERHIBackend GetRHIBackend() const { return m_RHIBackend; }
    IRHIContext& GetRHIContext() const { return m_RHIContext; }
private:
    ERHIBackend m_RHIBackend;
    IRHIContext& m_RHIContext;
    IDynamicRHI& m_DynamicRHI;

    CShaderCompiler m_ShaderCompiler;
};
