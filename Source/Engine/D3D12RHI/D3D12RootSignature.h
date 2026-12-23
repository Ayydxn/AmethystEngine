#pragma once

#include <d3d12.h>
#include <wrl/client.h>

// Represents the one, global root signature that every graphics pipeline ever created under the DirectX 12 backend uses.
//
// Resources aren't described per shader. Rather, textures and samplers are retrieved bindless straight from the descriptor heaps.
// So, the only things that live in the root signature are a global constant buffer and a small block of root constants.
class CD3D12RootSignature
{
public:
    CD3D12RootSignature() = default;

    CD3D12RootSignature(const CD3D12RootSignature&) = delete;
    CD3D12RootSignature& operator=(const CD3D12RootSignature&) = delete;

    bool Initialize(ID3D12Device* Device);
    void Destroy();

    ID3D12RootSignature* GetHandle() const { return m_RootSignature.Get(); }
public:
    // The root parameter indices, which is what SetGraphicsRootConstantBufferView / SetGraphicsRoot32BitConstants take.
    static constexpr uint32 GlobalConstantBufferParameterIndex = 0;
    static constexpr uint32 RootConstantsParameterIndex = 1;
    static constexpr uint32 RootParameterCount = 2;

    // The shader registers behind those parameters (all in space 0).
    static constexpr uint32 GlobalConstantBufferRegister = 0;
    static constexpr uint32 RootConstantsRegister = 1;

    // Static samplers, both clamping. They don't count towards the root signature's size.
    static constexpr uint32 LinearSamplerRegister = 0;  // s0
    static constexpr uint32 NearestSamplerRegister = 1; // s1

    // The size of the root constants block in 32-bit values. This is the D3D12 counterpart of Vulkan's push constants.
    static constexpr uint32 RootConstantDWordCount = 16;
private:
    // A root signature can hold at most 64 DWORDs. A root CBV costs 2 (a 64-bit GPU address) and root constants cost 1 per 32-bit value.
    static constexpr uint32 RootSignatureCostInDWords = 2 + RootConstantDWordCount;
    static_assert(RootSignatureCostInDWords <= 64, "The root signature is over D3D12's 64 DWORD limit!");
private:
    Microsoft::WRL::ComPtr<ID3D12RootSignature> m_RootSignature;
};
