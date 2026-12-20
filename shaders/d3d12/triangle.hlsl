struct VSOutPut
{
    float4 Position : SV_Position;
    float4 Color : COLOR;
};

VSOutPut VSMain(uint VertexID : SV_VertexID)
{
    static const float2 Position[3] =
    {
        float2(0.0, 0.5),
        float2(0.5, -0.5),
        float2(-0.5, -0.5)
    };

    static const float3 Colors[3] =
    {
        float3(1.0, 0.0, 0.0),
        float3(0.0, 1.0, 0.0),
        float3(0.0, 0.0, 1.0)
    };
    
    VSOutPut output;
    output.Position = float4(Position[VertexID], 0.0, 1.0);
    output.Color = float4(Colors[VertexID], 1.0);
    return output;
}

float4 PSMain(VSOutPut Input) : SV_Target
{
    return Input.Color;
}