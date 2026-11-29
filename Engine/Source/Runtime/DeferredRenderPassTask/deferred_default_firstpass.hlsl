#include "common.hlsli"
#include "vs_default.hlsl"

struct DeferredOutput
{
    float4 A : SV_Target0;
    float4 B : SV_Target1;
    float4 C : SV_Target2;
    float4 D : SV_Target3;
};

DeferredOutput ps_main(PixelInputType input)
{
    DeferredOutput output;
    const float3 N = normalize(input.normal);
    float4 worldNormal = float4(N, 1.f);
    float4 baseColor = input.color;
    float specular = INST_SPECULAR(bufInstance, VIS_INSTANCE(input.instanceId));
    float metallic = 0.f;
    float roughness = 0.f;
    float ao = 1.f;
    
    if (INST_REPEAT_TEX(bufInstance, VIS_INSTANCE(input.instanceId)) == true)
    {
        const float2 scaleWiseTex = input.tex * input.scale.xy;
        const float2 repeatTex = frac(scaleWiseTex);
        input.tex = repeatTex;
    }
    
    if (VIS_TEX_SLOT_ENABLE(input.instanceId, 0) == true)
    {
        const float3 localNormal = BiasX2(Sample(PSSampler, input.tex, VIS_TEX_SLOT(input.instanceId, 0)).rgb);
        worldNormal = float4(PeturbNormal(localNormal, input.worldPosition.xyz, N, input.tex), 1.f);
    }
    
    if (VIS_TEX_SLOT_ENABLE(input.instanceId, 1) == true)
    {
        baseColor = Sample(PSSampler, input.tex, VIS_TEX_SLOT(input.instanceId, 1));
    }
    if (VIS_TEX_SLOT_ENABLE(input.instanceId, 2) == true)
    {
        float4 mra = Sample(PSSampler, input.tex, VIS_TEX_SLOT(input.instanceId, 2));
        metallic = mra.r;
        roughness = mra.g;
        ao = mra.b;
    }

    output.A = float4(normalize(worldNormal.xyz), 1.f);
    output.B = baseColor;
    output.C = float4(metallic, roughness, ao, specular);
    output.D = input.worldPosition;
    return output;
}