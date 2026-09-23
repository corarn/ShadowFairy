#include "RingWeapon.h"
#include "Player.h"
#include "system/meshmanager.h"
#include "system/CStaticMeshRenderer.h"
#include "system/renderer.h"
#include <algorithm>  // std::clamp を使うため

namespace
{
	// delta はマイクロ秒でわたってくるので、秒に直すために割る
	constexpr float MICROSECONDS_PER_SEC = 1000000.0f;
}

void RingWeapon::init()
{
	// PlayScene が MeshManager に預けたモデルを借りる
	meshRenderer = MeshManager::getRenderer<CStaticMeshRenderer>(MESH_KEY);

	// ここで位置は決められない。leftFaily / rightFaily はまだ渡されていない
	// (addGameObject が init を呼んだあと、シーンが SetPlayers を呼ぶ)
	
	m_srt.scale = Vector3(MODEL_SCALE, MODEL_SCALE, MODEL_SCALE);
}

void RingWeapon::update(uint64_t deltatime)
{
	UpdateMovement(deltatime);
	setPosition(ComputePosition());
}

void RingWeapon::draw(uint64_t deltatime)
{
	// 借りそこねていたら描かない。落ちるより、出ないほうが原因を追いやすい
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
	leftFairy  = left;
	rightFairy = right;
}

void RingWeapon::UpdateMovement(uint64_t deltatime)
{
	// 両端がそろっていなければ動かせない。渡し忘れても落ちないようにしておく
	if (leftFairy == nullptr || rightFairy == nullptr)
	{
		return;
	}

	const Vector3 leftPos = leftFairy->getSRT().pos;
	const Vector3 rightPos = rightFairy->getSRT().pos;

	// 毎フレーム計算する。妖精が動くので、覚えておくと古くなる
	const float segmentLength = Vector3::Distance(leftPos, rightPos);

	// フレームの長さが変わっても同じ速さで進むよう、経過した時間を掛ける
	const float deltaSeconds = deltatime / MICROSECONDS_PER_SEC;
	distanceFromLeft += direction * SPEED_PER_SEC * deltaSeconds;

	if (direction > 0.0f && distanceFromLeft >= segmentLength)
	{
		// 右の妖精に着いた。はみ出した分を戻してから向きを反転する。
		distanceFromLeft = segmentLength;
		direction = -1.0f;
	}
	else if (direction < 0.0f && distanceFromLeft <= 0.0f)
	{
		// 左の妖精に着いた
		distanceFromLeft = 0.0f;
		direction = 1.0f;
	}
	else
	{
		// 2体が急に近づいて線が縮んだ時の保険。リングの線を外に出さない
		distanceFromLeft = std::clamp(distanceFromLeft, 0.0f, segmentLength);
	}
}

Vector3 RingWeapon::ComputePosition() const
{
	// 両端がないうちは今の位置に留める
	if (leftFairy == nullptr || rightFairy == nullptr)
	{
		return getSRT().pos;
	}

	const Vector3 leftPos  = leftFairy->getSRT().pos;
	const Vector3 rightPos = rightFairy->getSRT().pos;

	const float segmentLength = Vector3::Distance(leftPos, rightPos);

	// 2体が完全に重なっていると、下で ０ で割ることになる
	if (segmentLength <= 0.0f)
	{
		return leftPos;
	}

	// 距離を「左から何割の位置か」に直してから、線の上の点を求める
	const float t = distanceFromLeft / segmentLength;
	return Vector3::Lerp(leftPos, rightPos, t);
}