#pragma once

#include "RHICore/RHIContext.h"

class CD3D12Context final : public IRHIContext
{
public:
    bool Initialize() override;
    void Destroy() override;

    void WaitIdle() override;

    void OnWindowResized(uint32 NewWidth, uint32 NewHeight) override;
};
