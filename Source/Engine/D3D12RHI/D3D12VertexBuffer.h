#pragma once

#include "D3D12Context.h"
#include "RHICore/VertexBuffer.h"

class CD3D12VertexBuffer final : public IVertexBuffer
{
public:
    CD3D12VertexBuffer(CD3D12Context& Context, const FVertexBufferDescription& Description);
    ~CD3D12VertexBuffer() override;

    void SetData(const void* Data, uint64 SizeInBytes, uint64 OffsetInBytes = 0) override;

    ID3D12Resource* GetResource() const { return m_AllocatedBuffer.Resource; }
    D3D12_VERTEX_BUFFER_VIEW GetView() const;
private:
    CD3D12Context& m_Context;

    FAllocatedD3D12Buffer m_AllocatedBuffer;
};
