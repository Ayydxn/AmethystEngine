#pragma once

// Acts as a thin-wrapper over a graphics API's command buffer-adjacent object (like VkCommandBuffer in Vulkan or ID3D12GraphicsCommandList in DirectX 12)
// Command recording is handled within that graphics API's implementation of IDynamicRHI.
// Game code should never need to create one of these manually so, unlike other RHICore interfaces, this one doesn't get a free-form creation function.
class ICommandBuffer
{
public:
    virtual ~ICommandBuffer() = default;

    ICommandBuffer(const ICommandBuffer&) = delete;
    ICommandBuffer& operator=(const ICommandBuffer&) = delete;
protected:
    ICommandBuffer() = default;
};
