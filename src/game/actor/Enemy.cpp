#include "Enemy.h"
#include <algorithm>  // std::clamp
#include <cmath>      // std::atan2
#include "Player.h"
#include "system/meshmanager.h"
#include "system/CStaticMeshRenderer.h"
#include "system/renderer.h"
#include "game/common/Units.h"

Enemy::Enemy(SceneBase* scene)
	: gameobject(scene)
{

}

void Enemy::init()
{
	// PlayScene が MeshManager に預けたモデルを借りる
	meshRenderer = MeshManager::getRenderer<CStaticMeshRenderer>(MESH_KEY);

	m_srt.scale = Vector3(MODEL_SCALE, MODEL_SCALE, MODEL_SCALE);
}

void Enemy::update(uint64_t deltatime)
{
	UpdateTargetAngle();
	UpdateRotation(deltatime);
}

void Enemy::draw(uint64_t deltatime)
{
	if (meshRenderer == nullptr)
	{
		return;
	}

	Matrix4x4 worldMatrix = m_srt.GetMatrix();

	Renderer::SetWorldMatrix(&worldMatrix);  // 自分がどこにいるかをGPUへ
	meshRenderer->Draw();
}

void Enemy::dispose()
{

}

void Enemy::SetPlayers(Player* left, Player* right)
{
	// 2体を覚えておく
	leftFairy  = left;
	rightFairy = right;
}

Player* Enemy::FindNearestPlayer() const
{
	// 2体がそろうまでは選べない
	if (leftFairy == nullptr || rightFairy == nullptr)
	{
		return nullptr;
	}

	const Vector3 enemyPos = getSRT().pos;

	// 敵から左右の猫への矢印。猫は浮いて上下しているだけなので、高さは見ない
	Vector3 toLeft  = leftFairy ->getSRT().pos - enemyPos;
	Vector3 toRight = rightFairy->getSRT().pos - enemyPos;
	toLeft.y  = 0.0f;
	toRight.y = 0.0f;

	// 比べるだけなので2乗のままでいい（平方根を省ける）
	if (toLeft.LengthSquared() <= toRight.LengthSquared())
	{
		return leftFairy;
	}
	return rightFairy;
}

void Enemy::UpdateTargetAngle()
{
	// 追いかける相手がおらんかったら今のまま
	Player* target = FindNearestPlayer();
	if (target == nullptr)
	{
		return;
	}

	// 敵から猫への矢印（読み込むと Z が裏返り、enemy.obj は +Z が正面になるので、この向きで角度を出す）
	Vector3 toTarget = target->getSRT().pos - getSRT().pos;
	toTarget.y = 0.0f;

	// 重なってるとき向きが決まらず暴れるから、今のまま
	if (toTarget.LengthSquared() < MIN_TARGET_DISTANCE_M * MIN_TARGET_DISTANCE_M)
	{
		return;
	}

	targetAngleRad = std::atan2(toTarget.x, toTarget.z);
}

void Enemy::UpdateRotation(uint64_t deltatime)
{
	// 目標との差を -180〜180度に畳んで、近いほうへ回す（折り返し対策）
	float diff = targetAngleRad - m_srt.rot.y;
	while (diff > PI) { diff -= 2.0f * PI; }
	while (diff < -PI) { diff += 2.0f * PI; }

	// 1秒に回れる角度を超えないように止める（フレームの長さが変わっても同じ速さ）
	const float deltaSeconds = deltatime / MICROSECONDS_PER_SEC;
	const float maxStepRad   = RADIANS_PER_DEG * TURN_SPEED_DEG_PER_SEC * deltaSeconds;
	m_srt.rot.y += std::clamp(diff, -maxStepRad, maxStepRad);
}