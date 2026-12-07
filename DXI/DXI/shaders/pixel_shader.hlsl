
// Copyright, Damian Andrysiak 2023, All Rights Reserved.

#include "Common.hlsl"
#include "Lighting.hlsl"

// TODO | Rethink those ifdefs...
#if USE_UV
Texture2D T0    : register(t0);
SamplerState S1 : register(s0);
#endif

cbuffer ConstantBufferPerCamera : register(b1)
{
    float4 ViewPosition;     // World space position of the camera, Camera::GetPosition()
};

float4 main(PSInput Input) : SV_TARGET
{
#if USE_UV
    // Forward path. The shadow atlas is not bound here, and ShadeSurface needs it, so this
    // path is no longer wired up. The deferred LightPass is what runs.
    float3 Albedo       = T0.Sample(S1, Input.UV).xyz;
    return float4(Albedo, 1.0);
#else
    return Input.Color;
#endif
}
