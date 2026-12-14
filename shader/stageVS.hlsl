//----------------------------------------------------------------------------
//! @file  stageVS.hlsl
//! @brief 広場のモデルを描くパスの頂点ステージで、頂点の色に月の光の明るさを掛ける
//----------------------------------------------------------------------------
#include "common.hlsl"

#include "stageMoonLight.hlsl"

//----------------------------------------------------------------------------
//! 頂点の色に、月の光と夜空の明るさを掛ける
//! @param  [in] In 頂点バッファの1頂点ぶんのデータ（common.hlsl の VS_IN）
//! @return クリップ空間の位置、月の光を掛けた頂点の色と濃さ（リニア）、UV を PS_IN に詰めた値
//! @detail World・View・Projection は common.hlsl の定数バッファーから、月の光の向きと色は stageMoonLight.hlsl の定数から読み出します。
//----------------------------------------------------------------------------
PS_IN main(in VS_IN In)
{
    PS_IN Out;

	matrix wvp;    // ワールド・ビュー・プロジェクションの3つをまとめた行列
	wvp = mul(World, View);
	wvp = mul(wvp, Projection);

    // 法線を変える行列は、World の 3x3 の逆行列を転置したもの
    // 拡大縮小が縦と横で違っても、法線が面に垂直なままになる
    float3x3 normalMatrix = Inverse3x3(float3x3(World._11, World._12, World._13,
                                                World._21, World._22, World._23,
                                                World._31, World._32, World._33));
    normalMatrix = transpose(normalMatrix);

	float3 worldNormal = normalize(mul(In.Normal.xyz, normalMatrix));
	float  moonLight   = saturate(dot(normalize(MOON_DIRECTION), worldNormal));    // 月の光が当たる強さ。0〜1

	// 色は頂点に入っているので、材質の色は使わない
	Out.Diffuse.xyz = In.Diffuse.xyz * (MOON_COLOR * moonLight + NIGHT_AMBIENT);
	Out.Diffuse.a   = In.Diffuse.a;

	Out.Position = mul(In.Position, wvp);
	Out.TexCoord = In.TexCoord;

    return Out;
}
