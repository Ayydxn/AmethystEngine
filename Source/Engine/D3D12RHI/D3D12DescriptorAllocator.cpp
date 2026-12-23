#include "AmethystPCH.h"
#include "D3D12DescriptorAllocator.h"

void CD3D12DescriptorAllocator::Initialize(ID3D12Device* Device, ID3D12DescriptorHeap* DescriptorHeap)
{
    const D3D12_DESCRIPTOR_HEAP_DESC DescriptorHeapDescription = DescriptorHeap->GetDesc();

    m_CPUStart = DescriptorHeap->GetCPUDescriptorHandleForHeapStart();
    m_GPUStart = DescriptorHeap->GetGPUDescriptorHandleForHeapStart();
    m_DescriptorSize = Device->GetDescriptorHandleIncrementSize(DescriptorHeapDescription.Type);

    m_FreeSlots.clear();

    for (uint32 Slot = DescriptorHeapDescription.NumDescriptors; Slot > 0; --Slot)
        m_FreeSlots.push_back(Slot - 1);
}

void CD3D12DescriptorAllocator::Allocate(D3D12_CPU_DESCRIPTOR_HANDLE* OutCPUDescriptorHandle, D3D12_GPU_DESCRIPTOR_HANDLE* OutGPUDescriptorHandle)
{
    verifyEnginef(!m_FreeSlots.empty(), "The descriptor heap is full!")
    if (m_FreeSlots.empty())
        return;

    const uint32 Slot = m_FreeSlots.back();

    m_FreeSlots.pop_back();

    OutCPUDescriptorHandle->ptr = m_CPUStart.ptr + static_cast<SIZE_T>(Slot) * m_DescriptorSize;
    OutGPUDescriptorHandle->ptr = m_GPUStart.ptr + static_cast<UINT64>(Slot) * m_DescriptorSize;
}

void CD3D12DescriptorAllocator::Free(D3D12_CPU_DESCRIPTOR_HANDLE CPUDescriptorHandle)
{
    // The GPU must be done with the descriptor, since its slot can be handed out again right away.
    m_FreeSlots.push_back(GetDescriptorIndex(CPUDescriptorHandle));
}

uint32 CD3D12DescriptorAllocator::GetDescriptorIndex(D3D12_CPU_DESCRIPTOR_HANDLE CPUDescriptorHandle) const
{
    return static_cast<uint32>((CPUDescriptorHandle.ptr - m_CPUStart.ptr) / m_DescriptorSize);
}
