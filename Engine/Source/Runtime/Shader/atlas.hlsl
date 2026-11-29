#include "common.hlsli"
#include "vs_default.hlsl"

float4 ps_main(in PixelInputType input) : SV_TARGET
{
    const float4 color = SampleAtlas(bufInstance, VIS_INSTANCE(input.instanceId), input.tex);
    clip(color.a - 0.5f); // sprite sheets: transparent texels are holes, not black
    return color;
}
