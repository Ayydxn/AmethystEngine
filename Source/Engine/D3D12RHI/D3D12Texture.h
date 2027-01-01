#pragma once

#include "D3D12Context.h"
#include "RHICore/Texture.h"

class CD3D12Texture final : public ITexture
{
public:
    CD3D12Texture(CD3D12Context& D3D12Context, const FTextureDescription& Description, std::span<const uint8> InitialData);
    ~CD3D12Texture() override;

    void SetData(std::span<const uint8> Data) override;

    ID3D12Resource* GetHandle() const { return m_AllocatedTexture.Resource; }
    D3D12_CPU_DESCRIPTOR_HANDLE GetRenderTargetView() const { return m_RenderTargetViewHeap->GetCPUDescriptorHandleForHeapStart(); }
    uint32 GetDescriptorIndex() const override { return m_DescriptorIndex; }

    bool IsValid() const { return bIsValid; }
private:
    // Only valid for textures which are created as render targets.
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_RenderTargetViewHeap;

    CD3D12Context& m_Context;

    FAllocatedD3D12Texture m_AllocatedTexture;
    D3D12_CPU_DESCRIPTOR_HANDLE m_ShaderResourceView = {};

    uint32 m_DescriptorIndex = 0;
    bool bIsValid = false;
    bool bIsRenderTarget = false;
};
