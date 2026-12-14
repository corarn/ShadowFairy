//----------------------------------------------------------------------------
//! @file  ringPbrPS.hlsl
//! @brief リング（RingWeapon）を PBR で描くパスのピクセルステージで、リングの色を PBR で計算する
//----------------------------------------------------------------------------
#include "ringPbr.hlsl"

//============================================================================
//! @name テクスチャリソース
//============================================================================
//!@{

//! [t0]: リングの画像。Material.TextureEnable が真のとき、UV で Sample して読み出す（補間とミップの選び方は [s0] の設定どおり）
Texture2D g_Texture : register(t0);

//!@}
//============================================================================
//! @name サンプラー
//============================================================================
//!@{

//! [s0]: 異方性フィルタ、ラップ（UV が 0〜1 の外では画像をくり返す）
SamplerState g_SamplerState : register(s0);

//!@}

//----------------------------------------------------------------------------
//! N・V・L と材質の3つの数字から、光の色を PBR で計算する
//! @param  [in] N         法線
//! @param  [in] V         カメラへの向き
//! @param  [in] L         ライトへの向き
//! @param  [in] albedo    物の色（リニア）
//! @param  [in] metallic  金属らしさ（0 = 非金属、1 = 金属）
//! @param  [in] roughness 表面の粗さ（0 = つるつる、1 = ざらざら）
//! @return 光の強さを 1 としたときの、跳ね返った光の色（リニアの値で、ガンマ補正はしていない）
//! @detail ゲームグラフィックス 11/9 のスライド 37 にある CalculatePBR と同じ計算です。
//!         N・V・L は同じ座標で表した向きで、長さは 1 でなくてかまいません。
//!         スペキュラーは正規化 Blinn-Phong、ディフューズは正規化 Lambert で、どちらにもフレネルを掛けます。
//----------------------------------------------------------------------------
float3 CalculatePBR(float3 N, float3 V, float3 L, float3 albedo, float metallic, float roughness)
{
    const float  PI            = 3.14159265359f;
    const float3 DIELECTRIC_F0 = float3(0.04f, 0.04f, 0.04f);    // 非金属が真上からの光を跳ね返す割合（4%）

    N = normalize(N);    // ラスタライザで補間された向きは長さが 1 からずれるので、もう一度 1 にする
    V = normalize(V);
    L = normalize(L);
    float3 H = normalize(L + V);    // L と V のちょうど真ん中の向き（ハーフベクトル）

    float dotNL = saturate(dot(N, L));    // 面に光が当たる強さ。0〜1
    float dotNH = saturate(dot(N, H));    // 1 に近いほど、ハイライトの真ん中
    float dotLH = saturate(dot(L, H));    // 跳ね返る割合（フレネル）を出すのに使う

    float3 F0 = lerp(DIELECTRIC_F0, albedo, metallic);    // 金属ほど albedo の色で跳ね返す

    // スペキュラー（正規化 Blinn-Phong）
    float  roughness2            = roughness * roughness;
    float  roughness4            = roughness2 * roughness2;                                            // pow より掛け算2回のほうが速い
    float  shininess             = max(2.0f / (roughness4 + 0.0001f) - 2.0f, 0.0f);                    // 0.0001f は、ラフネス 0 のときに 0 で割るのを防ぐ
    float  specularNormalization = (shininess + 8.0f) / (8.0f * PI);                                   // ハイライトが細いほど高くして、光の総量をそろえる
    float3 specularFresnel       = F0 + (1.0f - F0) * pow(1.0f - dotLH, 5.0f);                         // 跳ね返る割合（L と H の角度で決まる）
    float3 specularOutput        = specularFresnel * pow(dotNH, shininess) * specularNormalization;    // 表面で跳ね返った光

    // ディフューズ（正規化 Lambert）
    float3 diffuseFresnel = F0 + (1.0f - F0) * pow(1.0f - dotNL, 5.0f);     // 跳ね返る割合（N と L の角度で決まる）
    float3 diffuseRatio   = (1.0f - diffuseFresnel) * (1.0f - metallic);    // 中へ入り、金属に吸われずに残る割合
    float3 diffuseOutput  = diffuseRatio * (albedo / PI);                   // 中で散らばってから出てきた光

    return (diffuseOutput + specularOutput) * dotNL;
}

//----------------------------------------------------------------------------
//! リングの色を PBR で計算する
//! @param  [in] In 頂点ステージで生成され、ラスタライザで補間された頂点データ
//! @return 不透明なリングの色（リニアの値で、ガンマ補正はしていない）
//! @detail 今は確かめ用に、材質を白・非金属・ラフネス 0.3 に固定しています。
//!         画像と頂点の色（outDiffuse）は計算しますが、戻り値には使っていません。
//----------------------------------------------------------------------------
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

    // TODO: 確かめ用の材質なので、リングに合う値に決める
    float3 albedo    = float3(1.0f, 1.0f, 1.0f);    // 下地の色。白
    float  metallic  = 0.0f;                        // 0 で金属でない、1 で金属
    float  roughness = 0.3f;                        // 0 でつるつる、1 でざらざら

    float3 V          = -In.ViewPosition;    // カメラから見た座標ではカメラが原点なので、位置の反対がカメラへの向き
    float3 finalColor = CalculatePBR(In.ViewNormal, V, In.ViewToLight, albedo, metallic, roughness);
    return float4(finalColor, 1.0f);
}
