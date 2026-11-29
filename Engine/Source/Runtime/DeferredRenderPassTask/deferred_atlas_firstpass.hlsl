#include "common.hlsli"
#include "vs_default.hlsl"

// G-buffer pass for sprite atlases (AtlasAnimationTexture): same targets as deferred_default_firstpass,
// base color from the current atlas frame, transparent texels discarded.
struct DeferredOutput
{
    float4 A : SV_Target0;
    float4 B : SV_Target1;
    float4 C : SV_Target2;
    float4 D : SV_Target3;
};

DeferredOutput ps_main(PixelInputType input)
{
    const float4 baseColor = SampleAtlas(bufInstance, VIS_INSTANCE(input.instanceId), input.tex);
    clip(baseColor.a - 0.5f);

    DeferredOutput output;
    output.A = float4(normalize(input.normal), 1.f);
    output.B = baseColor;
    output.C = float4(0.f, 1.f, 1.f, INST_SPECULAR(bufInstance, VIS_INSTANCE(input.instanceId)));
    output.D = input.worldPosition;
    return output;
}
