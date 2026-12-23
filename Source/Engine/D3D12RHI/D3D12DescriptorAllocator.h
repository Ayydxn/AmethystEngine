#pragma once

#include "Core/CoreTypes.h"

#include <d3d12.h>

#include <vector>

// Hands out single slots from provided a shader-visible CBV/SRV/UAV (or sampler) heap. It doesn't take ownership of the heap.
class CD3D12DescriptorAllocator
{
public:
    void Initialize(ID3D12Device* Device, ID3D12DescriptorHeap* DescriptorHeap);

    void Allocate(D3D12_CPU_DESCRIPTOR_HANDLE* OutCPUDescriptorHandle, D3D12_GPU_DESCRIPTOR_HANDLE* OutGPUDescriptorHandle);
    void Free(D3D12_CPU_DESCRIPTOR_HANDLE CPUDescriptorHandle);

    uint32 GetDescriptorIndex(D3D12_CPU_DESCRIPTOR_HANDLE CPUDescriptorHandle) const;
private:
    std::vector<uint32> m_FreeSlots;

    D3D12_CPU_DESCRIPTOR_HANDLE m_CPUStart = {};
    D3D12_GPU_DESCRIPTOR_HANDLE m_GPUStart = {};

    uint32 m_DescriptorSize = 0;
};
