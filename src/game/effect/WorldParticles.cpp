#include "WorldParticles.h"
#include <cassert>
#include <cmath>                    // std::sin, std::cos, std::sqrt
#include <cstring>                  // std::memcpy
#include "system/renderer.h"
#include "system/dx11helper.h"
#include "system/utility.h"         // utility::CaliculateBillBoardMtx
#include "system/RandomEngine.h"

namespace
{
	constexpr const char* VERTEX_SHADER_PATH = "shader/worldParticlesVS.hlsl";
	constexpr const char* PIXEL_SHADER_PATH  = "shader/floatingLightsPS.hlsl";  // 画像に色を掛けるだけなので FloatingLights と同じものを使う

	// 四角形1つ = 三角形ストリップの頂点4つ
	constexpr UINT QUAD_VERTEX_COUNT = 4;
}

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

void WorldParticles::Draw(const Matrix4x4& viewMatrix)
{
	if (m_particles.empty())
	{
		return;
	}

	// ① 全部の粒の描く情報を並べる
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

	switch (m_blend)
	{
	case ParticleBlend::Additive:
		// 重なるほど明るく光って見える。足し算なので描く順番を並べ替えなくてよい
		Renderer::SetBlendState(BS_ADDITIVE);
		break;
	case ParticleBlend::AlphaBlend:
		// 奥から順に並べ替えていないので、重なった粒の前後が逆に見えることがある（花びらは薄く小さいので目立たない）
		Renderer::SetBlendState(BS_ALPHABLEND);
		break;
	}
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

void WorldParticles::Dispose()
{
	// ComPtr は消えるときに自動で手放すが、ここで早めに手放す
	m_depthTestOnlyState.Reset();
	m_instanceView.Reset();
	m_instanceBuffer.Reset();
	m_pixelShader.Reset();
	m_vertexShader.Reset();
}

void WorldParticles::CreateParticles(int count, const char* texturePath, ParticleBlend blend)
{
	m_blend = blend;
	m_particles.resize(count);
	m_instances.resize(count);

	const bool isTextureLoaded = m_texture.Load(texturePath);
	assert(isTextureLoaded);

	// バッファの大きさに粒の数を使うので、resize の後に呼ぶ
	CreateGpuResources();

	for (int index = 0; index < count; ++index)
	{
		RespawnParticle(index);

		// 最初だけ年齢をばらばらにする（そろって現れて消えないように）
		Particle& particle = m_particles[index];
		particle.m_ageSeconds = RandomRange(0.0f, particle.m_lifeSeconds);
		Move(index, 0.0f);
	}
}

WorldParticles::Particle& WorldParticles::GetParticle(int index)
{
	return m_particles[index];
}

int WorldParticles::GetParticleCount() const
{
	return static_cast<int>(m_particles.size());
}

Vector3 WorldParticles::RandomPointInCylinder(float centerX, float centerZ, float radius, float minHeight, float maxHeight)
{
	// 半径は平方根をとる（そのままだと、外側ほど円周が長いのに同じ数しか置かれず、真ん中に集まる）
	const float angleRadians = RandomRange(0.0f, 2.0f * PI);
	const float radiusRatio  = std::sqrt(RandomRange(0.0f, 1.0f));

	const float x = centerX + radius * radiusRatio * std::cos(angleRadians);
	const float y = RandomRange(minHeight, maxHeight);
	const float z = centerZ + radius * radiusRatio * std::sin(angleRadians);
	return Vector3(x, y, z);
}

float WorldParticles::RandomRange(float min, float max)
{
	// RandomEngine は double で返すので float に直す
	return static_cast<float>(RandomEngine::Tls().UniformReal(min, max));
}

void WorldParticles::RespawnParticle(int index)
{
	m_particles[index].m_ageSeconds = 0.0f;
	Respawn(index);
}

void WorldParticles::CreateGpuResources()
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
