#pragma once

#include "D3D12Context.h"
#include "RHICore/DynamicRHI.h"

class CD3D12DynamicRHI final : public IDynamicRHI
{
public:
    explicit CD3D12DynamicRHI(CD3D12Context& D3D12Context);
    ~CD3D12DynamicRHI() override = default;

    bool BeginFrame() override;
    void EndFrame() override;
private:
    CD3D12Context& m_D3D12Context;
};
