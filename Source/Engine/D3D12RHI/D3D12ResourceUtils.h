#pragma once

#include "D3D12Device.h"
#include "D3D12MemoryAllocator.h"

#include <span>

class CD3D12ResourceUtils
{
public:
    static void TransitionBuffer(ID3D12GraphicsCommandList7* CommandList, ID3D12Resource* Buffer, D3D12_BARRIER_SYNC SyncBefore, D3D12_BARRIER_SYNC SyncAfter,
        D3D12_BARRIER_ACCESS AccessBefore, D3D12_BARRIER_ACCESS AccessAfter);

    static void TransitionTextureLayout(ID3D12GraphicsCommandList7* CommandList, ID3D12Resource* Texture, D3D12_BARRIER_SYNC SyncBefore, D3D12_BARRIER_SYNC SyncAfter,
        D3D12_BARRIER_ACCESS AccessBefore, D3D12_BARRIER_ACCESS AccessAfter, D3D12_BARRIER_LAYOUT LayoutBefore, D3D12_BARRIER_LAYOUT LayoutAfter);

    // Copies Data into the start of a DEFAULT heap buffer by way of a temporary staging buffer, and blocks until the copy has finished.
    // RestingAccess is how the buffer is read outside of uploads.
    // The buffer has to be in that access before and gets left in it afterward, which is what lets this work both for the first upload and for later ones.
    static bool UploadBufferDataViaStaging(CD3D12Device& Device, const CD3D12MemoryAllocator& MemoryAllocator, FAllocatedD3D12Buffer& DestinationBuffer,
        const void* Data, uint64 SizeInBytes, D3D12_BARRIER_ACCESS AfterBarrierAccess);

    static bool UploadTextureData(CD3D12Device& Device, const CD3D12MemoryAllocator& MemoryAllocator, const FAllocatedD3D12Texture& DestinationTexture,
        std::span<const uint8> Data);
};
