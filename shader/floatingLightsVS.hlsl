#include "common.hlsl"

// 光の粒1つぶん。C++ の FloatingLights::InstanceData と同じ並び・同じ大きさ(32バイト)にする
struct LightInstance
{
    float2 center;      // 画面のピクセル
    float  size;        // 一辺のピクセル
    float  padding;     // 16バイトにそろえるための空き
    float4 color;       // 色と濃さ
};

// 全部の粒の情報。C++ が毎フレーム書き込む
StructuredBuffer<LightInstance> Lights : register(t0);

// 頂点バッファは使わない。頂点の番号(0〜3)から四角形の角を作り、
// インスタンスの番号から、どの粒かを決める。これで1回の命令で全部の粒を描ける
PS_IN main(uint vertexId : SV_VertexID, uint instanceId : SV_InstanceID)
{
    // 0=左上 1=右上 2=左下 3=右下。CSprite と同じ並び（三角形ストリップ）
    float2 corner = float2(vertexId & 1, vertexId >> 1);

    LightInstance light = Lights[instanceId];
    float2 position = light.center + (corner - 0.5f) * light.size;

    // World は使わない。直前に描いた絵の World が残っているため。
    // 2D のときの View は何もしない行列なので、画面のピクセルのまま Projection に渡してよい
    PS_IN Out;
    Out.Position = mul(mul(float4(position, 0.0f, 1.0f), View), Projection);
    Out.Diffuse  = light.color;
    Out.TexCoord = corner;
    return Out;
}
