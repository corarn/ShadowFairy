#include "common.hlsl"

// 粒1つぶん（C++ の WorldParticles::InstanceData と同じ並び・32バイト）
struct ParticleInstance
{
    float3 center;  // 広場の座標（メートル）
    float  size;    // 四角の一辺（メートル）
    float4 color;   // 色と濃さ
};

// 全部の粒の情報（C++ が毎フレーム書き込む）
StructuredBuffer<ParticleInstance> Particles : register(t0);

// World には C++ がビルボードの行列（カメラの回転を打ち消す回転だけ）を入れている
PS_IN main(uint vertexId : SV_VertexID, uint instanceId : SV_InstanceID)
{
    // 0=左上 1=右上 2=左下 3=右下（FloatingLights と同じ三角形ストリップ）
    float2 corner = float2(vertexId & 1, vertexId >> 1);

    ParticleInstance particle = Particles[instanceId];

    // 2D は下が +y、3D は上が +y なので y を逆にする（左上の角が画面でも左上に来る）
    float3 cornerOffset = float3(corner.x - 0.5f, 0.5f - corner.y, 0.0f) * particle.size;

    // 角をカメラの正面に向けてから、粒の中心に足す（w=0 なので行列の移動は効かない）
    float3 worldPosition = particle.center + mul(float4(cornerOffset, 0.0f), World).xyz;

    PS_IN Out;
    Out.Position = mul(mul(float4(worldPosition, 1.0f), View), Projection);
    Out.Diffuse  = particle.color;
    Out.TexCoord = corner;
    return Out;
}
