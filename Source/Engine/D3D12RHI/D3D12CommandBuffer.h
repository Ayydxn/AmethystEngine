#pragma once

#include "D3D12CommandContext.h"
#include "RHICore/CommandBuffer.h"

#include <d3d12.h>

class CD3D12CommandBuffer final : public ICommandBuffer
{
public:
    // CD3D12CommandContext owns the command list. Not this class.
    explicit CD3D12CommandBuffer(const CD3D12CommandContext& CommandContext);

    ID3D12GraphicsCommandList7* GetHandle() const { return m_GraphicsCommandList; }
private:
    ID3D12GraphicsCommandList7* m_GraphicsCommandList = nullptr;
};
