#include "common.hlsl"

Texture2D    g_Texture      : register(t0);
SamplerState g_SamplerState : register(s0);

// 光の点の画像に、粒ごとの色と濃さを掛ける
float4 main(in PS_IN In) : SV_Target
{
    return g_Texture.Sample(g_SamplerState, In.TexCoord) * In.Diffuse;
}
