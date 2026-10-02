#include "FloatingLights.h"
#include <cassert>
#include <cmath>                    // std::sin, std::cos, std::sqrt
#include <cstring>                  // memcpy
#include "system/renderer.h"
#include "system/dx11helper.h"
#include "system/RandomEngine.h"

namespace
{
	constexpr const char* LIGHT_DOT_PATH = "assets/texture/effect/light_dot.png";

	constexpr const char* VERTEX_SHADER_PATH = "shader/floatingLightsVS.hlsl";
	constexpr const char* PIXEL_SHADER_PATH  = "shader/floatingLightsPS.hlsl";

	// 四角形1つ = 三角形ストリップの頂点4つ
	constexpr UINT QUAD_VERTEX_COUNT = 4;

	// 粒の色（薄紫・桃色・白）
	const std::vector<Color> LIGHT_COLORS =
	{
		Color(0.85f, 0.70f, 1.00f, 1.0f),
		Color(1.00f, 0.75f, 0.95f, 1.0f),
		Color(1.00f, 1.00f, 1.00f, 1.0f),
	};
	const int LIGHT_COLOR_COUNT = static_cast<int>(LIGHT_COLORS.size());

	// RandomEngine は double で返すので float に直す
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

		// 最初だけ年齢をばらばらにする（そろって現れて消えないように）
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

	// ① 全部の粒の描く情報を並べる
	for (size_t index = 0; index < lights.size(); ++index)
	{
		const Light& light = lights[index];

		// 一生を 0〜1 にして sin の山1つ（ふわっと現れて、ふわっと消える）
		const float lifeProgress = light.ageSec / light.lifeSec;
		const float alpha        = light.peakAlpha * std::sin(PI * lifeProgress) * opacity;

		// 左右の揺れ = 中心 + 振れ幅 × sin
		const float x = light.centerX + light.swayAmplitudePx * std::sin((2.0f * PI / light.swayCycleSec) * light.ageSec);

		InstanceData& instance = instances[index];
		instance.centerX = x;
		instance.centerY = light.y;
		instance.sizePx  = light.sizePx;
		instance.padding = 0.0f;
		instance.color   = Color(light.color.x, light.color.y, light.color.z, alpha);
	}

	ID3D11DeviceContext* context = Renderer::GetDeviceContext();

	// ② GPU へまとめて1回で送る（WRITE_DISCARD = 前の中身を待たずに書ける）
	D3D11_MAPPED_SUBRESOURCE mapped{};
	if (FAILED(context->Map(instanceBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped)))
	{
		return;
	}
	std::memcpy(mapped.pData, instances.data(), sizeof(InstanceData) * instances.size());
	context->Unmap(instanceBuffer.Get(), 0);

	// ③ 描く準備（頂点バッファを使わないので入力レイアウトも要らない）
	context->IASetInputLayout(nullptr);
	context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
	context->VSSetShader(vertexShader.Get(), nullptr, 0);
	context->GSSetShader(nullptr, nullptr, 0);
	context->PSSetShader(pixelShader.Get(), nullptr, 0);
	context->VSSetShaderResources(0, 1, instanceView.GetAddressOf());
	texture.SetGPU();

	// 加算合成（重なるほど明るく光って見える）
	Renderer::SetBlendState(BS_ADDITIVE);

	// ④ 四角形を粒の数だけ、1回の命令で描く
	context->DrawInstanced(QUAD_VERTEX_COUNT, static_cast<UINT>(instances.size()), 0, 0);

	// ほかの絵に残らないよう、粒の情報をはずす
	ID3D11ShaderResourceView* nullView = nullptr;
	context->VSSetShaderResources(0, 1, &nullView);

	// 重ね方を元に戻す（ほかの絵は透明度で混ぜる）
	Renderer::SetBlendState(BS_ALPHABLEND);
}

void FloatingLights::Dispose()
{
	// ComPtr は消えるときに自動で手放すが、ここで早めに手放す
	instanceView.Reset();
	instanceBuffer.Reset();
	pixelShader.Reset();
	vertexShader.Reset();
}

void FloatingLights::Respawn(Light& light)
{
	// 楕円の中にむらなく散らす（半径は平方根をとらないと中心に集まる）
	const float angleRad    = RandomRange(0.0f, 2.0f * PI);
	const float radiusRatio = std::sqrt(RandomRange(0.0f, 1.0f));
	light.centerX = settings.spawnCenterX + settings.spawnRadiusX * radiusRatio * std::cos(angleRad);
	light.y       = settings.spawnCenterY + settings.spawnRadiusY * radiusRatio * std::sin(angleRad);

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

	// 借り物の CreateVertexShader は入力レイアウトも作る前提なので、コンパイルだけ借りる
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

	// 粒の情報のバッファ（シェーダーは StructuredBuffer で読む。毎フレーム書くので DYNAMIC）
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
