#include "AmethystPCH.h"
#include "D3D12IndexBuffer.h"
#include "D3D12ResourceUtils.h"

CD3D12IndexBuffer::CD3D12IndexBuffer(CD3D12Context& Context, const FIndexBufferDescription& Description)
    : m_Context(Context)
{
    m_SizeInBytes = Description.SizeInBytes;

    // Index buffers always live in GPU-only memory and get their data through a staging buffer.
    // The buffer is created in the state it rests in between uploads.
    FD3D12BufferAllocationInfo BufferAllocationInfo = {};
    BufferAllocationInfo.SizeInBytes = Description.SizeInBytes;
    BufferAllocationInfo.HeapType = D3D12_HEAP_TYPE_DEFAULT;
    BufferAllocationInfo.DebugName = Description.DebugName;

    m_AllocatedBuffer = m_Context.GetMemoryAllocator().AllocateBuffer(BufferAllocationInfo);
    verifyEnginef(m_AllocatedBuffer.Resource, "Failed to create an index buffer of {} bytes!", Description.SizeInBytes)

    if (Description.InitialData)
        SetData(Description.InitialData, Description.SizeInBytes);
}

CD3D12IndexBuffer::~CD3D12IndexBuffer()
{
    m_Context.GetMemoryAllocator().DestroyBuffer(m_AllocatedBuffer);
}

void CD3D12IndexBuffer::SetData(const void* Data, uint64 SizeInBytes)
{
    verifyEnginef(SizeInBytes <= m_SizeInBytes, "Attempted to write {} bytes into an index buffer only {} bytes large!", SizeInBytes, m_SizeInBytes)

    const bool bDidBufferUploadSucceed = CD3D12ResourceUtils::UploadBufferDataViaStaging(m_Context.GetDevice(), m_Context.GetMemoryAllocator(), m_AllocatedBuffer,
        Data, SizeInBytes, D3D12_BARRIER_ACCESS_INDEX_BUFFER);

    verifyEnginef(bDidBufferUploadSucceed, "Failed to upload {} bytes into an index buffer!", SizeInBytes)
}

D3D12_INDEX_BUFFER_VIEW CD3D12IndexBuffer::GetView() const
{
    return
    {
        .BufferLocation = m_AllocatedBuffer.Resource->GetGPUVirtualAddress(),
        .SizeInBytes = static_cast<uint32>(m_SizeInBytes),
        .Format = DXGI_FORMAT_R32_UINT
    };
}
