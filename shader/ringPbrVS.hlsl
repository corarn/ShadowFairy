// リング（RingWeapon）を PBR で描く頂点シェーダー
#include "ringPbr.hlsl"

RING_PBR_PS_IN main(in VS_IN In)
{
    RING_PBR_PS_IN Out;

	matrix wvp;
	wvp = mul(World, View);
	wvp = mul(wvp, Projection);

    // 法線変換行列を計算（拡縮成分を取り除く）
    float3x3 normalMatrix = Inverse3x3(float3x3(World._11, World._12, World._13,
                                                World._21, World._22, World._23,
                                                World._31, World._32, World._33));
    // 転置
    normalMatrix = transpose(normalMatrix);

    // 法線ベクトルの方向をワールド座標系に変換
	float3 worldNormal, normal;
	normal = In.Normal.xyz;

	worldNormal = mul(normal, normalMatrix);
	worldNormal = normalize(worldNormal);

	float d = -dot(Light.Direction.xyz, worldNormal.xyz);
	d = saturate(d);

	Out.Diffuse.xyz  = In.Diffuse.xyz * Material.Diffuse.xyz * d * Light.Diffuse.xyz;
	Out.Diffuse.xyz += In.Diffuse.xyz * Material.Ambient.xyz * Light.Ambient.xyz;
	Out.Diffuse.xyz += Material.Emission.xyz;
    Out.Diffuse.a    = In.Diffuse.a * Material.Diffuse.a;

	Out.Position = mul(In.Position, wvp);
	Out.TexCoord = In.TexCoord;

    // PBR に使う N・V・L のもとを、カメラから見た座標にしてピクセルシェーダーへ渡す
    float4 worldPosition = mul(In.Position, World);                    // モデルの点を世界の位置へ
    Out.ViewPosition     = mul(worldPosition, View).xyz;               // 世界の位置を、カメラから見た位置へ
    Out.ViewNormal       = mul(worldNormal, (float3x3)View);           // 法線も、カメラから見た向きへ（View は回転だけなので 3x3 で足りる）
    Out.ViewToLight      = mul(-Light.Direction.xyz, (float3x3)View);  // Light.Direction は「光が進む向き」。L はその逆なのでマイナスを付ける

    return Out;
}
