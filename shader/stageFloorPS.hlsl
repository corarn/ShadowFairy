#include "common.hlsl"

Texture2D    g_Texture      : register(t0);
SamplerState g_SamplerState : register(s0);

static const float GAMMA = 2.2;  // stagePS と同じ

float4 main(in PS_IN In) : SV_Target
{
    // 大理石の画像は見たままの色（sRGB）で作ったので、光を掛ける前にリニアに直す（stagePS の頂点の色はもともとリニア）
    float3 marbleColor = pow(saturate(g_Texture.Sample(g_SamplerState, In.TexCoord).rgb), GAMMA);  // saturate は pow の警告よけ（画像は 0〜1 なので値は変わらない）
    float3 litColor    = saturate(marbleColor * In.Diffuse.rgb);

    return float4(pow(litColor, 1.0 / GAMMA), In.Diffuse.a);
}
