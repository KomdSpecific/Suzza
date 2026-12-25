cbuffer ModelCB : register(b0)
{
    float4x4 m_model;
    float4 m_specularColor;
    float m_shininess;
    uint m_slotIndex;
};

cbuffer CameraCB : register(b1)
{
    float4 m_cameraWorldLocation;
    float4x4 m_view;
    float4x4 m_projection;
};

Texture2D m_texture : register(t0);
SamplerState m_sampler : register(s0);

struct VSInput
{
    float3 Location : POSITION;
    float3 Color : COLOR;
    float3 Normal : NORMAL;
    float2 UV : TEXCOORD;
};

struct VSOutput
{
    float4 Location : SV_Position;          // 面向屏幕的位置
    float3 Color : COLOR;
    float3 Normal : NORMAL;
    float2 UV : TEXCOORD0;
    float3 WorldLoc : TEXCOORD1;            // 顶点的实际世界空间
};

VSOutput VSMain(VSInput Input)
{
    VSOutput output;
    
    float4 WorldLoc = mul(m_model, float4(Input.Location, 1.0));
    output.WorldLoc = WorldLoc.xyz;
    output.Location = mul(m_projection, mul(m_view, WorldLoc));
    output.Color = Input.Color;
    output.Normal = normalize(mul((float3x3) m_model, Input.Normal));
    output.UV = Input.UV;
    
    return output;
}

float4 PSMain(VSOutput Input) : SV_Target
{
    float3 albedo = m_texture.Sample(m_sampler, Input.UV).rgb * Input.Color;
    return float4(albedo, 1.0);
}