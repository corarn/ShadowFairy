//----------------------------------------------------------------------------
//! @file  stageFloorVS.hlsl
//! @brief 広場の石畳を描くパスの頂点ステージで、月の光の明るさと、広場の座標から作った UV をつくる
//----------------------------------------------------------------------------
#include "common.hlsl"
#include "stageMoonLight.hlsl"

//============================================================================
//! @name 定数
//============================================================================
//!@{

//! 大理石の画像1枚を何メートル四方に敷くか。画像の中に板が 2×2 枚あるので、板1枚は 1m 四方になる
static const float TILE_SIZE = 2.0;

//!@}

//----------------------------------------------------------------------------
//! stageVS と同じ月の光で照らし、画像の位置（UV）を広場の座標から作る
//! @param  [in] In 頂点バッファの1頂点ぶんのデータ（common.hlsl の VS_IN）
//! @return クリップ空間の位置、月の光を掛けた頂点の色と濃さ（リニア）、UV を PS_IN に詰めた値
//! @detail World・View・Projection は common.hlsl の定数バッファーから、月の光の向きと色は stageMoonLight.hlsl の定数から読み出します。
//----------------------------------------------------------------------------
PS_IN main(in VS_IN In)
{
    PS_IN Out;

    float4 worldPosition = mul(In.Position, World);
    Out.Position = mul(mul(worldPosition, View), Projection);

    // 法線を変える行列は、World の 3x3 の逆行列を転置したもの
    // 拡大縮小が縦と横で違っても、法線が面に垂直なままになる
    float3x3 normalMatrix = Inverse3x3(float3x3(World._11, World._12, World._13,
                                                World._21, World._22, World._23,
                                                World._31, World._32, World._33));
    normalMatrix = transpose(normalMatrix);

    float3 worldNormal = normalize(mul(In.Normal.xyz, normalMatrix));
    float  moonLight   = saturate(dot(normalize(MOON_DIRECTION), worldNormal));    // 月の光が当たる強さ。0〜1

    // 頂点の色は、石畳の画像に掛ける明るさ（PlayScene の FLOOR_COLOR）
    Out.Diffuse.xyz = In.Diffuse.xyz * (MOON_COLOR * moonLight + NIGHT_AMBIENT);
    Out.Diffuse.a   = In.Diffuse.a;

    // 床に使っている円柱のモデルには UV がないので、広場の座標（x と z）から作る。床のどこでも石の大きさがそろう
    Out.TexCoord = worldPosition.xz / TILE_SIZE;

    return Out;
}
