struct GlobalUniforms
{
    // World -> clip. Set from a glm::mat4, which stores its columns one after another, so it's declared column_major here.
    // Slang's default matrix layout is row-major, without the keyword this would be read transposed.
    column_major float4x4 ViewProjectionMatrix;
    uint bShouldConvertToLinear;
};

struct VertexInput
{
    [vk::location(0)] float3 Position : ATTRIBUTE0;  // Already in world space, the CPU applied the quad's transform.
    [vk::location(1)] float4 Color : ATTRIBUTE1;
    [vk::location(2)] float2 TextureCoords : ATTRIBUTE2;
    [vk::location(3)] uint TextureData : ATTRIBUTE3; // Descriptor index + NearestSamplingBit
}

struct VertexOutput
{
    float4 Position : SV_Position;
    float4 Color : COLOR0;
    float2 TextureCoords : TEXCOORD0;
    nointerpolation uint TextureData : TEXCOORD1;
};

//  Must match NearestSamplingBit in Renderer2DTypes.h.
// TODO: (Ayydxn) Get rid of this. Preferably comes from the CPU-side instead of hardcoing in two different places.
static const uint NearestSamplingBit = 0x80000000u;

// Root constants on D3D12 (b1 in the engine's root signature), push constants on Vulkan.
[[vk::push_constant]]
ConstantBuffer<GlobalUniforms> u_GlobalUniforms : register(b1);

// FIXME: (Ayydxn) D3D12 only. Vulkan and Metal will need their own paths to do this same thing (or maybe figure out an graphics API agnostic way to do this?)
SamplerState u_LinearSampler : register(s0);
SamplerState u_NearestSampler : register(s1);

float3 SrgbToLinear(float3 Color)
{
    return select(Color <= 0.04045, Color / 12.92, pow((Color + 0.055) / 1.055, 2.4));
}

[shader("vertex")]
VertexOutput VertexMain(VertexInput Input)
{
    VertexOutput Output;
    Output.Position = mul(u_GlobalUniforms.ViewProjectionMatrix, float4(Input.Position, 1.0));
    Output.Color = Input.Color;
    Output.TextureCoords = Input.TextureCoords;
    Output.TextureData = Input.TextureData;

    return Output;
}

[shader("fragment")]
float4 FragmentMain(VertexOutput Input) : SV_Target
{
    const uint DescriptorIndex = Input.TextureData & ~NearestSamplingBit;
    Texture2D<float4> QuadTexture = ResourceDescriptorHeap[NonUniformResourceIndex(DescriptorIndex)];

    const float4 TextureColor = (Input.TextureData & NearestSamplingBit) != 0 ? QuadTexture.Sample(u_NearestSampler, Input.TextureCoords) :
        QuadTexture.Sample(u_LinearSampler, Input.TextureCoords);

    float4 Texel = TextureColor;
    float4 Color = Input.Color;

    if (u_GlobalUniforms.bShouldConvertToLinear != 0)
    {
        Texel.rgb = SrgbToLinear(Texel.rgb);
        Color.rgb = SrgbToLinear(Color.rgb);
    }

    return Texel * Color;
}
