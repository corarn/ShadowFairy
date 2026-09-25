#include "FloatingLights.h"
#include "system/renderer.h"
#include "system/dx11helper.h"
#include "system/RandomEngine.h"
#include <cassert>
#include <cmath>                    // sinf / cosf / sqrtf を使うため
#include <cstring>                  // memcpy を使うため

namespace
{
	constexpr const char* LIGHT_DOT_PATH = "assets/texture/effect/light_dot.png";

	constexpr const char* VERTEX_SHADER_PATH = "shader/floatingLightsVS.hlsl";
	constexpr const char* PIXEL_SHADER_PATH  = "shader/floatingLightsPS.hlsl";

	// 四角形1つは、三角形ストリップの頂点4つで描ける
	constexpr UINT QUAD_VERTEX_COUNT = 4;

	// 粒の色。背景に合わせて、薄紫・桃色・白の3色から選ぶ
	const Color LIGHT_COLORS[] =
	{
		Color(0.85f, 0.70f, 1.00f, 1.0f),
		Color(1.00f, 0.75f, 0.95f, 1.0f),
		Color(1.00f, 1.00f, 1.00f, 1.0f),
	};
	constexpr int LIGHT_COLOR_COUNT = sizeof(LIGHT_COLORS) / sizeof(LIGHT_COLORS[0]);

	// RandomEngine は double で返すので、float に直して使う
	float RandomRange(float min, float max)
	{
		return static_cast<float>(RandomEngine::tls().uniformReal(min, max));
	}
}

void FloatingLights::Init(const Settings& lightSettings)
{
	settings = lightSettings;
	lights.resize(settings.count);
	instances.resize(settings.count);

	const bool loaded = texture.Load(LIGHT_DOT_PATH);
	assert(loaded);

	CreateGpuResources();

	for (Light& light : lights)
	{
		Respawn(light);

		// 全部の粒が同じ瞬間に生まれると、そろって現れてそろって消えてしまう。
		// 最初だけ、年齢をばらばらにしておく
		light.ageSec = RandomRange(0.0f, light.lifeSec);
	}
}

void FloatingLights::Update(float deltaSeconds)
{
	for (Light& light : lights)
	{
		light.ageSec += deltaSeconds;
		light.y      -= light.riseSpeedPxPerSec * deltaSeconds;

		if (light.ageSec >= light.lifeSec)
		{
			Respawn(light);
		}
	}
}

void FloatingLights::Draw(float opacity)
{
	if (lights.empty())
	{
		return;
	}

	// ---① 全部の粒の「描く情報」を並べる。ここまでは前と同じ計算---
	for (size_t index = 0; index < lights.size(); ++index)
	{
		const Light& light = lights[index];

		// 生まれてから消えるまでを 0〜1 にして、sin の山を1つだけ使う。
		// 0 と 1 で濃さ 0、真ん中で一番明るい＝ふわっと現れて、ふわっと消える
		const float lifeProgress = light.ageSec / light.lifeSec;
		const float alpha        = light.peakAlpha * sinf(PI * lifeProgress) * opacity;

		// 左右の揺れ。光る枠と同じ「中心 + 振れ幅 × sin」
		const float x = light.centerX + light.swayAmplitudePx * sinf((2.0f * PI / light.swayCycleSec) * light.ageSec);

		InstanceData& instance = instances[index];
		instance.centerX = x;
		instance.centerY = light.y;
		instance.sizePx  = light.sizePx;
		instance.padding = 0.0f;
		instance.color   = Color(light.color.x, light.color.y, light.color.z, alpha);
	}

	ID3D11DeviceContext* context = Renderer::GetDeviceContext();

	// ---② 並べた情報を、GPU のバッファへまとめて1回で送る---
	// WRITE_DISCARD は「前のフレームの中身は捨てていい」。GPU が前の中身を使い終わるのを待たずに書ける
	D3D11_MAPPED_SUBRESOURCE mapped{};
	if (FAILED(context->Map(instanceBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped)))
	{
		return;
	}
	std::memcpy(mapped.pData, instances.data(), sizeof(InstanceData) * instances.size());
	context->Unmap(instanceBuffer.Get(), 0);

	// ---③ 描く準備。頂点バッファは使わないので、頂点の形の決まり（入力レイアウト）も要らない---
	context->IASetInputLayout(nullptr);
	context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
	context->VSSetShader(vertexShader.Get(), nullptr, 0);
	context->GSSetShader(nullptr, nullptr, 0);
	context->PSSetShader(pixelShader.Get(), nullptr, 0);
	context->VSSetShaderResources(0, 1, instanceView.GetAddressOf());
	texture.SetGPU();

	// 加算合成にする。重なった所ほど明るくなり、光っているように見える
	Renderer::SetBlendState(BS_ADDITIVE);

	// ---④ 「四角形（頂点4つ）を、粒の数だけ描いて」を1回で頼む。前は粒の数だけ Draw を呼んでいた---
	context->DrawInstanced(QUAD_VERTEX_COUNT, static_cast<UINT>(instances.size()), 0, 0);

	// 粒の情報を頂点シェーダーからはずしておく。ほかの絵の描画に残らないように
	ID3D11ShaderResourceView* nullView = nullptr;
	context->VSSetShaderResources(0, 1, &nullView);

	// ほかの絵はふつうの重ね方（透明度で混ぜる）で描くので、元に戻しておく
	Renderer::SetBlendState(BS_ALPHABLEND);
}

void FloatingLights::Dispose()
{
	// ComPtr は、持ち主（このクラス）が消えるときに自動で手放す。ここでは早めに手放しておく
	instanceView.Reset();
	instanceBuffer.Reset();
	pixelShader.Reset();
	vertexShader.Reset();
}

void FloatingLights::Respawn(Light& light)
{
	// 楕円の中に、むらなく散らばるように場所を選ぶ。
	// 半径をそのまま乱数にすると中心に集まりすぎるので、平方根をとって外側を増やす
	const float angleRad    = RandomRange(0.0f, 2.0f * PI);
	const float radiusRatio = sqrtf(RandomRange(0.0f, 1.0f));
	light.centerX = settings.spawnCenterX + settings.spawnRadiusX * radiusRatio * cosf(angleRad);
	light.y       = settings.spawnCenterY + settings.spawnRadiusY * radiusRatio * sinf(angleRad);

	light.riseSpeedPxPerSec = RandomRange(settings.minRiseSpeedPxPerSec, settings.maxRiseSpeedPxPerSec);
	light.swayAmplitudePx   = RandomRange(settings.minSwayAmplitudePx, settings.maxSwayAmplitudePx);
	light.swayCycleSec      = RandomRange(settings.minSwayCycleSec, settings.maxSwayCycleSec);
	light.sizePx            = RandomRange(settings.minSizePx, settings.maxSizePx);
	light.peakAlpha         = RandomRange(settings.minPeakAlpha, settings.maxPeakAlpha);
	light.lifeSec           = RandomRange(settings.minLifeSec, settings.maxLifeSec);
	light.ageSec            = 0.0f;
	light.color             = LIGHT_COLORS[RandomEngine::tls().uniformInt(0, LIGHT_COLOR_COUNT - 1)];
}

void FloatingLights::CreateGpuResources()
{
	ID3D11Device* device = Renderer::GetDevice();

	// 頂点シェーダー。借り物の CreateVertexShader は入力レイアウトも一緒に作る前提なので、
	// コンパイルだけ借りて、作るのは自分でやる
	void*     shaderObject     = nullptr;
	size_t    shaderObjectSize = 0;
	ID3DBlob* blob             = nullptr;
	HRESULT hr = CompileShader(VERTEX_SHADER_PATH, "main", "vs_5_0", &shaderObject, shaderObjectSize, &blob);
	assert(SUCCEEDED(hr));
	hr = device->CreateVertexShader(shaderObject, shaderObjectSize, nullptr, vertexShader.GetAddressOf());
	assert(SUCCEEDED(hr));
	if (blob != nullptr)
	{
		blob->Release();
	}

	const bool created = CreatePixelShader(device, PIXEL_SHADER_PATH, "main", "ps_5_0", pixelShader.GetAddressOf());
	assert(created);

	// 全部の粒の情報を入れるバッファ。シェーダーからは StructuredBuffer として、配列のように読む。
	// 毎フレーム CPU から書き換えるので DYNAMIC にする
	D3D11_BUFFER_DESC bufferDesc{};
	bufferDesc.ByteWidth           = static_cast<UINT>(sizeof(InstanceData) * lights.size());
	bufferDesc.Usage               = D3D11_USAGE_DYNAMIC;
	bufferDesc.BindFlags           = D3D11_BIND_SHADER_RESOURCE;
	bufferDesc.CPUAccessFlags      = D3D11_CPU_ACCESS_WRITE;
	bufferDesc.MiscFlags           = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
	bufferDesc.StructureByteStride = sizeof(InstanceData);
	hr = device->CreateBuffer(&bufferDesc, nullptr, instanceBuffer.GetAddressOf());
	assert(SUCCEEDED(hr));

	D3D11_SHADER_RESOURCE_VIEW_DESC viewDesc{};
	viewDesc.Format              = DXGI_FORMAT_UNKNOWN;
	viewDesc.ViewDimension       = D3D11_SRV_DIMENSION_BUFFER;
	viewDesc.Buffer.FirstElement = 0;
	viewDesc.Buffer.NumElements  = static_cast<UINT>(lights.size());
	hr = device->CreateShaderResourceView(instanceBuffer.Get(), &viewDesc, instanceView.GetAddressOf());
	assert(SUCCEEDED(hr));
}
