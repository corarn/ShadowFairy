#include "RingWeapon.h"
#include <algorithm>  // std::clamp
#include "Player.h"
#include "system/meshmanager.h"
#include "system/CStaticMeshRenderer.h"
#include "system/renderer.h"
#include "game/common/Units.h"
#include "system/CShader.h"          // ShaderManager から取り出すシェーダーの形
#include "game/common/ShaderKeys.h"  // 元に戻すシェーダーの名前 SHADER_3D_KEY

namespace
{
	constexpr float SPEED_PER_SECOND = 10.0f;
	constexpr float MODEL_SCALE      = 0.2f;  // cylinder.obj（直径2m）を 0.4m の輪にする
}

RingWeapon::RingWeapon(SceneBase* scene)
	: GameObject(scene)
{
}

void RingWeapon::Init()
{
	// PlayScene が MeshManager に預けたモデルを借りる
	m_meshRenderer = MeshManager::getRenderer<CStaticMeshRenderer>(MESH_KEY);

	// 位置はまだ決められない（SetPlayers は init の後）
	m_srt.scale = Vector3(MODEL_SCALE, MODEL_SCALE, MODEL_SCALE);
}

void RingWeapon::Update(uint64_t deltaTimeMicroseconds)
{
	UpdateMovement(deltaTimeMicroseconds);
	SetPosition(ComputePosition());
}

void RingWeapon::Draw(uint64_t deltaTimeMicroseconds)
{
	// 借りそこねたら描かない（落ちるより原因を追いやすい）
	if (m_meshRenderer == nullptr)
	{
		return;
	}

	ShaderManager::getShader<CShader>(RING_PBR_SHADER_KEY)->SetGPU();

	Matrix4x4 worldMatrix = m_srt.GetMatrix();

	Renderer::SetWorldMatrix(&worldMatrix);  // 自分がどこにいるかをGPUへ
	m_meshRenderer->Draw();

	ShaderManager::getShader<CShader>(SHADER_3D_KEY)->SetGPU();  // 戻さないと、このあとに描く物まで PBR のシェーダーで描かれる
}

void RingWeapon::Dispose()
{
}

void RingWeapon::SetPlayers(Player* left, Player* right)
{
	m_leftPlayer  = left;
	m_rightPlayer = right;
}

void RingWeapon::UpdateMovement(uint64_t deltaTimeMicroseconds)
{
	// 両端がないと動かせない（渡し忘れても落ちないように）
	if (m_leftPlayer == nullptr || m_rightPlayer == nullptr)
	{
		return;
	}

	const Vector3 leftPos  = m_leftPlayer->GetSRT().pos;
	const Vector3 rightPos = m_rightPlayer->GetSRT().pos;

	// プレイヤーが動くので毎フレーム計算する
	const float segmentLength = Vector3::Distance(leftPos, rightPos);

	// フレームの長さが変わっても同じ速さにする
	const float deltaTimeSeconds = deltaTimeMicroseconds / MICROSECONDS_PER_SECOND;
	m_distanceFromLeft += m_direction * SPEED_PER_SECOND * deltaTimeSeconds;

	if (m_direction > 0.0f && m_distanceFromLeft >= segmentLength)
	{
		// 右に着いた。はみ出しを戻して折り返す
		m_distanceFromLeft = segmentLength;
		m_direction        = -1.0f;
	}
	else if (m_direction < 0.0f && m_distanceFromLeft <= 0.0f)
	{
		// 左に着いた
		m_distanceFromLeft = 0.0f;
		m_direction        = 1.0f;
	}
	else
	{
		// 2体が急に近づいて線が縮んだときの保険
		m_distanceFromLeft = std::clamp(m_distanceFromLeft, 0.0f, segmentLength);
	}
}

Vector3 RingWeapon::ComputePosition() const
{
	// 両端がないうちは動かない
	if (m_leftPlayer == nullptr || m_rightPlayer == nullptr)
	{
		return GetSRT().pos;
	}

	const Vector3 leftPos  = m_leftPlayer->GetSRT().pos;
	const Vector3 rightPos = m_rightPlayer->GetSRT().pos;

	const float segmentLength = Vector3::Distance(leftPos, rightPos);

	// 重なっていると 0 で割ってしまう
	if (segmentLength <= 0.0f)
	{
		return leftPos;
	}

	// 距離を「左から何割か」に直して線の上の点を出す
	const float t = m_distanceFromLeft / segmentLength;
	return Vector3::Lerp(leftPos, rightPos, t);
}