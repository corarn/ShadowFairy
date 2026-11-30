#include "WorldFloatingLights.h"
#include <cassert>
#include <cmath>                    // std::sin, std::cos, std::sqrt
#include <cstring>                  // std::memcpy
#include "system/renderer.h"
#include "system/dx11helper.h"
#include "system/utility.h"         // utility::CaliculateBillBoardMtx
#include "system/RandomEngine.h"

namespace
{
	constexpr const char* LIGHT_DOT_PATH = "assets/texture/effect/light_dot.png";

	constexpr const char* VERTEX_SHADER_PATH = "shader/worldFloatingLightsVS.hlsl";
	constexpr const char* PIXEL_SHADER_PATH  = "shader/floatingLightsPS.hlsl";  // 画像に色を掛けるだけなので FloatingLights と同じものを使う

	// 四角形1つ = 三角形ストリップの頂点4つ
	constexpr UINT QUAD_VERTEX_COUNT = 4;

	// 粒の色（薄紫・桃色・白）。タイトルの FloatingLights と同じ色にして、同じ世界に見せる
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
		return static_cast<float>(RandomEngine::Tls().UniformReal(min, max));
	}
}

void WorldFloatingLights::Init(const Settings& lightSettings)
{
	m_settings = lightSettings;
	m_lights.resize(m_settings.m_count);
	m_instances.resize(m_settings.m_count);

	const bool isTextureLoaded = m_texture.Load(LIGHT_DOT_PATH);
	assert(isTextureLoaded);

	// バッファの大きさに粒の数を使うので、resize の後に呼ぶ
	CreateGpuResources();

	for (Light& light : m_lights)
	{
		Respawn(light);

		// 最初だけ年齢をばらばらにする（そろって現れて消えないように）
		light.m_ageSeconds = RandomRange(0.0f, light.m_lifeSeconds);
	}
}

void WorldFloatingLights::Update(float deltaTimeSeconds)
{
	for (Light& light : m_lights)
	{
		light.m_ageSeconds   += deltaTimeSeconds;
		light.m_swayCenter.y += light.m_riseSpeedPerSecond * deltaTimeSeconds;

		if (light.m_ageSeconds >= light.m_lifeSeconds)
		{
			Respawn(light);
		}
	}
}

void WorldFloatingLights::Draw(const Matrix4x4& viewMatrix)
{
	if (m_lights.empty())
	{
		return;
	}

	// ① 全部の粒の描く情報を並べる
	for (size_t index = 0; index < m_lights.size(); ++index)
	{
		const Light& light = m_lights[index];

		// 一生を 0〜1 にして sin の山1つ（ふわっと現れて、ふわっと消える）
		const float lifeProgress = light.m_ageSeconds / light.m_lifeSeconds;
		const float alpha        = light.m_peakAlpha * std::sin(PI * lifeProgress);

		// 揺れ = 中心 + 揺れる向き × 振れ幅 × sin
		const float swayOffset = light.m_swayAmplitude * std::sin((2.0f * PI / light.m_swayCycleSeconds) * light.m_ageSeconds);

		InstanceData& instance = m_instances[index];
		instance.m_center      = light.m_swayCenter + light.m_swayDirection * swayOffset;
		instance.m_size        = light.m_size;
		instance.m_color       = Color(light.m_color.x, light.m_color.y, light.m_color.z, alpha);
	}

	ID3D11DeviceContext* context = Renderer::GetDeviceContext();

	// ② GPU へまとめて1回で送る（WRITE_DISCARD = 前の中身を待たずに書ける）
	D3D11_MAPPED_SUBRESOURCE mapped = {};
	if (FAILED(context->Map(m_instanceBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped)))
	{
		return;
	}
	std::memcpy(mapped.pData, m_instances.data(), sizeof(InstanceData) * m_instances.size());
	context->Unmap(m_instanceBuffer.Get(), 0);

	// ③ カメラの回転を打ち消す行列。カメラの向きは全部の粒で同じなので、1フレームに1回だけ作って全部の粒で使い回す
	Matrix4x4 billboardMatrix = utility::CaliculateBillBoardMtx(viewMatrix);
	Renderer::SetWorldMatrix(&billboardMatrix);

	// ④ 描く準備（頂点バッファを使わないので入力レイアウトも要らない）
	context->IASetInputLayout(nullptr);
	context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
	context->VSSetShader(m_vertexShader.Get(), nullptr, 0);
	context->GSSetShader(nullptr, nullptr, 0);
	context->PSSetShader(m_pixelShader.Get(), nullptr, 0);
	context->VSSetShaderResources(0, 1, m_instanceView.GetAddressOf());
	m_texture.SetGPU();

	// 加算合成（重なるほど明るく光って見える。足し算なので描く順番を並べ替えなくてよい）
	Renderer::SetBlendState(BS_ADDITIVE);
	context->OMSetDepthStencilState(m_depthTestOnlyState.Get(), 0);

	// ⑤ 四角形を粒の数だけ、1回の命令で描く
	context->DrawInstanced(QUAD_VERTEX_COUNT, static_cast<UINT>(m_instances.size()), 0, 0);

	// ほかの絵に残らないよう、粒の情報をはずす
	ID3D11ShaderResourceView* nullView = nullptr;
	context->VSSetShaderResources(0, 1, &nullView);

	// 重ね方と深さを元に戻す（ほかの絵は透明度で混ぜて、深さも書く）
	Renderer::SetBlendState(BS_ALPHABLEND);
	Renderer::SetDepthEnable(/* isEnabled = */ true);
}

void WorldFloatingLights::Dispose()
{
	// ComPtr は消えるときに自動で手放すが、ここで早めに手放す
	m_depthTestOnlyState.Reset();
	m_instanceView.Reset();
	m_instanceBuffer.Reset();
	m_pixelShader.Reset();
	m_vertexShader.Reset();
}

void WorldFloatingLights::Respawn(Light& light)
{
	// 円の中にむらなく散らす（半径は平方根をとらないと中心に集まる）
	const float angleRadians = RandomRange(0.0f, 2.0f * PI);
	const float radiusRatio  = std::sqrt(RandomRange(0.0f, 1.0f));
	light.m_swayCenter.x     = m_settings.m_spawnCenterX + m_settings.m_spawnRadius * radiusRatio * std::cos(angleRadians);
	light.m_swayCenter.y     = RandomRange(m_settings.m_minSpawnHeight, m_settings.m_maxSpawnHeight);
	light.m_swayCenter.z     = m_settings.m_spawnCenterZ + m_settings.m_spawnRadius * radiusRatio * std::sin(angleRadians);

	// 揺れる向きも粒ごとに変える（全部が同じ向きに揺れると、風に流されているように見える）
	const float swayAngleRadians = RandomRange(0.0f, 2.0f * PI);
	light.m_swayDirection        = Vector3(std::cos(swayAngleRadians), 0.0f, std::sin(swayAngleRadians));

	light.m_riseSpeedPerSecond = RandomRange(m_settings.m_minRiseSpeedPerSecond, m_settings.m_maxRiseSpeedPerSecond);
	light.m_swayAmplitude      = RandomRange(m_settings.m_minSwayAmplitude, m_settings.m_maxSwayAmplitude);
	light.m_swayCycleSeconds   = RandomRange(m_settings.m_minSwayCycleSeconds, m_settings.m_maxSwayCycleSeconds);
	light.m_size               = RandomRange(m_settings.m_minSize, m_settings.m_maxSize);
	light.m_peakAlpha          = RandomRange(m_settings.m_minPeakAlpha, m_settings.m_maxPeakAlpha);
	light.m_lifeSeconds        = RandomRange(m_settings.m_minLifeSeconds, m_settings.m_maxLifeSeconds);
	light.m_ageSeconds         = 0.0f;
	light.m_color              = LIGHT_COLORS[RandomEngine::Tls().UniformInt(0, LIGHT_COLOR_COUNT - 1)];
}

void WorldFloatingLights::CreateGpuResources()
{
	ID3D11Device* device = Renderer::GetDevice();

	// 借り物の CreateVertexShader は入力レイアウトも作る前提なので、コンパイルだけ借りる
	void*     shaderObject     = nullptr;
	size_t    shaderObjectSize = 0;
	ID3DBlob* blob             = nullptr;
	HRESULT hr = CompileShader(VERTEX_SHADER_PATH, "main", "vs_5_0", &shaderObject, shaderObjectSize, &blob);
	assert(SUCCEEDED(hr));
	hr = device->CreateVertexShader(shaderObject, shaderObjectSize, nullptr, m_vertexShader.GetAddressOf());
	assert(SUCCEEDED(hr));
	if (blob != nullptr)
	{
		blob->Release();
	}

	const bool isPixelShaderCreated = CreatePixelShader(device, PIXEL_SHADER_PATH, "main", "ps_5_0", m_pixelShader.GetAddressOf());
	assert(isPixelShaderCreated);

	// 粒の情報のバッファ（シェーダーは StructuredBuffer で読む。毎フレーム書くので DYNAMIC）
	D3D11_BUFFER_DESC bufferDesc = {};
	bufferDesc.ByteWidth           = static_cast<UINT>(sizeof(InstanceData) * m_instances.size());
	bufferDesc.Usage               = D3D11_USAGE_DYNAMIC;
	bufferDesc.BindFlags           = D3D11_BIND_SHADER_RESOURCE;
	bufferDesc.CPUAccessFlags      = D3D11_CPU_ACCESS_WRITE;
	bufferDesc.MiscFlags           = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
	bufferDesc.StructureByteStride = sizeof(InstanceData);
	hr = device->CreateBuffer(&bufferDesc, nullptr, m_instanceBuffer.GetAddressOf());
	assert(SUCCEEDED(hr));

	D3D11_SHADER_RESOURCE_VIEW_DESC viewDesc = {};
	viewDesc.Format              = DXGI_FORMAT_UNKNOWN;
	viewDesc.ViewDimension       = D3D11_SRV_DIMENSION_BUFFER;
	viewDesc.Buffer.FirstElement = 0;
	viewDesc.Buffer.NumElements  = static_cast<UINT>(m_instances.size());
	hr = device->CreateShaderResourceView(m_instanceBuffer.Get(), &viewDesc, m_instanceView.GetAddressOf());
	assert(SUCCEEDED(hr));

	// 深さの比べ方は土台の Renderer と同じ（LESS_EQUAL）。書き込みだけ止める
	D3D11_DEPTH_STENCIL_DESC depthDesc = {};
	depthDesc.DepthEnable    = TRUE;
	depthDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
	depthDesc.DepthFunc      = D3D11_COMPARISON_LESS_EQUAL;
	depthDesc.StencilEnable  = FALSE;
	hr = device->CreateDepthStencilState(&depthDesc, m_depthTestOnlyState.GetAddressOf());
	assert(SUCCEEDED(hr));
}
