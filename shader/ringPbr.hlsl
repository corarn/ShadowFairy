//----------------------------------------------------------------------------
//! @file  ringPbr.hlsl
//! @brief リングを PBR で描くパスの、頂点ステージとピクセルステージで共通の宣言
//----------------------------------------------------------------------------
#include "common.hlsl"

//--------------------------------------------------------------
//! 頂点ステージからピクセルステージへ渡す、リングの PBR 用の頂点データ
//! @detail common.hlsl の PS_IN に、ピクセルごとに PBR を計算するための3つを足したものです。
//!         ringPbrVS.hlsl の頂点ステージで生成された頂点データが、ラスタライザで補間されて ringPbrPS.hlsl で読み出されます。
//--------------------------------------------------------------
struct RING_PBR_PS_IN
{
    float4 Position     : SV_POSITION;  //!< クリップ空間の位置
    float4 Diffuse      : COLOR0;       //!< 頂点ごとに計算した光の色と濃さ
    float2 TexCoord     : TEXCOORD0;    //!< テクスチャの UV
    float3 ViewNormal   : TEXCOORD1;    //!< カメラから見た座標での法線 N

    //! カメラから見た座標での位置。カメラは原点にいるので、-ViewPosition がカメラへの向き V になる
    float3 ViewPosition : TEXCOORD2;

    float3 ViewToLight  : TEXCOORD3;    //!< ライトへの向き L（カメラから見た座標）
};
