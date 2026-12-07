Texture2D T1 : register(t0);
SamplerState S1 : register(s0);

struct VS_OUTPUT
{
    float4 Pos: SV_POSITION;
    float4 Color: COLOR;
    float2 UV: UV;
};

float4 PSMain(VS_OUTPUT Input) : SV_TARGET
{
    return float4(Input.Color.rgb, Input.Color.a * T1.Sample(S1, Input.UV).a);
}