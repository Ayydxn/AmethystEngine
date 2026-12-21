#include "AmethystPCH.h"
#include "D3D12CommandBuffer.h"

CD3D12CommandBuffer::CD3D12CommandBuffer(const CD3D12CommandContext& CommandContext)
    : m_GraphicsCommandList(CommandContext.GetCommandList()) {}
