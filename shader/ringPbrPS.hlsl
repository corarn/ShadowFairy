// リング（RingWeapon）を PBR で描くピクセルシェーダー
#include "ringPbr.hlsl"

Texture2D g_Texture : register(t0);
SamplerState g_SamplerState : register(s0);

// N・V・L と材質の3つの数字から、光の色を PBR で計算する（ゲームグラフィックス 11/9 スライド37 の CalculatePBR）
float3 CalculatePBR(float3 N, float3 V, float3 L, float3 albedo, float metallic, float roughness)
{
    const float  PI            = 3.14159265359f;
    const float3 DIELECTRIC_F0 = float3(0.04f, 0.04f, 0.04f);  // 非金属が真上からの光を跳ね返す割合（4%）

    N = normalize(N);              // 間をつないだ向きは長さが1からずれるので、もう一度1にする
    V = normalize(V);
    L = normalize(L);
    float3 H = normalize(L + V);   // L と V のちょうど真ん中の向き（ハーフベクトル）

    float dotNL = saturate(dot(N, L));
    float dotNH = saturate(dot(N, H));
    float dotLH = saturate(dot(L, H));

    float3 F0 = lerp(DIELECTRIC_F0, albedo, metallic);  // 金属ほど albedo の色で跳ね返す

    // スペキュラー（正規化 Blinn-Phong）
    float  roughness2            = roughness * roughness;
    float  roughness4            = roughness2 * roughness2;                              // pow より掛け算2回のほうが速い
    float  shininess             = max(2.0f / (roughness4 + 0.0001f) - 2.0f, 0.0f);     // 0.0001f はラフネス 0 のときの 0 割りよけ
    float  specularNormalization = (shininess + 8.0f) / (8.0f * PI);                    // ハイライトが細いほど高くして、光の総量をそろえる
    float3 specularFresnel       = F0 + (1.0f - F0) * pow(1.0f - dotLH, 5.0f);          // 跳ね返る割合（L と H の角度で決まる）
    float3 specularOutput        = specularFresnel * pow(dotNH, shininess) * specularNormalization;

    // ディフューズ（正規化 Lambert）
    float3 diffuseFresnel = F0 + (1.0f - F0) * pow(1.0f - dotNL, 5.0f);  // 跳ね返る割合（N と L の角度で決まる）
    float3 diffuseRatio   = (1.0f - diffuseFresnel) * (1.0f - metallic); // 中へ入り、金属に吸われずに残る割合
    float3 diffuseOutput  = diffuseRatio * (albedo / PI);

    return (diffuseOutput + specularOutput) * dotNL;
}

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

    // 材質（3c で決める。今は確かめ用に白・非金属・ラフネス 0.3）
    float3 albedo    = float3(1.0f, 1.0f, 1.0f);
    float  metallic  = 0.0f;
    float  roughness = 0.3f;

    float3 V          = -In.ViewPosition;  // カメラから見た座標ではカメラが原点なので、位置の反対がカメラへの向き
    float3 finalColor = CalculatePBR(In.ViewNormal, V, In.ViewToLight, albedo, metallic, roughness);
    return float4(finalColor, 1.0f);
}
