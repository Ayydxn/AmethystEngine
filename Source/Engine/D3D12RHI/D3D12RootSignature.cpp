#include "AmethystPCH.h"
#include "D3D12RootSignature.h"
#include "D3D12Utils.h"

bool CD3D12RootSignature::Initialize(ID3D12Device* Device)
{
    D3D12_ROOT_PARAMETER1 RootParameters[RootParameterCount] = {};

    // The global constant buffer (b0), passed as a GPU virtual address.
    RootParameters[GlobalConstantBufferParameterIndex].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
    RootParameters[GlobalConstantBufferParameterIndex].Descriptor.ShaderRegister = GlobalConstantBufferRegister;
    RootParameters[GlobalConstantBufferParameterIndex].Descriptor.RegisterSpace = 0;
    RootParameters[GlobalConstantBufferParameterIndex].Descriptor.Flags = D3D12_ROOT_DESCRIPTOR_FLAG_NONE;
    RootParameters[GlobalConstantBufferParameterIndex].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

    // The root constants (b1), written straight into the command list.
    RootParameters[RootConstantsParameterIndex].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
    RootParameters[RootConstantsParameterIndex].Constants.ShaderRegister = RootConstantsRegister;
    RootParameters[RootConstantsParameterIndex].Constants.RegisterSpace = 0;
    RootParameters[RootConstantsParameterIndex].Constants.Num32BitValues = RootConstantDWordCount;
    RootParameters[RootConstantsParameterIndex].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

    D3D12_STATIC_SAMPLER_DESC StaticSamplerDescriptions[2] = {};
    for (D3D12_STATIC_SAMPLER_DESC& StaticSamplerDescription : StaticSamplerDescriptions)
    {
        StaticSamplerDescription.AddressU = StaticSamplerDescription.AddressV = StaticSamplerDescription.AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
        StaticSamplerDescription.ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;
        StaticSamplerDescription.MaxAnisotropy = 1;
        StaticSamplerDescription.MaxLOD = D3D12_FLOAT32_MAX;
        StaticSamplerDescription.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    }

    StaticSamplerDescriptions[0].Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
    StaticSamplerDescriptions[0].ShaderRegister = LinearSamplerRegister;
    StaticSamplerDescriptions[1].Filter = D3D12_FILTER_MIN_MAG_MIP_POINT;
    StaticSamplerDescriptions[1].ShaderRegister = NearestSamplerRegister;

    D3D12_VERSIONED_ROOT_SIGNATURE_DESC RootSignatureDescription;
    RootSignatureDescription.Version = D3D_ROOT_SIGNATURE_VERSION_1_1;
    RootSignatureDescription.Desc_1_1.NumParameters = RootParameterCount;
    RootSignatureDescription.Desc_1_1.pParameters = RootParameters;
    RootSignatureDescription.Desc_1_1.NumStaticSamplers = 2;
    RootSignatureDescription.Desc_1_1.pStaticSamplers = StaticSamplerDescriptions;

    // The two *_HEAP_DIRECTLY_INDEXED flags are what let shaders index the descriptor heaps directly with ResourceDescriptorHeap[] / SamplerDescriptorHeap[].
    RootSignatureDescription.Desc_1_1.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT | D3D12_ROOT_SIGNATURE_FLAG_CBV_SRV_UAV_HEAP_DIRECTLY_INDEXED
        | D3D12_ROOT_SIGNATURE_FLAG_SAMPLER_HEAP_DIRECTLY_INDEXED;

    Microsoft::WRL::ComPtr<ID3DBlob> SerializedRootSignature;
    Microsoft::WRL::ComPtr<ID3DBlob> SerializationErrors;

    const HRESULT SerializationResult = D3D12SerializeVersionedRootSignature(&RootSignatureDescription, &SerializedRootSignature, &SerializationErrors);
    if (FAILED(SerializationResult))
    {
        ENGINE_LOG_ERROR_TAG("D3D12RHI", "Failed to serialize the root signature! {} ({})", CD3D12Utils::ConvertHResultToString(SerializationResult),
            SerializationErrors ? static_cast<const char*>(SerializationErrors->GetBufferPointer()) : "No further details were provided.");

        return false;
    }

    const LPVOID BufferPointer = SerializedRootSignature->GetBufferPointer();
    const SIZE_T BufferSize = SerializedRootSignature->GetBufferSize();

    if (!D3D12_CHECK(Device->CreateRootSignature(0, BufferPointer, BufferSize, IID_PPV_ARGS(&m_RootSignature))))
        return false;

    m_RootSignature->SetName(L"Global Root Signature");

    return true;
}

void CD3D12RootSignature::Destroy()
{
    m_RootSignature.Reset();
}
