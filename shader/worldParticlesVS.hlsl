#include "common.hlsl"

// 粒1つぶん（C++ の WorldParticles::InstanceData と同じ並び・48バイト）
struct ParticleInstance
{
    float3 center;      // 広場の座標（メートル）
    float  size;        // 四角の一辺（メートル）
    float4 color;       // 色と濃さ
    float  rotation;    // 画面の中で回す角度（ラジアン）
    float  widthScale;  // 横幅の倍率
    float2 padding;     // 16バイトにそろえるための空き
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
