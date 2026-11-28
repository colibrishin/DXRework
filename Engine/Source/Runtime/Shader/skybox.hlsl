#include "common.hlsli"
#include "vs_default.hlsl"

float4 ps_main(PixelInputType input) : SV_TARGET
{
    float4 color = float4(0.f, 0.f, 0.f, 0.f);
    if (VIS_TEX_SLOT_ENABLE(input.instanceId, 0) == true)
    {
        color = Sample(PSSampler, input.tex, VIS_TEX_SLOT(input.instanceId, 0));
    }
	
	return color;
}
