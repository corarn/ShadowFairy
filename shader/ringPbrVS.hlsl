//----------------------------------------------------------------------------
//! @file  ringPbrVS.hlsl
//! @brief リング（RingWeapon）を PBR で描くパスの頂点ステージで、PBR に使う法線・位置・ライトへの向きをつくる
//----------------------------------------------------------------------------
#include "ringPbr.hlsl"

//----------------------------------------------------------------------------
//! 頂点ごとの光の色を計算し、PBR に使う法線・位置・ライトへの向きをカメラから見た座標にする
//! @param  [in] In 頂点バッファの1頂点ぶんのデータ（common.hlsl の VS_IN）
//! @return クリップ空間の位置、光の色と濃さ、UV、カメラから見た座標での法線・位置・ライトへの向きを RING_PBR_PS_IN に詰めた値
//! @detail World・View・Projection・Light・Material は、common.hlsl の定数バッファーから読み出します。
//----------------------------------------------------------------------------
RING_PBR_PS_IN main(in VS_IN In)
{
    RING_PBR_PS_IN Out;

	matrix wvp;    // ワールド・ビュー・プロジェクションの3つをまとめた行列
	wvp = mul(World, View);
	wvp = mul(wvp, Projection);

    // 法線を変える行列は、World の 3x3 の逆行列を転置したもの
    // 拡大縮小が縦と横で違っても、法線が面に垂直なままになる
    float3x3 normalMatrix = Inverse3x3(float3x3(World._11, World._12, World._13,
                                                World._21, World._22, World._23,
                                                World._31, World._32, World._33));
    normalMatrix = transpose(normalMatrix);

    // 平行光源の明るさ。法線をワールド座標の向きにしてから、光の向きとの内積を計算する
	float3 worldNormal, normal;
	normal = In.Normal.xyz;

	worldNormal = mul(normal, normalMatrix);
	worldNormal = normalize(worldNormal);

	float d = -dot(Light.Direction.xyz, worldNormal.xyz);    // 面に真正面から光が当たると 1。裏から当たるとマイナス
	d = saturate(d);

	Out.Diffuse.xyz  = In.Diffuse.xyz * Material.Diffuse.xyz * d * Light.Diffuse.xyz;
	Out.Diffuse.xyz += In.Diffuse.xyz * Material.Ambient.xyz * Light.Ambient.xyz;
	Out.Diffuse.xyz += Material.Emission.xyz;
    Out.Diffuse.a    = In.Diffuse.a * Material.Diffuse.a;

	Out.Position = mul(In.Position, wvp);
	Out.TexCoord = In.TexCoord;

    // ピクセルステージで PBR を計算するため、N・V・L のもとをカメラから見た座標にする
    float4 worldPosition = mul(In.Position, World);                      // モデルの頂点をワールド座標へ
    Out.ViewPosition     = mul(worldPosition, View).xyz;                 // ワールド座標を、カメラから見た座標へ
    Out.ViewNormal       = mul(worldNormal, (float3x3)View);             // 法線も、カメラから見た向きへ（View は回転だけなので 3x3 で足りる）
    Out.ViewToLight      = mul(-Light.Direction.xyz, (float3x3)View);    // Light.Direction は「光が進む向き」。L はその逆なのでマイナスを付ける

    return Out;
}
