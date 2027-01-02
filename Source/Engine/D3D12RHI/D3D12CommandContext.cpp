#include "AmethystPCH.h"
#include "D3D12CommandContext.h"
#include "D3D12Utils.h"
#include "Performance/FrameProfiler.h"

bool CD3D12CommandContext::Initialize(ID3D12Device10* Device, CD3D12Queue& Queue, uint32 FramesInFlight)
{
    m_Queue = &Queue;

    m_CommandAllocators.resize(FramesInFlight);

    // Fence values start at 0, which a fence always reports as already reached, so the first use of each slot never waits.
    m_FrameFenceValues.assign(FramesInFlight, 0);

    for (uint32 FrameIndex = 0; FrameIndex < FramesInFlight; FrameIndex++)
    {
        if (!D3D12_CHECK(Device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&m_CommandAllocators[FrameIndex]))))
            return false;

        m_CommandAllocators[FrameIndex]->SetName(std::format(L"Command Allocator {}", FrameIndex).c_str());
    }

    if (!D3D12_CHECK(Device->CreateCommandList1(0, D3D12_COMMAND_LIST_TYPE_DIRECT, D3D12_COMMAND_LIST_FLAG_NONE, IID_PPV_ARGS(&m_CommandList))))
        return false;

    m_CommandList->SetName(L"Graphics Command List");

    return true;
}

void CD3D12CommandContext::Destroy()
{
    m_CommandList.Reset();
    m_CommandAllocators.clear();
    m_FrameFenceValues.clear();

    m_Queue = nullptr;
}

bool CD3D12CommandContext::BeginFrame(uint32 FrameIndex)
{
    if (FrameIndex >= m_CommandAllocators.size())
    {
        ENGINE_LOG_ERROR_TAG("D3D12RHI", "Frame index {} is out of range (we only have {} frames in flight).", FrameIndex, m_CommandAllocators.size());
        return false;
    }

    m_ActiveFrameIndex = FrameIndex;

    {
        AMETHYST_PROFILE_TIMED_SCOPE(FenceWait)

        // This allocator was last used FramesInFlight frames ago. It can only be reset once the GPU has finished executing everything recorded into it.
        // If the CPU is running ahead of the GPU, this is the wait that holds it back.
        m_Queue->WaitForFenceValue(m_FrameFenceValues[FrameIndex]);
    }

    ID3D12CommandAllocator* CommandAllocator = m_CommandAllocators[FrameIndex].Get();
    if (!D3D12_CHECK(CommandAllocator->Reset()))
        return false;

    return D3D12_CHECK(m_CommandList->Reset(CommandAllocator, nullptr));
}

bool CD3D12CommandContext::Submit()
{
    if (!D3D12_CHECK(m_CommandList->Close()))
        return false;

    ID3D12CommandList* CommandLists[] = { m_CommandList.Get() };
    m_Queue->ExecuteCommandLists(1, CommandLists);

    // The queue sets the fence to this value once everything submitted so far has finished.
    // BeginFrame() waits on it before reusing this slot's allocator.
    m_FrameFenceValues[m_ActiveFrameIndex] = m_Queue->Signal();

    return true;
}
