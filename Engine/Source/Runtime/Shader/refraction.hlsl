#include "common.hlsli"
#include "vs_default.hlsl"

float4 ps_main(PixelInputType input) : SV_TARGET
{
	float2 reflectTex;
	reflectTex.x = input.reflection.x / input.reflection.w / 2.0f + 0.5f;
	reflectTex.y = -input.reflection.y / input.reflection.w / 2.0f + 0.5f;

	float2 refractTex;
	refractTex.x = input.refraction.x / input.reflection.w / 2.0f + 0.5f;
	refractTex.y = -input.refraction.y / input.reflection.w / 2.0f + 0.5f;

    float4 normalMap = float4(0.f, 0.f, 0.f, 0.f);
	
    if (VIS_TEX_SLOT_ENABLE(input.instanceId, 0) == true)
    {
        normalMap = Sample(PSSampler, input.tex, VIS_TEX_SLOT(input.instanceId, 0));
    }
	
	float3 normal    = (normalMap.xyz * 2.0f) - 1.0f;

    reflectTex += normal.xy * INST_REFLECT_SCL(bufInstance, VIS_INSTANCE(input.instanceId));
    refractTex += normal.xy * INST_REFRACT_SCL(bufInstance, VIS_INSTANCE(input.instanceId));

	const float4 reflectColor = texRendered.Sample(PSSampler, reflectTex);
	const float4 refractColor = texRendered.Sample(PSSampler, refractTex);

	return lerp(reflectColor, refractColor, 0.6f);
}
