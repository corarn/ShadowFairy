#include "common.hlsl"

// どのピクセルも白で塗る（光や模様は使わない）
float4 main(in PS_IN In) : SV_Target
{
    return float4(1.0f, 1.0f, 1.0f, 1.0f);  // 赤・緑・青・不透明度、全部 1＝真っ白
}
