#include "AmethystPCH.h"
#include "D3D12DynamicRHI.h"

CD3D12DynamicRHI::CD3D12DynamicRHI(CD3D12Context& D3D12Context)
    : m_D3D12Context(D3D12Context) {}

bool CD3D12DynamicRHI::BeginFrame()
{
    return true;
}

void CD3D12DynamicRHI::EndFrame()
{
}
