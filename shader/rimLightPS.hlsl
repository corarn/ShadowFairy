#include "rimLight.hlsl"

Texture2D g_Texture : register(t0);
SamplerState g_SamplerState : register(s0);

static const float  RIM_POWER = 10.0;                   // 何乗するか。大きいほどふちの帯が細くなる
static const float3 RIM_COLOR = float3(4.0, 4.0, 4.0);  // ふちに足す色（白）

float4 main(in RIM_PS_IN In) : SV_Target
{
    float4 outDiffuse;

    if (Material.TextureEnable)
    {
        outDiffuse = g_Texture.Sample(g_SamplerState, In.TexCoord);
        outDiffuse *= In.Diffuse;
    }
    else
    {
        outDiffuse = In.Diffuse;
    }

    // リムライト：11-3 のとおり、cosTheta には N と V の内積を入れる
    float3 N = normalize(In.ViewNormal);        // 間をつないだ法線は長さが1からずれるので、もう一度1にする
    float3 V = normalize(-In.ViewPosition);     // カメラは原点にいるので、点からカメラへの向きは位置の反対
    float cosTheta = saturate(dot(N, V));       // 正面＝1、ふち＝0。マイナスは0にする
    outDiffuse.rgb += pow(1.0 - cosTheta, RIM_POWER) * RIM_COLOR;  // 正面は0、ふちほど白を多く足す
    return outDiffuse;
}
