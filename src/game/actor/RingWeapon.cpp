//----------------------------------------------------------------------------
//! @file  RingWeapon.cpp
//! @brief 2体のプレイヤーを結ぶ線の上を往復する武器 RingWeapon の実装
//----------------------------------------------------------------------------
#include "RingWeapon.h"
#include <algorithm>
#include "Player.h"
#include "system/meshmanager.h"
#include "system/renderer.h"
#include "game/common/Units.h"
#include "system/CShader.h"
#include "game/common/ShaderKeys.h"

namespace
{
	//============================================================================
	//! @name 進む速さと大きさ
	//============================================================================
	//!@{

	constexpr float SPEED_PER_SECOND = 10.0f;    //!< 線の上を進む速さ（メートル毎秒）。プレイヤーより速い
	constexpr float MODEL_SCALE      = 0.2f;     //!< cylinder.obj（直径 2 メートル）を、直径 0.4 メートルの輪にする

	//!@}

}    // namespace

//----------------------------------------------------------------------------
//! 所有者のシーンを指定した生成
//----------------------------------------------------------------------------
RingWeapon::RingWeapon(SceneBase* scene)
	: GameObject(scene)
{
}

//----------------------------------------------------------------------------
//! モデルを取り出し、大きさを決める
//----------------------------------------------------------------------------
void RingWeapon::Init()
{
	// シーンで MeshManager に登録したモデルを取り出す
	m_meshRenderer = MeshManager::getRenderer<CMeshRenderer>(MESH_KEY);

	// SetPlayers は Init の後に呼ばれるため、位置はここではまだ決められない
	m_srt.scale = Vector3(MODEL_SCALE, MODEL_SCALE, MODEL_SCALE);
}

//----------------------------------------------------------------------------
//! 線の上を進み、端に着いたら折り返す
//----------------------------------------------------------------------------
void RingWeapon::Update(uint64_t deltaTimeMicroseconds)
{
	UpdateMovement(deltaTimeMicroseconds);
	SetPosition(ComputePosition());
}

//----------------------------------------------------------------------------
//! PBR のシェーダーで描く
//----------------------------------------------------------------------------
void RingWeapon::Draw(uint64_t deltaTimeMicroseconds)
{
	// モデルを取り出せなかったときは描かない。プログラムが止まるより、原因を調べやすい
	if (m_meshRenderer == nullptr)
	{
		return;
	}

	ShaderManager::getShader<CShader>(RING_PBR_SHADER_KEY)->SetGPU();

	Matrix4x4 worldMatrix = m_srt.GetMatrix();

	Renderer::SetWorldMatrix(&worldMatrix);
	m_meshRenderer->Draw();

	// 元のシェーダーに戻さないと、この後に描く物まで PBR のシェーダーで描かれる
	ShaderManager::getShader<CShader>(SHADER_3D_KEY)->SetGPU();
}

//----------------------------------------------------------------------------
//! 何もしない。モデルの持ち主は MeshManager
//----------------------------------------------------------------------------
void RingWeapon::Dispose()
{
}

//----------------------------------------------------------------------------
//! 往復の両端になる2体を指定する
//----------------------------------------------------------------------------
void RingWeapon::SetPlayers(Player* left, Player* right)
{
	m_leftPlayer  = left;
	m_rightPlayer = right;
}

//----------------------------------------------------------------------------
//! 線の上を進み、端に着いたら折り返す
//----------------------------------------------------------------------------
void RingWeapon::UpdateMovement(uint64_t deltaTimeMicroseconds)
{
	// 両端を指定し忘れても止まらないように、両端がそろうまでは動かさない
	if (m_leftPlayer == nullptr || m_rightPlayer == nullptr)
	{
		return;
	}

	const Vector3 leftPos  = m_leftPlayer->GetSRT().pos;
	const Vector3 rightPos = m_rightPlayer->GetSRT().pos;

	// プレイヤーが動くため、線の長さは毎フレーム計算する
	const float segmentLength = Vector3::Distance(leftPos, rightPos);

	const float deltaTimeSeconds = deltaTimeMicroseconds / MICROSECONDS_PER_SECOND;
	m_distanceFromLeft += m_direction * SPEED_PER_SECOND * deltaTimeSeconds;

	if (m_direction > 0.0f && m_distanceFromLeft >= segmentLength)
	{
		// 右の端に着いたら、はみ出したぶんを戻して折り返す
		m_distanceFromLeft = segmentLength;
		m_direction        = -1.0f;
	}
	else if (m_direction < 0.0f && m_distanceFromLeft <= 0.0f)
	{
		// 左の端に着いたら、はみ出したぶんを戻して折り返す
		m_distanceFromLeft = 0.0f;
		m_direction        = 1.0f;
	}
	else
	{
		// 2体が急に近づいて線が縮むと、端に着く前でも線の外に出るため、線の中に戻す
		m_distanceFromLeft = std::clamp(m_distanceFromLeft, 0.0f, segmentLength);
	}
}

//----------------------------------------------------------------------------
//! 左のプレイヤーからの距離を、線の上の座標に直す
//----------------------------------------------------------------------------
Vector3 RingWeapon::ComputePosition() const
{
	if (m_leftPlayer == nullptr || m_rightPlayer == nullptr)
	{
		return GetSRT().pos;
	}

	const Vector3 leftPos  = m_leftPlayer->GetSRT().pos;
	const Vector3 rightPos = m_rightPlayer->GetSRT().pos;

	const float segmentLength = Vector3::Distance(leftPos, rightPos);

	// 2体が重なっていると、線の長さが 0 で、0 で割ることになる
	if (segmentLength <= 0.0f)
	{
		return leftPos;
	}

	// 距離を、線の長さに対する割合に直して、線の上の点を出す
	const float t = m_distanceFromLeft / segmentLength;    // 0 で左のプレイヤー、1 で右のプレイヤー
	return Vector3::Lerp(leftPos, rightPos, t);
}
