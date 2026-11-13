// リムライトの頂点シェーダーとピクセルシェーダーが両方使うもの
#include "common.hlsl"

// common.hlsl の PS_IN に、ピクセルごとにフレネルを計算するための2つを足した入れ物
struct RIM_PS_IN
{
    float4 Position     : SV_POSITION;
    float4 Diffuse      : COLOR0;
    float2 TexCoord     : TEXCOORD0;
    float3 ViewNormal   : TEXCOORD1;  // カメラから見た座標での法線 N
    float3 ViewPosition : TEXCOORD2;  // カメラから見た座標での位置。カメラは原点にいるので、-ViewPosition がカメラへの向き V になる
};

// Schlick の近似によるフレネル反射率
// F0 は真正面の反射率、cosTheta は法線とカメラへの向きの内積
float3 FresnelSchlick(float3 F0, float cosTheta)
{
    return F0 + (1.0 - F0) * pow(1.0 - cosTheta, 5.0);
}
