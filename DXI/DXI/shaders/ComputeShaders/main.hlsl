// Simple HLSL compute shader
// - 5 SRVs (StructuredBuffer) at t0 to t4
// - 1 UAV (RWStructuredBuffer) at u0
// - Constant buffer (b0) containing View, Projection and ViewProj matrices, also ScreenSize

cbuffer CameraCB : register(b0)
{
    float4x4    ViewMatrix;
    float4x4    ProjeMatrix;
    float4x4    ViewProjMatrix;
    float4      ScreenSize;
};

StructuredBuffer<float4>        SRV0 : register(t0); // color
StructuredBuffer<float4>        SRV1 : register(t1); // depth/stencil
StructuredBuffer<float4>        SRV2 : register(t2); // vertices
StructuredBuffer<float4>        SRV3 : register(t3); // color per vertex
StructuredBuffer<uint3>         SRV4 : register(t4); // indices per triangle
RWStructuredBuffer<float4>      UAV0 : register(u0);

// edge function: cross(b - a, c - a)
static float EdgeFunction(float2 A, float2 B, float2 C)
{
    return (B.x - A.x) * (C.y - A.y) - (B.y - A.y) * (C.x - A.x);
}

// Project world position -> screen XY and return clip.w and ndc.z
static void ProjectToScreen(float3 Pos, out float2 ScreenXY, out float NdcZ, out float ClipW)
{
    // Use matrix * vector (column-major) multiplication
    float4 Clip = mul(ViewProjMatrix, float4(Pos, 1.0f));
    ClipW = Clip.w;
    float InvW = 1.0f / ClipW;
    float3 Ndc = Clip.xyz * InvW;
    // Map NDC [-1,1] to pixel coordinates (pixel center at +0.5)
    ScreenXY.x = (Ndc.x * 0.5f + 0.5f) * (float)ScreenSize.x;
    // flip Y if your render target origin requires it; this example assumes top-left origin
    ScreenXY.y = (1.0f - (Ndc.y * 0.5f + 0.5f)) * (float)ScreenSize.y;
    NdcZ = Ndc.z;
}

[numthreads(8, 8, 1)]
void CSMain(uint3 DispatchThreadID : SV_DispatchThreadID)
{
    uint Px = DispatchThreadID.x;
    uint Py = DispatchThreadID.y;

    if (Px >= ScreenSize.x || Py >= ScreenSize.y)
        return;

    // pixel center in screen space
    float2 P = float2(Px + 0.5f, Py + 0.5f);

    // best match
    float BestDepth = 1e9; // large value (far)
    float4 OutColor = float4(0, 0, 0, 1);

    // Iterate all triangles (brute-force)
    uint TriCount = 2;
    //SRV4.GetDimensions(triCount);
    for (uint Ti = 0; Ti < TriCount; ++Ti)
    {
        uint3 Idx = SRV4[Ti];

        float3 V0 = SRV2[Idx.x].xyz;
        float3 V1 = SRV2[Idx.y].xyz;
        float3 V2 = SRV2[Idx.z].xyz;

        float2 S0, S1, S2;
        float Nz0, Nz1, Nz2;
        float W0Clip, W1Clip, W2Clip;

        ProjectToScreen(V0, S0, Nz0, W0Clip);
        ProjectToScreen(V1, S1, Nz1, W1Clip);
        ProjectToScreen(V2, S2, Nz2, W2Clip);


        // bounding box test
        float MinX = min(min(S0.x, S1.x), S2.x);
        float MaxX = max(max(S0.x, S1.x), S2.x);
        float MinY = min(min(S0.y, S1.y), S2.y);
        float MaxY = max(max(S0.y, S1.y), S2.y);

        if (P.x < MinX || P.x > MaxX || P.y < MinY || P.y > MaxY)
            continue;

        // barycentric / edge functions (2D)
        float Area = EdgeFunction(S0, S1, S2);
        if (abs(Area) < 1e-6f) continue;

        float W0 = EdgeFunction(S1, S2, P) / Area;
        float W1 = EdgeFunction(S2, S0, P) / Area;
        float W2 = EdgeFunction(S0, S1, P) / Area;

        // inside test (use >=0 or >0 depending on fill rule)
        if (W0 >= 0.0f && W1 >= 0.0f && W2 >= 0.0f)
        {
            // perspective-correct interpolation:
            float Iw0 = 1.0f / W0Clip;
            float Iw1 = 1.0f / W1Clip;
            float Iw2 = 1.0f / W2Clip;

            // denominator (sum of barycentric*1/w)
            float Denom = W0 * Iw0 + W1 * Iw1 + W2 * Iw2;

            // interpolate NDC.z (z/w) using (sum w_i * (z_i / w_i)) / denom
            float NdcZInterp = (W0 * (Nz0)*Iw0 + W1 * (Nz1)*Iw1 + W2 * (Nz2)*Iw2) / Denom;

            // Use NdcZInterp (or convert to view-space depth if needed)
            // Here we treat a smaller value as closer if your NDC mapping is such; adjust comparison accordingly
            if (NdcZInterp < BestDepth)
            {
                BestDepth = NdcZInterp;

                // interpolate color with perspective correction:
                float4 C0 = SRV3[Idx.x];
                float4 C1 = SRV3[Idx.y];
                float4 C2 = SRV3[Idx.z];

                float4 ColorNumer = W0 * (C0 * Iw0) + W1 * (C1 * Iw1) + W2 * (C2 * Iw2);
                float4 FinalColor = ColorNumer / Denom;
                OutColor = FinalColor;
            }
        }
    }

    // Write final color to output buffer (flattened 2D -> 1D index)
    uint OutIndex = Py * (uint)ScreenSize.x + Px;
    UAV0[OutIndex] = OutColor;// +SRV0[outIndex] / 1000.0;
}