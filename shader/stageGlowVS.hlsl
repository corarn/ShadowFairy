//----------------------------------------------------------------------------
//! @file  stageGlowVS.hlsl
//! @brief 広場の自分で光る部分（灯り・水晶・窓）を描くパスの頂点ステージで、頂点の色をそのまま出す
//----------------------------------------------------------------------------
#include "common.hlsl"

//----------------------------------------------------------------------------
//! 光を受けない部分なので、頂点の色をそのまま出す
//! @param  [in] In 頂点バッファの1頂点ぶんのデータ（common.hlsl の VS_IN）
//! @return クリップ空間の位置、UV、頂点の色と濃さを PS_IN に詰めた値
//! @detail World・View・Projection は、common.hlsl の定数バッファーから読み出します。
//----------------------------------------------------------------------------
PS_IN main(in VS_IN In)
{
    PS_IN Out;

	matrix wvp;    // ワールド・ビュー・プロジェクションの3つをまとめた行列
	wvp = mul(World, View);
	wvp = mul(wvp, Projection);

	Out.Position = mul(In.Position, wvp);
	Out.TexCoord = In.TexCoord;
	Out.Diffuse  = In.Diffuse;

    return Out;
}
