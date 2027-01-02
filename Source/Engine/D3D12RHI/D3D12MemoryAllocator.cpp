#include "AmethystPCH.h"
#include "D3D12MemoryAllocator.h"
#include "D3D12Utils.h"

bool CD3D12MemoryAllocator::Initialize(ID3D12Device* Device, IDXGIAdapter* Adapter)
{
    D3D12MA::ALLOCATOR_DESC AllocatorDescription = {};
    AllocatorDescription.pDevice = Device;
    AllocatorDescription.pAdapter = Adapter;
    AllocatorDescription.pAllocationCallbacks = nullptr;
    AllocatorDescription.Flags = D3D12MA_RECOMMENDED_ALLOCATOR_FLAGS;

    return D3D12_CHECK(D3D12MA::CreateAllocator(&AllocatorDescription, &m_Allocator));
}

void CD3D12MemoryAllocator::Shutdown()
{
    if (m_Allocator)
    {
        m_Allocator->Release();
        m_Allocator = nullptr;
    }
}

FAllocatedD3D12Buffer CD3D12MemoryAllocator::AllocateBuffer(const FD3D12BufferAllocationInfo& BufferAllocationInfo) const
{
    verifyEnginef(m_Allocator, "Failed to allocate a buffer! The D3D12 memory allocator isn't initialized!")
    verifyEnginef(BufferAllocationInfo.SizeInBytes > 0, "Failed to allocate a buffer! Its size can't be zero!")
    verifyEnginef(!BufferAllocationInfo.bIsMappedPersistently || BufferAllocationInfo.HeapType != D3D12_HEAP_TYPE_DEFAULT,
        "Failed to allocate a buffer! DEFAULT heap buffers can't be mapped!")

    D3D12_RESOURCE_DESC BufferResourceDescription;
    BufferResourceDescription.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    BufferResourceDescription.Alignment = 0;
    BufferResourceDescription.Width = BufferAllocationInfo.SizeInBytes;
    BufferResourceDescription.Height = 1;
    BufferResourceDescription.DepthOrArraySize = 1;
    BufferResourceDescription.MipLevels = 1;
    BufferResourceDescription.Format = DXGI_FORMAT_UNKNOWN;
    BufferResourceDescription.SampleDesc.Count = 1;
    BufferResourceDescription.SampleDesc.Quality = 0;
    BufferResourceDescription.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    BufferResourceDescription.Flags = BufferAllocationInfo.ResourceFlags;

    D3D12MA::ALLOCATION_DESC BufferAllocationDescription = {};
    BufferAllocationDescription.HeapType = BufferAllocationInfo.HeapType;

    D3D12_RESOURCE_STATES InitialState = D3D12_RESOURCE_STATE_COMMON;
    if (BufferAllocationInfo.HeapType == D3D12_HEAP_TYPE_UPLOAD)
    {
        InitialState = D3D12_RESOURCE_STATE_GENERIC_READ;
    }
    else if (BufferAllocationInfo.HeapType == D3D12_HEAP_TYPE_READBACK)
    {
        InitialState = D3D12_RESOURCE_STATE_COPY_DEST;
    }

    FAllocatedD3D12Buffer AllocatedBuffer;

    if (!D3D12_CHECK(m_Allocator->CreateResource(&BufferAllocationDescription, &BufferResourceDescription, InitialState, nullptr,
        &AllocatedBuffer.Allocation, IID_NULL, nullptr)))
    {
        return {};
    }

    AllocatedBuffer.Resource = AllocatedBuffer.Allocation->GetResource();

    if (!BufferAllocationInfo.DebugName.empty())
    {
        AllocatedBuffer.Resource->SetPrivateData(WKPDID_D3DDebugObjectName, static_cast<UINT>(BufferAllocationInfo.DebugName.size()),
            BufferAllocationInfo.DebugName.data());
    }

    if (BufferAllocationInfo.bIsMappedPersistently)
    {
        // Nothing gets read back through an upload heap mapping, so say the CPU reads an empty range. Readback heaps are the opposite and are meant to be read.
        constexpr D3D12_RANGE EmptyReadRange = { .Begin = 0, .End = 0 };
        const D3D12_RANGE* ReadRange = BufferAllocationInfo.HeapType == D3D12_HEAP_TYPE_UPLOAD ? &EmptyReadRange : nullptr;

        if (!D3D12_CHECK(AllocatedBuffer.Resource->Map(0, ReadRange, &AllocatedBuffer.MappedData)))
        {
            DestroyBuffer(AllocatedBuffer);
            return {};
        }
    }

    return AllocatedBuffer;
}


void CD3D12MemoryAllocator::DestroyBuffer(FAllocatedD3D12Buffer& AllocatedBuffer) const
{
    if (AllocatedBuffer.MappedData && AllocatedBuffer.Resource)
        AllocatedBuffer.Resource->Unmap(0, nullptr);

    // Only need to release the allocation here.
    // D3D12MA's documentation states that doing this also releases the associated ID3D12Resource.
    if (AllocatedBuffer.Allocation)
        AllocatedBuffer.Allocation->Release();

    // Don't leave behind pointers that point into freed memory.
    AllocatedBuffer = {};
}

FAllocatedD3D12Texture CD3D12MemoryAllocator::AllocateTexture(const FD3D12TextureAllocationInfo& TextureAllocationInfo) const
{
    verifyEnginef(m_Allocator, "Failed to allocate a texture! The D3D12 memory allocator isn't initialized!")

    D3D12_RESOURCE_DESC1 TextureResourceDescription = {};
    TextureResourceDescription.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    TextureResourceDescription.Width = TextureAllocationInfo.Width;
    TextureResourceDescription.Height = TextureAllocationInfo.Height;
    TextureResourceDescription.DepthOrArraySize = 1;
    TextureResourceDescription.MipLevels = 1;
    TextureResourceDescription.Format = TextureAllocationInfo.Format;
    TextureResourceDescription.SampleDesc.Count = 1;
    TextureResourceDescription.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;

    if (TextureAllocationInfo.bIsRenderTarget)
        TextureResourceDescription.Flags |= D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;

    D3D12MA::ALLOCATION_DESC TextureAllocationDescription = {};
    TextureAllocationDescription.HeapType = D3D12_HEAP_TYPE_DEFAULT;

    D3D12_CLEAR_VALUE ClearValue = {};
    ClearValue.Format = TextureAllocationInfo.Format;

    memcpy(ClearValue.Color, TextureAllocationInfo.ClearColor, sizeof(ClearValue.Color));

    FAllocatedD3D12Texture AllocatedTexture;

    if (!D3D12_CHECK(m_Allocator->CreateResource3(&TextureAllocationDescription, &TextureResourceDescription, D3D12_BARRIER_LAYOUT_SHADER_RESOURCE,
        TextureAllocationInfo.bIsRenderTarget ? &ClearValue : nullptr, 0, nullptr, &AllocatedTexture.Allocation, IID_NULL, nullptr)))
    {
        return {};
    }

    AllocatedTexture.Resource = AllocatedTexture.Allocation->GetResource();

    if (!TextureAllocationInfo.DebugName.empty())
    {
        AllocatedTexture.Resource->SetPrivateData(WKPDID_D3DDebugObjectName, static_cast<UINT>(TextureAllocationInfo.DebugName.size()),
            TextureAllocationInfo.DebugName.data());
    }

    return AllocatedTexture;
}

void CD3D12MemoryAllocator::DestroyTexture(FAllocatedD3D12Texture& AllocatedTexture) const
{
    if (AllocatedTexture.Allocation)
        AllocatedTexture.Allocation->Release();

    AllocatedTexture = {};
}

D3D12MA::Statistics CD3D12MemoryAllocator::GetLocalStatistics() const
{
    D3D12MA::Budget LocalMemoryBudget = {};
    m_Allocator->GetBudget(&LocalMemoryBudget, nullptr);

    return LocalMemoryBudget.Stats;
}
