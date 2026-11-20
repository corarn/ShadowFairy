#include "common.hlsl"

// ステージの頂点の色はリニア（Blender の色のまま）。画面は sRGB として表示するので、ガンマ補正で明るさを合わせる
static const float GAMMA = 2.2;

float4 main(in PS_IN In) : SV_Target
{
	float4 outDiffuse = saturate(In.Diffuse);
	outDiffuse.xyz = pow(outDiffuse.xyz, 1.0 / GAMMA);

	return outDiffuse;
}
