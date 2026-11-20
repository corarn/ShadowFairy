#include "common.hlsl"

// 自分で光る部分（灯り・水晶・窓）。光を受けないので、頂点の色をそのまま出す
PS_IN main(in VS_IN In)
{
    PS_IN Out;

	matrix wvp;
	wvp = mul(World, View);
	wvp = mul(wvp, Projection);

	Out.Position = mul(In.Position, wvp);
	Out.TexCoord = In.TexCoord;
	Out.Diffuse  = In.Diffuse;

    return Out;
}
