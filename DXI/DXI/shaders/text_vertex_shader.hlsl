struct VS_INPUT
{
    float4 Pos : POSITION;
    float4 UV: UV;
    float4 Color: COLOR;
};

struct VS_OUTPUT
{
    float4 Pos: SV_POSITION;
    float4 Color: COLOR;
    float2 UV: UV;
};

VS_OUTPUT VSMain(VS_INPUT Input, uint VertexID : SV_VertexID)
{
    VS_OUTPUT Output;

    // vert id 0 = 0000, UV = (0, 0)
    // vert id 1 = 0001, UV = (1, 0)
    // vert id 2 = 0010, UV = (0, 1)
    // vert id 3 = 0011, UV = (1, 1)
    float2 UV = float2(VertexID & 1, (VertexID >> 1) & 1);

    Output.Pos = float4(Input.Pos.x + (Input.Pos.z * UV.x), Input.Pos.y - (Input.Pos.w * UV.y), 0, 1);
    Output.Color = Input.Color;

    Output.UV = float2(Input.UV.x + (Input.UV.z * UV.x), Input.UV.y + (Input.UV.w * UV.y));

    return Output;
}