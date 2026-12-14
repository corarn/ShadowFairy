//----------------------------------------------------------------------------
//! @file  worldParticlesVS.hlsl
//! @brief 広場の空中に浮かぶ粒を描くパスの頂点ステージで、粒ごとにカメラの正面を向いた四角形をつくる
//----------------------------------------------------------------------------
#include "common.hlsl"

//--------------------------------------------------------------
//! 粒1つぶんの情報
//! @detail C++ 側の WorldParticles::InstanceData（WorldParticles.h）と同じ並び（48 バイト）にしてください。
//--------------------------------------------------------------
struct ParticleInstance
{
    float3 center;      //!< 中心の位置。広場の座標（メートル）
    float  size;        //!< 四角形の1辺（メートル）
    float4 color;       //!< 色と濃さ
    float  rotation;    //!< 画面の中で回す角度（ラジアン）
    float  widthScale;  //!< 横幅の倍率
    float2 padding;     //!< 16 バイトにそろえるための空き
};

//============================================================================
//! @name 構造化バッファー
//============================================================================
//!@{

//! [t0]: 全部の粒の情報。C++ 側から毎フレーム書き込まれ、instanceId 番目の要素を読み出す
StructuredBuffer<ParticleInstance> Particles : register(t0);

//!@}

//----------------------------------------------------------------------------
//! 頂点の番号で四角形の角を、インスタンスの番号で粒を決め、カメラの正面を向いた四角形の頂点をつくる
//! @param  [in] vertexId   SV_VertexID。四角形の角の番号（0〜3）
//! @param  [in] instanceId SV_InstanceID。粒の番号（0 から、粒の数 - 1 まで）
//! @return クリップ空間の位置、粒の色と濃さ、四角形の UV を PS_IN に詰めた値
//! @detail World には、カメラの回転を打ち消す回転だけの行列（ビルボードの行列）が入っています。
//!         World・View・Projection は、common.hlsl の定数バッファーから読み出します。
//----------------------------------------------------------------------------
PS_IN main(uint vertexId : SV_VertexID, uint instanceId : SV_InstanceID)
{
    // 0=左上 1=右上 2=左下 3=右下（FloatingLights と同じ三角形ストリップ）
    float2 corner = float2(vertexId & 1, vertexId >> 1);

    ParticleInstance particle = Particles[instanceId];

    // 2D は下が +y、3D は上が +y なので y を逆にする（左上の角が画面でも左上に来る）
    float2 cornerOffset = float2(corner.x - 0.5f, 0.5f - corner.y) * particle.size;

    // ① 横幅を縮める → ② 回す（この順番だと、縮めた向きも一緒に回るので、斜めに裏返って見える）
    // 例：角 (-0.5, +0.5)、横幅 0.5、90° → ① (-0.25, +0.5) → ② (-0.5, -0.25)
    cornerOffset.x *= particle.widthScale;
    float sinRotation = sin(particle.rotation);
    float cosRotation = cos(particle.rotation);
    float2 rotatedOffset = float2(cornerOffset.x * cosRotation - cornerOffset.y * sinRotation,
                                  cornerOffset.x * sinRotation + cornerOffset.y * cosRotation);

    // ③ 角をカメラの正面に向けてから、粒の中心に足す（w=0 なので行列の移動は効かない）
    float3 worldPosition = particle.center + mul(float4(rotatedOffset, 0.0f, 0.0f), World).xyz;

    PS_IN Out;
    Out.Position = mul(mul(float4(worldPosition, 1.0f), View), Projection);
    Out.Diffuse  = particle.color;
    Out.TexCoord = corner;
    return Out;
}
