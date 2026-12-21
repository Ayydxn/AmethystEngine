#include "AmethystPCH.h"
#include "D3D12Queue.h"
#include "D3D12Utils.h"

CD3D12Queue::~CD3D12Queue()
{
    Destroy();
}

bool CD3D12Queue::Initialize(ID3D12Device* Device, D3D12_COMMAND_LIST_TYPE CommandListType, const wchar_t* DebugName)
{
    D3D12_COMMAND_QUEUE_DESC CommandQueueDescription;
    CommandQueueDescription.Type = CommandListType;
    CommandQueueDescription.Priority = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL;
    CommandQueueDescription.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
    CommandQueueDescription.NodeMask = 0;

    if (!D3D12_CHECK(Device->CreateCommandQueue(&CommandQueueDescription, IID_PPV_ARGS(&m_Queue))))
        return false;

    // The fence starts at 0, so the first value we ever signal is 1. A wait on 0 is therefore always already satisfied.
    if (!D3D12_CHECK(Device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&m_Fence))))
        return false;

    // Auto-reset, initially unsignaled. SetEventOnCompletion() sets this event when the fence reaches the value we're waiting for.
    m_FenceEvent = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (!m_FenceEvent)
    {
        ENGINE_LOG_ERROR_TAG("D3D12RHI", "Failed to create the fence event! (Win32 error {})", GetLastError());
        return false;
    }

    // Debug names show up in PIX captures and in debug layer messages.
    m_Queue->SetName(DebugName);
    m_Fence->SetName((std::wstring(DebugName) + L" Fence").c_str());

    return true;
}

void CD3D12Queue::Destroy()
{
    // Nothing may be released while the GPU could still be using it.
    if (m_Queue && m_Fence && m_FenceEvent)
        WaitIdle();

    if (m_FenceEvent)
    {
        CloseHandle(m_FenceEvent);
        m_FenceEvent = nullptr;
    }

    m_Fence.Reset();
    m_Queue.Reset();

    m_LastSignaledValue = 0;
}

void CD3D12Queue::ExecuteCommandLists(uint32 CommandListCount, ID3D12CommandList* const* CommandLists) const
{
    m_Queue->ExecuteCommandLists(CommandListCount, CommandLists);
}

uint64 CD3D12Queue::Signal()
{
    const uint64 FenceValue = ++m_LastSignaledValue;
    D3D12_CHECK(m_Queue->Signal(m_Fence.Get(), FenceValue));

    return FenceValue;
}

void CD3D12Queue::WaitForFenceValue(uint64 FenceValue) const
{
    // Waiting for a value that was never signaled would block forever, so treat it as the bug it is instead of hanging.
    if (FenceValue > m_LastSignaledValue)
    {
        ENGINE_LOG_ERROR_TAG("D3D12RHI", "Attempted to wait for fence value {}, but the queue has only signaled up to {}. That wait would never finish.", FenceValue,
            m_LastSignaledValue);

        return;
    }

    // Skip the kernel round trip when the GPU is already past this point.
    if (IsFenceComplete(FenceValue))
        return;

    if (!D3D12_CHECK(m_Fence->SetEventOnCompletion(FenceValue, m_FenceEvent)))
        return;

    // If the device is removed, D3D12 completes every fence (the completed value becomes UINT64_MAX), so this wait still ends.
    WaitForSingleObject(m_FenceEvent, INFINITE);
}

void CD3D12Queue::WaitIdle()
{
    if (!m_Queue || !m_Fence || !m_FenceEvent)
        return;

    WaitForFenceValue(Signal());
}

bool CD3D12Queue::IsFenceComplete(uint64 FenceValue) const
{
    return m_Fence->GetCompletedValue() >= FenceValue;
}
