#pragma once

#include "D3D12Context.h"
#include "RHICore/DynamicRHI.h"

class CD3D12DynamicRHI final : public IDynamicRHI
{
public:
    explicit CD3D12DynamicRHI(CD3D12Context& D3D12Context);
    ~CD3D12DynamicRHI() override = default;

    ERHIFrameStatus BeginFrame() override;
    bool EndFrame() override;
private:
    CD3D12Context& m_D3D12Context;
    CD3D12SwapChain& m_SwapChain;
    CD3D12CommandContext& m_CommandContext;

    uint32 m_FrameIndex = 0;
};
