#include "common.hlsl"

#include "stageMoonLight.hlsl"

PS_IN main(in VS_IN In)
{
    PS_IN Out;

	matrix wvp;
	wvp = mul(World, View);
	wvp = mul(wvp, Projection);

    // 法線変換行列を計算（拡縮成分を取り除く）
    float3x3 normalMatrix = Inverse3x3(float3x3(World._11, World._12, World._13,
                                                World._21, World._22, World._23,
                                                World._31, World._32, World._33));
    normalMatrix = transpose(normalMatrix);

	float3 worldNormal = normalize(mul(In.Normal.xyz, normalMatrix));
	float  moonLight   = saturate(dot(normalize(MOON_DIRECTION), worldNormal));

	// 色は頂点に入っているので、材質の色は使わない
	Out.Diffuse.xyz = In.Diffuse.xyz * (MOON_COLOR * moonLight + NIGHT_AMBIENT);
	Out.Diffuse.a   = In.Diffuse.a;

	Out.Position = mul(In.Position, wvp);
	Out.TexCoord = In.TexCoord;

    return Out;
}
