#include "AmethystPCH.h"
#include "D3D12Context.h"

bool CD3D12Context::Initialize()
{
    return true;
}

void CD3D12Context::Destroy()
{
    WaitIdle();
}

void CD3D12Context::WaitIdle()
{
}

void CD3D12Context::OnWindowResized(uint32 NewWidth, uint32 NewHeight)
{
}
