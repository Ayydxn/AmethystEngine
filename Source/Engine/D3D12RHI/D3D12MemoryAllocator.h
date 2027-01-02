#pragma once

#include <d3d12.h>
#include <D3D12MemAlloc.h>

struct FAllocatedD3D12Buffer
{
    D3D12MA::Allocation* Allocation = nullptr;

    // We don't own this.
    // It's owned by the allocation, and it gets released along with it, so this is only valid for as long as the allocation is.
    ID3D12Resource* Resource = nullptr;

    // Only set for buffers allocated with bIsMappedPersistently. This is valid for buffer's whole lifetime.
    void* MappedData = nullptr;

    D3D12_BARRIER_SYNC BarrierSync = D3D12_BARRIER_SYNC_ALL;
    D3D12_BARRIER_ACCESS BarrierAccess = D3D12_BARRIER_ACCESS_COMMON;
};

struct FAllocatedD3D12Texture
{
    D3D12MA::Allocation* Allocation = nullptr;

    // Same thing as FAllocatedD3D12Buffer. We don't actually own this, and it gets destroyed with the allocation when we destroy that.
    ID3D12Resource* Resource = nullptr;
};

struct FD3D12BufferAllocationInfo
{
    uint64 SizeInBytes = 0;
    D3D12_HEAP_TYPE HeapType = D3D12_HEAP_TYPE_DEFAULT;
    D3D12_RESOURCE_FLAGS ResourceFlags = D3D12_RESOURCE_FLAG_NONE;

    // Maps the buffer right after creating it and keeps it mapped until it's destroyed. This only applies for UPLOAD and READBACK heaps only.
    // D3D12 is fine with a resource staying mapped for its entire life, so there's no need to map and unmap around every write like we would need to in something like Vulkan.
    bool bIsMappedPersistently = false;

    std::string_view DebugName;
};

struct FD3D12TextureAllocationInfo
{
    uint32 Width = 0;
    uint32 Height = 0;
    DXGI_FORMAT Format = DXGI_FORMAT_UNKNOWN;
    float ClearColor[4] = {};
    bool bIsRenderTarget = false;

    std::string_view DebugName;
};

class CD3D12MemoryAllocator
{
public:
    bool Initialize(ID3D12Device* Device, IDXGIAdapter* Adapter);
    void Shutdown();

    FAllocatedD3D12Buffer AllocateBuffer(const FD3D12BufferAllocationInfo& BufferAllocationInfo) const;
    void DestroyBuffer(FAllocatedD3D12Buffer& AllocatedBuffer) const;

    FAllocatedD3D12Texture AllocateTexture(const FD3D12TextureAllocationInfo& TextureAllocationInfo) const;
    void DestroyTexture(FAllocatedD3D12Texture& AllocatedTexture) const;

    D3D12MA::Statistics GetLocalStatistics() const;
private:
    D3D12MA::Allocator* m_Allocator = nullptr;
};
