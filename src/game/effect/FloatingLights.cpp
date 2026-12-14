//----------------------------------------------------------------------------
//! @file  FloatingLights.cpp
//! @brief 画面の中に光の粒を漂わせるクラス FloatingLights の実装
//----------------------------------------------------------------------------
#include "FloatingLights.h"

#include <cassert>
#include <cmath>
#include <cstring>

#include "system/renderer.h"
#include "system/dx11helper.h"
#include "system/RandomEngine.h"

namespace
{
	//============================================================================
	//! @name 画像とシェーダーのパス
	//============================================================================
	//!@{

	constexpr const char* LIGHT_DOT_PATH = "assets/texture/effect/light_dot.png";    //!< 粒1つの画像

	constexpr const char* VERTEX_SHADER_PATH = "shader/floatingLightsVS.hlsl";    //!< 画面のピクセルの位置から四角形を作る
	constexpr const char* PIXEL_SHADER_PATH  = "shader/floatingLightsPS.hlsl";    //!< 画像に粒の色を掛ける

	//!@}
	//============================================================================
	//! @name 粒の形と色
	//============================================================================
	//!@{

	//! 四角形1つを、三角形ストリップの頂点4つで描く
	constexpr UINT QUAD_VERTEX_COUNT = 4;

	//! 粒の色。薄紫・桃色・白から、粒を出すたびにランダムに選ぶ
	const std::vector<Color> LIGHT_COLORS =
	{
		Color(0.85f, 0.70f, 1.00f, 1.0f),    // 薄紫
		Color(1.00f, 0.75f, 0.95f, 1.0f),    // 桃色
		Color(1.00f, 1.00f, 1.00f, 1.0f),    // 白
	};
	const int LIGHT_COLOR_COUNT = static_cast<int>(LIGHT_COLORS.size());    //!< 色を選ぶ乱数の上限に使う

	//!@}

	//----------------------------------------------------------------------------
	//! min 以上 max 未満のランダムな数
	//! @param  [in] min 一番小さい値
	//! @param  [in] max 一番大きい値（この値は出ない）
	//! @return min 以上 max 未満の数
	//! @detail RandomEngine では double で返るため、float に直します。
	//----------------------------------------------------------------------------
	float RandomRange(float min, float max)
	{
		return static_cast<float>(RandomEngine::Tls().UniformReal(min, max));
	}

}    // namespace

//----------------------------------------------------------------------------
//! 粒と GPU に送る準備を作り、全部の粒を出す
//----------------------------------------------------------------------------
void FloatingLights::Init(const Settings& lightSettings)
{
	m_settings = lightSettings;
	m_lights.resize(m_settings.m_count);
	m_instances.resize(m_settings.m_count);

	const bool isTextureLoaded = m_texture.Load(LIGHT_DOT_PATH);
	assert(isTextureLoaded);

	CreateGpuResources();

	for (Light& light : m_lights)
	{
		Respawn(light);

		// 全部の粒がそろって現れて消えないよう、最初だけ経過時間をばらばらにする
		light.m_ageSeconds = RandomRange(0.0f, light.m_lifeSeconds);
	}
}

//----------------------------------------------------------------------------
//! 全部の粒を上らせ、寿命が来た粒を出し直す
//----------------------------------------------------------------------------
void FloatingLights::Update(float deltaTimeSeconds)
{
	for (Light& light : m_lights)
	{
		light.m_ageSeconds += deltaTimeSeconds;
		light.m_y -= light.m_riseSpeedPixelsPerSecond * deltaTimeSeconds;

		if (light.m_ageSeconds >= light.m_lifeSeconds)
		{
			Respawn(light);
		}
	}
}

//----------------------------------------------------------------------------
//! 全部の粒を、インスタンシングで1回の命令にまとめて描く
//----------------------------------------------------------------------------
void FloatingLights::Draw(float opacity)
{
	if (m_lights.empty())
	{
		return;
	}

	//---- 全部の粒の、描く値を並べる ----
	for (size_t index = 0; index < m_lights.size(); ++index)
	{
		const Light& light = m_lights[index];

		// 寿命を 0〜1 に直し、sin の山1つで濃さを変える。ふわっと現れて、ふわっと消える
		const float lifeProgress = light.m_ageSeconds / light.m_lifeSeconds;                     // 出たときが 0、寿命が来たときが 1
		const float alpha        = light.m_peakAlpha * std::sin(PI * lifeProgress) * opacity;    // 0 → 一番の濃さ → 0。opacity で画面ごと薄める

		// 左右の揺れは、中心 + 揺れる幅 × sin
		const float x = light.m_centerX + light.m_swayAmplitudePixels * std::sin((2.0f * PI / light.m_swayCycleSeconds) * light.m_ageSeconds);    // 画面の横の位置（ピクセル）

		InstanceData& instance = m_instances[index];
		instance.m_centerX     = x;                     // 揺れを足した横の位置（ピクセル）
		instance.m_centerY     = light.m_y;             // 縦の位置（ピクセル）。上るほど小さくなる
		instance.m_sizePixels  = light.m_sizePixels;    // 四角形の1辺（ピクセル）
		instance.m_padding     = 0.0f;                  // シェーダーでは読まない
		instance.m_color       = Color(light.m_color.x, light.m_color.y, light.m_color.z, alpha);    // 色は出たときのまま、濃さだけ毎フレーム変える
	}

	ID3D11DeviceContext* context = Renderer::GetDeviceContext();

	//---- GPU へまとめて1回で送る ----
	// WRITE_DISCARD で開くと、前の中身での描画が終わるのを待たずに書き込める
	D3D11_MAPPED_SUBRESOURCE mapped{};
	if (FAILED(context->Map(m_instanceBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped)))
	{
		return;
	}
	std::memcpy(mapped.pData, m_instances.data(), sizeof(InstanceData) * m_instances.size());
	context->Unmap(m_instanceBuffer.Get(), 0);

	//---- 描く準備 ----
	// 頂点バッファを使わないため、入力レイアウトも使わない
	context->IASetInputLayout(nullptr);
	context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
	context->VSSetShader(m_vertexShader.Get(), nullptr, 0);
	context->GSSetShader(nullptr, nullptr, 0);
	context->PSSetShader(m_pixelShader.Get(), nullptr, 0);
	context->VSSetShaderResources(0, 1, m_instanceView.GetAddressOf());
	m_texture.SetGPU();

	// 加算にすると、重なるほど明るく光って見える
	Renderer::SetBlendState(BS_ADDITIVE);

	//---- 四角形を粒の数だけ、1回の命令で描く ----
	context->DrawInstanced(QUAD_VERTEX_COUNT, static_cast<UINT>(m_instances.size()), 0, 0);

	// ほかの絵の描画に粒の値が残らないよう、外す
	ID3D11ShaderResourceView* nullView = nullptr;
	context->VSSetShaderResources(0, 1, &nullView);

	// 重ね方を元に戻す。ほかの絵は透明度で重ねる
	Renderer::SetBlendState(BS_ALPHABLEND);
}

//----------------------------------------------------------------------------
//! GPU に作ったものを手放す
//----------------------------------------------------------------------------
void FloatingLights::Dispose()
{
	// ComPtr は消えるときに自動で手放すが、ここで早めに手放す
	m_instanceView.Reset();
	m_instanceBuffer.Reset();
	m_pixelShader.Reset();
	m_vertexShader.Reset();
}

//----------------------------------------------------------------------------
//! ランダムに決め直して、出たばかりの粒に戻す
//----------------------------------------------------------------------------
void FloatingLights::Respawn(Light& light)
{
	// 楕円の中にむらなく散らす。半径の割合は平方根をとらないと、中心に集まる
	const float angleRadians = RandomRange(0.0f, 2.0f * PI);                                                                    // 楕円の中心から見た向き
	const float radiusRatio  = std::sqrt(RandomRange(0.0f, 1.0f));                                                              // 0 で中心、1 で楕円のふち
	light.m_centerX          = m_settings.m_spawnCenterX + m_settings.m_spawnRadiusX * radiusRatio * std::cos(angleRadians);    // 揺れの中心（ピクセル）。Draw で左右に揺らす
	light.m_y                = m_settings.m_spawnCenterY + m_settings.m_spawnRadiusY * radiusRatio * std::sin(angleRadians);    // 縦の位置（ピクセル）。Update で上らせる

	//---- 粒ごとに動きと見た目を変え、全部がそろって動いて見えないようにする ----
	light.m_riseSpeedPixelsPerSecond = RandomRange(m_settings.m_minRiseSpeedPixelsPerSecond, m_settings.m_maxRiseSpeedPixelsPerSecond);    // 1秒に上るピクセル数
	light.m_swayAmplitudePixels      = RandomRange(m_settings.m_minSwayAmplitudePixels, m_settings.m_maxSwayAmplitudePixels);              // 揺れの中心から一番離れる距離（ピクセル）
	light.m_swayCycleSeconds         = RandomRange(m_settings.m_minSwayCycleSeconds, m_settings.m_maxSwayCycleSeconds);                    // 左右に1往復する時間（秒）
	light.m_sizePixels               = RandomRange(m_settings.m_minSizePixels, m_settings.m_maxSizePixels);                                // 四角形の1辺（ピクセル）
	light.m_peakAlpha                = RandomRange(m_settings.m_minPeakAlpha, m_settings.m_maxPeakAlpha);                                  // 寿命の真ん中での濃さ（0〜1）
	light.m_lifeSeconds              = RandomRange(m_settings.m_minLifeSeconds, m_settings.m_maxLifeSeconds);                              // 現れてから消えるまでの時間（秒）
	light.m_ageSeconds               = 0.0f;                                                                                               // 出たばかり。濃さ 0 から現れる
	light.m_color                    = LIGHT_COLORS[RandomEngine::Tls().UniformInt(0, LIGHT_COLOR_COUNT - 1)];                             // 3色を同じ割合で選ぶ
}

//----------------------------------------------------------------------------
//! シェーダーとバッファを作る
//----------------------------------------------------------------------------
void FloatingLights::CreateGpuResources()
{
	ID3D11Device* device = Renderer::GetDevice();

	//---- 粒の値をバッファから読むため、入力レイアウトのない頂点シェーダーを作る ----
	// CreateVertexShader では入力レイアウトも作るため、コンパイルの関数だけを使い、頂点シェーダーは自分で作る
	void*     shaderObject     = nullptr;    // コンパイルした頂点シェーダーの中身。blob の中を指す
	size_t    shaderObjectSize = 0;          // shaderObject の大きさ（バイト）
	ID3DBlob* blob             = nullptr;    // コンパイルの結果の入れ物。頂点シェーダーを作った後に手放す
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

	//---- 粒の値を毎フレーム送り直すため、CPU から書き込めるバッファを作る ----
	// 粒の値のバッファ。シェーダーでは StructuredBuffer で読む。毎フレーム書き込むため DYNAMIC にする
	D3D11_BUFFER_DESC bufferDesc{};
	bufferDesc.ByteWidth           = static_cast<UINT>(sizeof(InstanceData) * m_lights.size());    // 粒1つぶん × 粒の数。粒の数は作った後に変えない
	bufferDesc.Usage               = D3D11_USAGE_DYNAMIC;                                          // 毎フレーム Map で書き込むため
	bufferDesc.BindFlags           = D3D11_BIND_SHADER_RESOURCE;                                   // 頂点バッファではなく、シェーダーから t0 として読む
	bufferDesc.CPUAccessFlags      = D3D11_CPU_ACCESS_WRITE;                                       // Map で書き込むのに要る。読み出しはしない
	bufferDesc.MiscFlags           = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;                        // StructuredBuffer として、1要素ずつ構造体で読ませる
	bufferDesc.StructureByteStride = sizeof(InstanceData);                                         // 1要素の大きさ。シェーダー側の構造体と同じにする
	hr = device->CreateBuffer(&bufferDesc, nullptr, m_instanceBuffer.GetAddressOf());
	assert(SUCCEEDED(hr));

	D3D11_SHADER_RESOURCE_VIEW_DESC viewDesc{};
	viewDesc.Format              = DXGI_FORMAT_UNKNOWN;                   // StructuredBuffer では UNKNOWN にする決まり
	viewDesc.ViewDimension       = D3D11_SRV_DIMENSION_BUFFER;            // テクスチャではなくバッファとして見せる
	viewDesc.Buffer.FirstElement = 0;                                     // 先頭の粒から見せる
	viewDesc.Buffer.NumElements  = static_cast<UINT>(m_lights.size());    // 全部の粒を見せる。DrawInstanced の数と同じ
	hr = device->CreateShaderResourceView(m_instanceBuffer.Get(), &viewDesc, m_instanceView.GetAddressOf());
	assert(SUCCEEDED(hr));
}
