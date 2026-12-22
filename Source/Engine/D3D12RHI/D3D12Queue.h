#pragma once

#include <d3d12.h>
#include <wrl/client.h>

class CD3D12Queue
{
public:
    CD3D12Queue() = default;
    ~CD3D12Queue();

    CD3D12Queue(const CD3D12Queue&) = delete;
    CD3D12Queue& operator=(const CD3D12Queue&) = delete;

    bool Initialize(ID3D12Device* Device, D3D12_COMMAND_LIST_TYPE CommandListType, const wchar_t* DebugName);

    // Waits for the queue to drain before releasing anything. Safe to call more than once.
    void Destroy();

    void ExecuteCommandLists(uint32 CommandListCount, ID3D12CommandList* const* CommandLists) const;

    // Schedules a fence update behind everything already submitted and returns the value the fence will reach once that work is done.
    uint64 Signal();

    void WaitForFenceValue(uint64 FenceValue) const;
    void WaitIdle();

    bool IsFenceComplete(uint64 FenceValue) const;

    ID3D12CommandQueue* GetHandle() const { return m_Queue.Get(); }
    ID3D12Fence* GetFence() const { return m_Fence.Get(); }
    uint64 GetLastSignaledValue() const { return m_LastSignaledValue; }
private:
    Microsoft::WRL::ComPtr<ID3D12CommandQueue> m_Queue;
    Microsoft::WRL::ComPtr<ID3D12Fence> m_Fence;

    HANDLE m_FenceEvent = nullptr;

    // The most recent value we asked the queue to signal. The fence's own completed value trails behind this until the GPU catches up.
    uint64 m_LastSignaledValue = 0;
};
