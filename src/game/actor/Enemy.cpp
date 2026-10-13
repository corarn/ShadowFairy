#include "Enemy.h"
#include <cmath>      // std::atan2, std::sin, std::cos
#include <iostream>   // std::cout
#include "Player.h"
#include "RingWeapon.h"
#include "system/meshmanager.h"
#include "system/CStaticMeshRenderer.h"
#include "system/renderer.h"
#include "game/common/Units.h"

Enemy::Enemy(SceneBase* scene)
	: gameobject(scene)
	, hp(MAX_HP)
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
	switch (state)
	{
	case EnemyState::Alive:
		LookAtTarget();
		UpdateMove(deltatime);
		break;

	case EnemyState::Dying:
		// ノックバック
		break;
	}

	// 前にダメージを受けてからの時間を進める
	damageTimer += deltatime;
}

void Enemy::draw(uint64_t deltatime)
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

void Enemy::dispose()
{

}

void Enemy::SetPlayers(Player* left, Player* right)
{
	// 2体を覚えておく
	leftPlayer  = left;
	rightPlayer = right;
}

void Enemy::UpdateRingHit(bool isRingHitting)
{
	// 入った瞬間だけ（今は当たっている・1フレーム前は当たっていない）。折り返しで入り直したぶんは無敵時間ではじく
	if (isRingHitting && !wasRingHitting && damageTimer >= DAMAGE_INTERVAL_US)
	{
		hp.Damage(RingWeapon::DAMAGE);
		damageTimer = 0;
		std::cout << "敵にダメージ" << std::endl;

		if (hp.IsEmpty())
		{
			std::cout << "敵を倒した" << std::endl;
			state = EnemyState::Dying;
			Destroy();  // 消す印。実際は次のフレームで消える
		}
	}

	wasRingHitting = isRingHitting;  // 次のフレームの「1フレーム前」になる
}

Player* Enemy::FindNearestPlayer() const
{
	// 2体がそろうまでは選べない
	if (leftPlayer == nullptr || rightPlayer == nullptr)
	{
		return nullptr;
	}

	const Vector3 enemyPos = getSRT().pos;

	// 敵から左右のプレイヤーへの矢印。プレイヤーは浮いて上下しているだけなので、高さは見ない
	Vector3 toLeft  = leftPlayer ->getSRT().pos - enemyPos;
	Vector3 toRight = rightPlayer->getSRT().pos - enemyPos;
	toLeft.y  = 0.0f;
	toRight.y = 0.0f;

	if (toLeft.Length() <= toRight.Length())
	{
		return leftPlayer;
	}
	return rightPlayer;
}

void Enemy::LookAtTarget()
{
	// 追いかける相手がおらんかったら今のまま
	Player* target = FindNearestPlayer();
	if (target == nullptr)
	{
		return;
	}

	// 敵からプレイヤーへの矢印（読み込むと Z が裏返り、enemy.obj は +Z が正面になるので、この向きで角度を出す）
	Vector3 toTarget = target->getSRT().pos - getSRT().pos;
	toTarget.y = 0.0f;

	// 重なってるとき向きが決まらず暴れるから、今のまま
	if (toTarget.Length() < MIN_TARGET_DISTANCE)
	{
		return;
	}

	m_srt.rot.y = std::atan2(toTarget.x, toTarget.z);
}

void Enemy::UpdateMove(uint64_t deltatime)
{
	// 追う相手がいなければ止まる
	Player* target = FindNearestPlayer();
	if (target == nullptr)
	{
		return;
	}

	// 体どうしがくっつく距離まで来たら止まる
	Vector3 toTarget = target->getSRT().pos - getSRT().pos;
	toTarget.y = 0.0f;
	const float stopDistance = BODY_RADIUS + Player::BODY_RADIUS;
	if (toTarget.Length() <= stopDistance)
	{
		return;
	}

	// 今向いているほうへ進む（+Z が正面なので、角度 θ の前は (sinθ, 0, cosθ)）
	const Vector3 forward(std::sin(m_srt.rot.y), 0.0f, std::cos(m_srt.rot.y));
	const float deltaSeconds = deltatime / MICROSECONDS_PER_SEC;
	m_srt.pos += forward * MOVE_SPEED_PER_SEC * deltaSeconds;
}