//----------------------------------------------------------------------------
//! @file  floatingLightsVS.hlsl
//! @brief 画面に浮かぶ光の粒を描くパスの頂点ステージで、頂点バッファを使わずに粒ごとの四角形をつくる
//----------------------------------------------------------------------------
#include "common.hlsl"

//--------------------------------------------------------------
//! 光の粒1つぶんの情報
//! @detail C++ 側の FloatingLights::InstanceData（FloatingLights.h）と同じ並び（32 バイト）にしてください。
//--------------------------------------------------------------
struct LightInstance
{
    float2 center;     //!< 粒の中心。画面のピクセルの座標
    float  size;       //!< 四角形の1辺（ピクセル）
    float  padding;    //!< 16 バイトにそろえるための空き
    float4 color;      //!< 色と濃さ
};

//============================================================================
//! @name 構造化バッファー
//============================================================================
//!@{

//! [t0]: 全部の粒の情報。C++ 側から毎フレーム書き込まれ、instanceId 番目の要素を読み出す
StructuredBuffer<LightInstance> Lights : register(t0);

//!@}

//----------------------------------------------------------------------------
//! 頂点の番号で四角形の角を、インスタンスの番号で粒を決め、粒の四角形の頂点をつくる
//! @param  [in] vertexId   SV_VertexID。四角形の角の番号（0〜3）
//! @param  [in] instanceId SV_InstanceID。粒の番号（0 から、粒の数 - 1 まで）
//! @return クリップ空間の位置、粒の色と濃さ、四角形の UV を PS_IN に詰めた値
//! @detail 頂点バッファを使わないので、1回の描画で全部の粒を描けます。
//!         View と Projection は、common.hlsl の定数バッファーから読み出します。
//----------------------------------------------------------------------------
PS_IN main(uint vertexId : SV_VertexID, uint instanceId : SV_InstanceID)
{
    // 0=左上 1=右上 2=左下 3=右下（CSprite と同じ三角形ストリップ）
    float2 corner = float2(vertexId & 1, vertexId >> 1);

    LightInstance light = Lights[instanceId];
    float2 position = light.center + (corner - 0.5f) * light.size;    // 四角形の角の位置（ピクセル）

    // World には前に描いた物の行列が残っているので使わない
    // 2D の View は位置を変えないので、ピクセルの座標のまま Projection を掛ける
    PS_IN Out;
    Out.Position = mul(mul(float4(position, 0.0f, 1.0f), View), Projection);
    Out.Diffuse  = light.color;
    Out.TexCoord = corner;
    return Out;
}
