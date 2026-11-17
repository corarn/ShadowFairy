// リング（RingWeapon）を PBR で描くピクセルシェーダー
#include "ringPbr.hlsl"

Texture2D g_Texture : register(t0);
SamplerState g_SamplerState : register(s0);

float4 main(in RING_PBR_PS_IN In) : SV_Target
{
    float4 outDiffuse;

    if (Material.TextureEnable)
    {
        outDiffuse  = g_Texture.Sample(g_SamplerState, In.TexCoord);
        outDiffuse *= In.Diffuse;
    }
    else
    {
        outDiffuse = In.Diffuse;
    }

    // 【ステップ2の確かめ用。ステップ3で本物の式に置き換える】光の当たり具合 dot(N, L) を白黒で出す
    float3 N = normalize(In.ViewNormal);   // 間をつないだ法線は長さが1からずれるので、もう一度1にする
    float3 L = normalize(In.ViewToLight);
    float dotNL = saturate(dot(N, L));     // ライトを向いた面ほど 1、背を向けた面は 0
    return float4(dotNL, dotNL, dotNL, 1.0);
}
