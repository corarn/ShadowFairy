//----------------------------------------------------------------------------
//! @file  WorldParticles.cpp
//! @brief 広場に浮かぶ粒の基底クラス WorldParticles の実装
//----------------------------------------------------------------------------
#include "WorldParticles.h"

#include <cassert>
#include <cmath>
#include <cstring>

#include "system/renderer.h"
#include "system/dx11helper.h"
#include "system/utility.h"
#include "system/RandomEngine.h"

namespace
{
	constexpr const char* VERTEX_SHADER_PATH = "shader/worldParticlesVS.hlsl";

	//! 画像に色を掛けるだけなので、FloatingLights と同じピクセルシェーダーを使う
	constexpr const char* PIXEL_SHADER_PATH  = "shader/floatingLightsPS.hlsl";

	//! 四角形1つを、三角形ストリップの頂点4つで描く
	constexpr UINT QUAD_VERTEX_COUNT = 4;

}    // namespace

//----------------------------------------------------------------------------
//! 全部の粒の経過時間を進め、寿命が来た粒を出し直し、動かす
//----------------------------------------------------------------------------
void WorldParticles::Update(float deltaTimeSeconds)
{
	for (int index = 0; index < GetParticleCount(); ++index)
	{
		Particle& particle = m_particles[index];
		particle.m_ageSeconds += deltaTimeSeconds;

		if (particle.m_ageSeconds >= particle.m_lifeSeconds)
		{
			RespawnParticle(index);
		}

		Move(index, deltaTimeSeconds);
	}
}

//----------------------------------------------------------------------------
//! 全部の粒を、インスタンシングで1回の命令にまとめて描く
//----------------------------------------------------------------------------
void WorldParticles::Draw(const Matrix4x4& viewMatrix)
{
	if (m_particles.empty())
	{
		return;
	}

	//---- 全部の粒の、描く値を並べる ----
	for (size_t index = 0; index < m_particles.size(); ++index)
	{
		const Particle& particle = m_particles[index];

		InstanceData& instance     = m_instances[index];
		instance.m_center          = particle.m_position;
		instance.m_size            = particle.m_size;
		instance.m_color           = Color(particle.m_color.x, particle.m_color.y, particle.m_color.z, particle.m_alpha);
		instance.m_rotationRadians = particle.m_rotationRadians;
		instance.m_widthScale      = particle.m_widthScale;
	}

	ID3D11DeviceContext* context = Renderer::GetDeviceContext();

	//---- GPU へまとめて1回で送る ----
	// WRITE_DISCARD で開くと、前の中身での描画が終わるのを待たずに書き込める
	D3D11_MAPPED_SUBRESOURCE mapped = {};
	if (FAILED(context->Map(m_instanceBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped)))
	{
		return;
	}
	std::memcpy(mapped.pData, m_instances.data(), sizeof(InstanceData) * m_instances.size());
	context->Unmap(m_instanceBuffer.Get(), 0);

	//---- カメラの回転を打ち消す行列 ----
	// カメラの向きは全部の粒で同じなので、1フレームに1回だけ作り、全部の粒で使う
	Matrix4x4 billboardMatrix = utility::CaliculateBillBoardMtx(viewMatrix);
	Renderer::SetWorldMatrix(&billboardMatrix);

	//---- 描く準備 ----
	// 頂点バッファを使わないため、入力レイアウトも使わない
	context->IASetInputLayout(nullptr);
	context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
	context->VSSetShader(m_vertexShader.Get(), nullptr, 0);
	context->GSSetShader(nullptr, nullptr, 0);
	context->PSSetShader(m_pixelShader.Get(), nullptr, 0);
	context->VSSetShaderResources(0, 1, m_instanceView.GetAddressOf());
	m_texture.SetGPU();

	switch (m_blend)
	{
	case ParticleBlend::Additive:
		// 重なるほど明るく光って見える。加算なので、描く順番を並べ替えなくてよい
		Renderer::SetBlendState(BS_ADDITIVE);
		break;
	case ParticleBlend::AlphaBlend:
		// 奥から順に並べ替えていないため、重なった粒の前後が逆に見えることがある
		// 花びらは薄くて小さいため、目立たない
		Renderer::SetBlendState(BS_ALPHABLEND);
		break;
	}
	context->OMSetDepthStencilState(m_depthTestOnlyState.Get(), 0);

	//---- 四角形を粒の数だけ、1回の命令で描く ----
	context->DrawInstanced(QUAD_VERTEX_COUNT, static_cast<UINT>(m_instances.size()), 0, 0);

	// ほかの絵の描画に粒の値が残らないよう、外す
	ID3D11ShaderResourceView* nullView = nullptr;
	context->VSSetShaderResources(0, 1, &nullView);

	// 重ね方と深度を元に戻す。ほかの絵は透明度で重ね、深度も書き込む
	Renderer::SetBlendState(BS_ALPHABLEND);
	Renderer::SetDepthEnable(/* isEnabled = */ true);
}

//----------------------------------------------------------------------------
//! GPU に作ったものを手放す
//----------------------------------------------------------------------------
void WorldParticles::Dispose()
{
	// ComPtr は消えるときに自動で手放すが、ここで早めに手放す
	m_depthTestOnlyState.Reset();
	m_instanceView.Reset();
	m_instanceBuffer.Reset();
	m_pixelShader.Reset();
	m_vertexShader.Reset();
}

//----------------------------------------------------------------------------
//! 粒と GPU に送る準備を作る。派生クラスの Init から呼ぶ
//----------------------------------------------------------------------------
void WorldParticles::CreateParticles(int count, const char* texturePath, ParticleBlend blend)
{
	m_blend = blend;
	m_particles.resize(count);
	m_instances.resize(count);

	const bool isTextureLoaded = m_texture.Load(texturePath);
	assert(isTextureLoaded);

	// バッファの大きさに粒の数を使うため、resize の後に呼ぶ
	CreateGpuResources();

	for (int index = 0; index < count; ++index)
	{
		RespawnParticle(index);

		// 全部の粒がそろって現れて消えないよう、最初だけ経過時間をばらばらにする
		Particle& particle = m_particles[index];
		particle.m_ageSeconds = RandomRange(0.0f, particle.m_lifeSeconds);
		Move(index, 0.0f);
	}
}

//----------------------------------------------------------------------------
//! index 番目の粒
//----------------------------------------------------------------------------
WorldParticles::Particle& WorldParticles::GetParticle(int index)
{
	return m_particles[index];
}

//----------------------------------------------------------------------------
//! 粒の数
//----------------------------------------------------------------------------
int WorldParticles::GetParticleCount() const
{
	return static_cast<int>(m_particles.size());
}

//----------------------------------------------------------------------------
//! 円柱の中のランダムな1点
//----------------------------------------------------------------------------
Vector3 WorldParticles::RandomPointInCylinder(float centerX, float centerZ, float radius, float minHeight, float maxHeight)
{
	// 半径の割合は平方根をとる。そのままだと、外側ほど円周が長いのに同じ数しか置かれず、中心に集まる
	const float angleRadians = RandomRange(0.0f, 2.0f * PI);
	const float radiusRatio  = std::sqrt(RandomRange(0.0f, 1.0f));

	const float x = centerX + radius * radiusRatio * std::cos(angleRadians);
	const float y = RandomRange(minHeight, maxHeight);
	const float z = centerZ + radius * radiusRatio * std::sin(angleRadians);
	return Vector3(x, y, z);
}

//----------------------------------------------------------------------------
//! min 以上 max 未満のランダムな数。派生クラスの全部で使うため、基底クラスに1つだけ置く
//----------------------------------------------------------------------------
float WorldParticles::RandomRange(float min, float max)
{
	// RandomEngine では double で返るため、float に直す
	return static_cast<float>(RandomEngine::Tls().UniformReal(min, max));
}

//----------------------------------------------------------------------------
//! 経過時間を 0 にしてから、派生クラスの Respawn を呼ぶ
//----------------------------------------------------------------------------
void WorldParticles::RespawnParticle(int index)
{
	m_particles[index].m_ageSeconds = 0.0f;
	Respawn(index);
}

//----------------------------------------------------------------------------
//! シェーダー・バッファ・深度の設定を作る
//----------------------------------------------------------------------------
void WorldParticles::CreateGpuResources()
{
	ID3D11Device* device = Renderer::GetDevice();

	// CreateVertexShader では入力レイアウトも作るため、コンパイルの関数だけを使い、頂点シェーダーは自分で作る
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

	// 粒の値のバッファ。シェーダーでは StructuredBuffer で読む。毎フレーム書き込むため DYNAMIC にする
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

	// 深度の比べ方は Renderer と同じ LESS_EQUAL にし、書き込みだけを止める
	D3D11_DEPTH_STENCIL_DESC depthDesc = {};
	depthDesc.DepthEnable    = TRUE;
	depthDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
	depthDesc.DepthFunc      = D3D11_COMPARISON_LESS_EQUAL;
	depthDesc.StencilEnable  = FALSE;
	hr = device->CreateDepthStencilState(&depthDesc, m_depthTestOnlyState.GetAddressOf());
	assert(SUCCEEDED(hr));
}
