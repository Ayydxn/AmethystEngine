#pragma once

#include "Renderer/Shaders/ShaderCompiler.h"
#include "RHICore/Shader.h"

#include <d3d12.h>

class CD3D12Shader final : public IShader
{
public:
    CD3D12Shader(CShaderCompiler& ShaderCompiler, const std::string& Name, const std::string& Source);
    CD3D12Shader(CShaderCompiler& ShaderCompiler, const std::filesystem::path& Filepath, bool bForceRecompile = false);

    bool HasShaderStage(const EShaderStage ShaderStage) const { return HasShaderStageFlag(m_ShaderStages, ShaderStage); }

    D3D12_SHADER_BYTECODE GetBytecode(EShaderStage Stage) const;
    const FShaderReflectionData& GetReflectionData() const { return m_ReflectionData; }
    EShaderStage GetShaderStages() const { return m_ShaderStages; }
private:
    void StoreCompiledShaderStages(std::unordered_map<SlangStage, FCompiledShaderStage>& CompiledShaderStages);
private:
    struct FShaderStageBytecode
    {
        EShaderStage Stage = EShaderStage::None;
        std::string EntryPointName;
        std::vector<uint32> Bytecode;
    };
private:
    std::vector<FShaderStageBytecode> m_ShaderStageBytecodes;
    FShaderReflectionData m_ReflectionData;

    EShaderStage m_ShaderStages = EShaderStage::None;
};
