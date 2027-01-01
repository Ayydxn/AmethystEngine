#include "AmethystPCH.h"
#include "D3D12Texture.h"
#include "D3D12ResourceUtils.h"
#include "D3D12Utils.h"

namespace
{
    DXGI_FORMAT GetDXGIFormat(const ETextureFormat Format)
    {
        switch (Format)
        {
            case ETextureFormat::None:  break;
            case ETextureFormat::RGBA8: return DXGI_FORMAT_R8G8B8A8_UNORM;
            case ETextureFormat::BC7:   return DXGI_FORMAT_BC7_UNORM;
            case ETextureFormat::RGBA16Float: return DXGI_FORMAT_R16G16B16A16_FLOAT;
        }

        return DXGI_FORMAT_UNKNOWN;
    }
}

CD3D12Texture::CD3D12Texture(CD3D12Context& D3D12Context, const FTextureDescription& Description, std::span<const uint8> InitialData)
    : m_Context(D3D12Context)
{
    m_Width = Description.Width;
    m_Height = Description.Height;
    m_ContentWidth = Description.ContentWidth;
    m_ContentHeight = Description.ContentHeight;
    m_Format = Description.Format;
    m_Filter = Description.Filter;
    bIsRenderTarget = Description.bIsRenderTarget;

    const DXGI_FORMAT Format = GetDXGIFormat(m_Format);

    const bool bIsBadBlockSize = m_Format == ETextureFormat::BC7 && (m_Width % 4 != 0 || m_Height % 4 != 0);
    const bool bIsBadSize = m_Width == 0 || m_Height == 0 || m_Width > D3D12_REQ_TEXTURE2D_U_OR_V_DIMENSION || m_Height > D3D12_REQ_TEXTURE2D_U_OR_V_DIMENSION;
    const bool bIsBadRenderTarget = bIsRenderTarget && (m_Format == ETextureFormat::BC7 || !InitialData.empty());

    if (Format == DXGI_FORMAT_UNKNOWN || bIsBadSize || bIsBadBlockSize || bIsBadRenderTarget)
    {
        ENGINE_LOG_ERROR_TAG("D3D12RHI", "Can't create texture '{}' with an unsupported format or size ({}x{})!", Description.DebugName, m_Width, m_Height);
        return;
    }

    FD3D12TextureAllocationInfo D3D12TextureAllocationInfo;
    D3D12TextureAllocationInfo.Width = m_Width;
    D3D12TextureAllocationInfo.Height = m_Height;
    D3D12TextureAllocationInfo.Format = Format;
    D3D12TextureAllocationInfo.bIsRenderTarget = bIsRenderTarget;
    D3D12TextureAllocationInfo.DebugName = Description.DebugName;

    memcpy(D3D12TextureAllocationInfo.ClearColor, &Description.ClearColor.x, sizeof(D3D12TextureAllocationInfo.ClearColor));

    m_AllocatedTexture = m_Context.GetMemoryAllocator().AllocateTexture(D3D12TextureAllocationInfo);
    if (!m_AllocatedTexture.Resource)
        return;

    if (bIsRenderTarget)
    {
        D3D12_DESCRIPTOR_HEAP_DESC DescriptorHeapDescription = {};
        DescriptorHeapDescription.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
        DescriptorHeapDescription.NumDescriptors = 1;

        ID3D12Device10* Device = m_Context.GetDevice().GetHandle();

        if (!D3D12_CHECK(Device->CreateDescriptorHeap(&DescriptorHeapDescription, IID_PPV_ARGS(&m_RenderTargetViewHeap))))
            return;

        Device->CreateRenderTargetView(m_AllocatedTexture.Resource, nullptr, GetRenderTargetView());
    }
    else
    {
        // A fresh allocation holds whatever was in that memory before, so always upload something.
        std::vector<uint8> Zeros;
        if (InitialData.empty())
            Zeros.resize(GetTextureDataSize(m_Format, m_Width, m_Height));

        if (!CD3D12ResourceUtils::UploadTextureData(m_Context.GetDevice(), m_Context.GetMemoryAllocator(), m_AllocatedTexture, InitialData.empty() ?
            std::span<const uint8>(Zeros) : InitialData))
        {
            return;
        }
    }

    CD3D12DescriptorAllocator& DescriptorAllocator = m_Context.GetDescriptorAllocator();

    D3D12_GPU_DESCRIPTOR_HANDLE UnusedGPUHandle = {};
    DescriptorAllocator.Allocate(&m_ShaderResourceView, &UnusedGPUHandle);

    if (m_ShaderResourceView.ptr == 0)
        return;

    m_DescriptorIndex = DescriptorAllocator.GetDescriptorIndex(m_ShaderResourceView);

    D3D12_SHADER_RESOURCE_VIEW_DESC ViewDescription = {};
    ViewDescription.Format = Format;
    ViewDescription.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    ViewDescription.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    ViewDescription.Texture2D.MipLevels = 1;

    m_Context.GetDevice().GetHandle()->CreateShaderResourceView(m_AllocatedTexture.Resource, &ViewDescription, m_ShaderResourceView);

    bIsValid = true;

    ENGINE_LOG_DEBUG_TAG("D3D12RHI", "Created texture '{}' ({}x{}, {}) at descriptor index {}", Description.DebugName, m_Width, m_Height, GetTextureFormatString(m_Format),
        m_DescriptorIndex);
}

CD3D12Texture::~CD3D12Texture()
{
    if (!m_AllocatedTexture.Resource)
        return;

    m_Context.WaitIdle();

    if (m_ShaderResourceView.ptr != 0)
        m_Context.GetDescriptorAllocator().Free(m_ShaderResourceView);

    m_Context.GetMemoryAllocator().DestroyTexture(m_AllocatedTexture);
}

void CD3D12Texture::SetData(std::span<const uint8> Data)
{
    verifyEnginef(!bIsRenderTarget, "SetData() isn't supported on textures which are render targets!")

    if (!CD3D12ResourceUtils::UploadTextureData(m_Context.GetDevice(), m_Context.GetMemoryAllocator(), m_AllocatedTexture, Data))
        ENGINE_LOG_ERROR_TAG("D3D12RHI", "Failed to upload texture data!");
}
