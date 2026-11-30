#include "common.hlsl"
#include "stageMoonLight.hlsl"

// 大理石の画像1枚を何メートル四方に敷くか（画像の中に板が 2×2 枚あるので、板1枚は 1m 四方）
static const float TILE_SIZE = 2.0;

// stageVS と同じ月の光で照らす。違いは、画像の位置（UV）を広場の座標から作るところだけ
PS_IN main(in VS_IN In)
{
    PS_IN Out;

    float4 worldPosition = mul(In.Position, World);
    Out.Position = mul(mul(worldPosition, View), Projection);

    // 法線変換行列を計算（拡縮成分を取り除く）
    float3x3 normalMatrix = Inverse3x3(float3x3(World._11, World._12, World._13,
                                                World._21, World._22, World._23,
                                                World._31, World._32, World._33));
    normalMatrix = transpose(normalMatrix);

    float3 worldNormal = normalize(mul(In.Normal.xyz, normalMatrix));
    float  moonLight   = saturate(dot(normalize(MOON_DIRECTION), worldNormal));

    // 頂点の色は、石畳の画像に掛ける明るさ（PlayScene の FLOOR_COLOR）
    Out.Diffuse.xyz = In.Diffuse.xyz * (MOON_COLOR * moonLight + NIGHT_AMBIENT);
    Out.Diffuse.a   = In.Diffuse.a;

    // 先生の円柱には UV が無いので、広場の座標（x と z）から作る。床のどこでも石の大きさがそろう
    Out.TexCoord = worldPosition.xz / TILE_SIZE;

    return Out;
}
