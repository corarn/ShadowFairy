#include "RingWeapon.h"
#include <algorithm>  // std::clamp
#include "Player.h"
#include "system/meshmanager.h"
#include "system/CStaticMeshRenderer.h"
#include "system/renderer.h"
#include "game/common/Units.h"

RingWeapon::RingWeapon(SceneBase* scene)
	: gameobject(scene)
{
}

void RingWeapon::init()
{
	// PlayScene が MeshManager に預けたモデルを借りる
	meshRenderer = MeshManager::getRenderer<CStaticMeshRenderer>(MESH_KEY);

	// 位置はまだ決められない（SetPlayers は init の後）
	m_srt.scale = Vector3(MODEL_SCALE, MODEL_SCALE, MODEL_SCALE);
}

void RingWeapon::update(uint64_t deltatime)
{
	UpdateMovement(deltatime);
	setPosition(ComputePosition());
}

void RingWeapon::draw(uint64_t deltatime)
{
	// 借りそこねたら描かない（落ちるより原因を追いやすい）
	if (meshRenderer == nullptr)
	{
		return;
	}

	Matrix4x4 worldMatrix = m_srt.GetMatrix();

	Renderer::SetWorldMatrix(&worldMatrix);  // 自分がどこにいるかをGPUへ
	meshRenderer->Draw();
}

void RingWeapon::dispose()
{
}

void RingWeapon::SetPlayers(Player* left, Player* right)
{
	leftPlayer  = left;
	rightPlayer = right;
}

void RingWeapon::UpdateMovement(uint64_t deltatime)
{
	// 両端がないと動かせない（渡し忘れても落ちないように）
	if (leftPlayer == nullptr || rightPlayer == nullptr)
	{
		return;
	}

	const Vector3 leftPos = leftPlayer->getSRT().pos;
	const Vector3 rightPos = rightPlayer->getSRT().pos;

	// プレイヤーが動くので毎フレーム計算する
	const float segmentLength = Vector3::Distance(leftPos, rightPos);

	// フレームの長さが変わっても同じ速さにする
	const float deltaSeconds = deltatime / MICROSECONDS_PER_SEC;
	distanceFromLeft += direction * SPEED_PER_SEC * deltaSeconds;

	if (direction > 0.0f && distanceFromLeft >= segmentLength)
	{
		// 右に着いた。はみ出しを戻して折り返す
		distanceFromLeft = segmentLength;
		direction = -1.0f;
	}
	else if (direction < 0.0f && distanceFromLeft <= 0.0f)
	{
		// 左に着いた
		distanceFromLeft = 0.0f;
		direction = 1.0f;
	}
	else
	{
		// 2体が急に近づいて線が縮んだときの保険
		distanceFromLeft = std::clamp(distanceFromLeft, 0.0f, segmentLength);
	}
}

Vector3 RingWeapon::ComputePosition() const
{
	// 両端がないうちは動かない
	if (leftPlayer == nullptr || rightPlayer == nullptr)
	{
		return getSRT().pos;
	}

	const Vector3 leftPos  = leftPlayer->getSRT().pos;
	const Vector3 rightPos = rightPlayer->getSRT().pos;

	const float segmentLength = Vector3::Distance(leftPos, rightPos);

	// 重なっていると 0 で割ってしまう
	if (segmentLength <= 0.0f)
	{
		return leftPos;
	}

	// 距離を「左から何割か」に直して線の上の点を出す
	const float t = distanceFromLeft / segmentLength;
	return Vector3::Lerp(leftPos, rightPos, t);
}