
//Copyright, Damian Andrysiak 2024, All Rights Reserved.

#include "Common.hlsl"

cbuffer PrimitiveConstantBuffer : register(b0)
{
    float4x4 LocalToWorld;  // Only with per-object translation
    float4x4 WorldToClip;   // Translation * View * Proj (Clip)
};

// cbuffer ConstantBufferPerCamera: register(b1)
// {
//     //
//     // float4x4 WorldToView;   // World * View
//     float4x4 ViewToClip;    // View * Clip

//     //
//     //float4x4 WorldToClip;   // World * View * Clip
// };

PSInput main(VSInput Input)
{
    PSInput Output;
    //if Input.Position is not surrounded by float4, then WorldToClip is truncated to float3x4...
    Output.Position             = mul(Input.Position, WorldToClip); 
#if USE_UV
    Output.UV            = Input.UV;
#else
    Output.Color                = Input.Color;
#endif
    //output.normal       = input.normal;
    // output.normal       = normalise(float4(input.normal, 1.f), LocalToWorld).xyz; 
    float3 WorldNormal         = mul(float4(Input.Normal, 1.f), LocalToWorld).xyz;
    //output.normal               = normalize(world_normal);
    Output.Normal               = WorldNormal;

    Output.WorldPosition = mul(Input.Position, LocalToWorld); 
    return Output;
}