struct CompositeConstants
{
    uint SceneTextureIndex;
};

[[vk::push_constant]]
ConstantBuffer<CompositeConstants> u_Constants : register(b1);

float3 LinearToSrgb(float3 Color)
{
    return select(Color <= 0.0031308, Color * 12.92, 1.055 * pow(Color, 1.0 / 2.4) - 0.055);
}

[shader("vertex")]
float4 VertexMain(uint VertexID : SV_VertexID) : SV_Position
{
    const float2 UV = float2((VertexID << 1) & 2, VertexID & 2);
    return float4(UV * float2(2.0, -2.0) + float2(-1.0, 1.0), 0.0, 1.0);
}

[shader("fragment")]
float4 FragmentMain(float4 Position : SV_Position) : SV_Target
{
    Texture2D<float4> SceneTexture = ResourceDescriptorHeap[u_Constants.SceneTextureIndex];

    return float4(LinearToSrgb(SceneTexture.Load(int3((int2) Position.xy, 0)).rgb), 1.0);
}
