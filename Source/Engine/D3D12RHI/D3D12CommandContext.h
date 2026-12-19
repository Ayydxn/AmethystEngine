#pragma once

#include "D3D12Queue.h"

#include <d3d12.h>
#include <wrl/client.h>

class CD3D12CommandContext
{
public:
    CD3D12CommandContext() = default;

    CD3D12CommandContext(const CD3D12CommandContext&) = delete;
    CD3D12CommandContext& operator=(const CD3D12CommandContext&) = delete;

    bool Initialize(ID3D12Device10* Device, CD3D12Queue& Queue, uint32 FramesInFlight);
    void Destroy();

    bool BeginFrame(uint32 FrameIndex);
    bool Submit();

    ID3D12GraphicsCommandList7* GetCommandList() const { return m_CommandList.Get(); }
private:
    std::vector<Microsoft::WRL::ComPtr<ID3D12CommandAllocator>> m_CommandAllocators;
    std::vector<uint64> m_FrameFenceValues;

    Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList7> m_CommandList;

    CD3D12Queue* m_Queue = nullptr;

    uint32 m_ActiveFrameIndex = 0;
};
