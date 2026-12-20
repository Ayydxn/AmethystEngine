#include "AmethystPCH.h"
#include "D3D12Shader.h"

namespace
{
    EShaderStage ConvertSlangStageToShaderStage(const SlangStage SlangShaderStage)
    {
        switch (SlangShaderStage)
        {
            case SLANG_STAGE_VERTEX: return EShaderStage::Vertex;
            case SLANG_STAGE_FRAGMENT: return EShaderStage::Fragment;
            case SLANG_STAGE_COMPUTE: return EShaderStage::Compute;

            default:
            {
                verifyEnginef(false, "Failed to convert Slang shader stage ({}) to a shader stage!", static_cast<int32>(SlangShaderStage))
                return EShaderStage::None;
            }
        }
    }
}

CD3D12Shader::CD3D12Shader(CShaderCompiler& ShaderCompiler, const std::string& Name, const std::string& Source)
{
    m_Name = Name;

    std::unordered_map<SlangStage, FCompiledShaderStage> CompiledShaderStages;
    ShaderCompiler.CompileShader(Name, Source, CompiledShaderStages, m_ReflectionData);

    StoreCompiledShaderStages(CompiledShaderStages);
}

CD3D12Shader::CD3D12Shader(CShaderCompiler& ShaderCompiler, const std::filesystem::path& Filepath, bool bForceRecompile)
{
    m_Name = Filepath.stem().string();

    std::unordered_map<SlangStage, FCompiledShaderStage> CompiledShaderStages;
    ShaderCompiler.CompileShaderFromFile(Filepath, CompiledShaderStages, m_ReflectionData, bForceRecompile);

    StoreCompiledShaderStages(CompiledShaderStages);
}

D3D12_SHADER_BYTECODE CD3D12Shader::GetBytecode(EShaderStage Stage) const
{
    for (const FShaderStageBytecode& StageBytecode : m_ShaderStageBytecodes)
    {
        // The compiler hands us 32-bit words, but D3D12 wants the length in bytes.
        if (StageBytecode.Stage == Stage)
            return { .pShaderBytecode = StageBytecode.Bytecode.data(), .BytecodeLength = StageBytecode.Bytecode.size() * sizeof(uint32) };
    }

    return {};
}

void CD3D12Shader::StoreCompiledShaderStages(std::unordered_map<SlangStage, FCompiledShaderStage>& CompiledShaderStages)
{
    // The compiler logs the Slang diagnostics and returns an empty result on failure, so catching it here is what turns a bad shader into a clear error.
    verifyEnginef(!CompiledShaderStages.empty(), "Failed to create D3D12 shader '{}'! Compilation produced no shader stages (check the log above for Slang errors).",
        m_Name)

    m_ShaderStageBytecodes.reserve(CompiledShaderStages.size());

    for (auto& [SlangShaderStage, CompiledShaderStage] : CompiledShaderStages)
    {
        FShaderStageBytecode ShaderStageBytecode;
        ShaderStageBytecode.Stage = ConvertSlangStageToShaderStage(SlangShaderStage);
        ShaderStageBytecode.EntryPointName = std::move(CompiledShaderStage.EntryPointName);
        ShaderStageBytecode.Bytecode = std::move(CompiledShaderStage.Bytecode);

        m_ShaderStages |= ShaderStageBytecode.Stage;
        m_ShaderStageBytecodes.push_back(std::move(ShaderStageBytecode));
    }
}
