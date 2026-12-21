struct VertexInput
{
    float3 Position : ATTRIBUTE0;
    float3 Color    : ATTRIBUTE1;
};

struct VertexOutput
{
    float4 Position : SV_Position;
    float3 Color    : COLOR;
};

[shader("vertex")]
VertexOutput VertexMain(VertexInput Input)
{
    VertexOutput Output;
    Output.Position = float4(Input.Position, 1.0);
    Output.Color = Input.Color;
    return Output;
}

[shader("fragment")]
float4 FragmentMain(VertexOutput Input) : SV_Target
{
    return float4(Input.Color, 1.0);
}
