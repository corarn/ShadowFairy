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

    // 【ステップ3a】ディフューズだけを PBR で計算する（スペキュラーは 3b で足す）
    const float  PI            = 3.14159265359f;
    const float3 DIELECTRIC_F0 = float3(0.04f, 0.04f, 0.04f);  // 非金属が真上からの光を跳ね返す割合（4%）

    // 材質（3c で決める。今は確かめ用に白・非金属）
    float3 albedo   = float3(1.0f, 1.0f, 1.0f);
    float  metallic = 0.0f;

    float3 N = normalize(In.ViewNormal);   // 間をつないだ法線は長さが1からずれるので、もう一度1にする
    float3 L = normalize(In.ViewToLight);
    float dotNL = saturate(dot(N, L));     // ライトを向いた面ほど 1、背を向けた面は 0

    float3 F0             = lerp(DIELECTRIC_F0, albedo, metallic);                // 金属ほど albedo の色で跳ね返す
    float3 diffuseFresnel = F0 + (1.0f - F0) * pow(1.0f - dotNL, 5.0f);           // 表面で跳ね返る割合（Schlick の近似式）
    float3 diffuseRatio   = (1.0f - diffuseFresnel) * (1.0f - metallic);          // 中へ入り、金属に吸われずに残る割合
    float3 diffuseOutput  = diffuseRatio * (albedo / PI);                         // 正規化 Lambert

    float3 finalColor = diffuseOutput * dotNL;
    return float4(finalColor, 1.0f);
}
