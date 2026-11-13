#include "rimLight.hlsl"

Texture2D g_Texture : register(t0);
SamplerState g_SamplerState : register(s0);

static const float3 RIM_F0    = float3(0.04, 0.04, 0.04);  // 正面の反射率。授業の水やプラスチックの値
static const float3 RIM_COLOR = float3(2.0, 2.0, 2.0);     // ふちに足す色（白）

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
    outDiffuse.rgb += FresnelSchlick(RIM_F0, cosTheta) * RIM_COLOR;  // ふちほど白を多く足す
    return outDiffuse;
}
