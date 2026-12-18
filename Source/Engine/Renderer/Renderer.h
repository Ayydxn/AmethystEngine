#pragma once

#include "Core/CoreDefines.h"
#include "RHICore/RHIContext.h"

class AMETHYST_API CRenderer
{
public:
    explicit CRenderer(ERHIBackend RHIBackend, IRHIContext& RHIContext)
        : m_RHIBackend(RHIBackend), m_RHIContext(RHIContext) {}

    CRenderer(const CRenderer&) = delete;
    CRenderer& operator=(const CRenderer&) = delete;

    void Initialize();

    bool BeginFrame() const;
    void EndFrame() const;

    ERHIBackend GetRHIBackend() const { return m_RHIBackend; }
    IRHIContext& GetRHIContext() const { return m_RHIContext; }
private:
    ERHIBackend m_RHIBackend;
    IRHIContext& m_RHIContext;
};
