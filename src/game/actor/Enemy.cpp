#include "Enemy.h"
#include <cmath>      // std::atan2, std::sin, std::cos
#include <iostream>   // std::cout
#include "Player.h"
#include "RingWeapon.h"
#include "system/meshmanager.h"
#include "system/CStaticMeshRenderer.h"
#include "system/renderer.h"
#include "game/common/Units.h"
#include "game/collision/Collision.h"

Enemy::Enemy(SceneBase* scene)
	: gameobject(scene)
	, m_hp(MAX_HP)
{

}

void Enemy::init()
{
	// PlayScene が MeshManager に預けたモデルを借りる
	m_meshRenderer  = MeshManager::getRenderer<CStaticMeshRenderer>(MESH_KEY);

	m_srt.scale = Vector3(MODEL_SCALE, MODEL_SCALE, MODEL_SCALE);
	m_srt.rot.x = RADIANS_PER_DEG * MODEL_PITCH_DEG;
}

void Enemy::update(uint64_t deltatime)
{
	switch (m_state)
	{
	case EnemyState::Alive:
		UpdateAttackPhase(deltatime);
		break;

	case EnemyState::Dying:
		// ノックバック
		break;
	}

	// 前にダメージを受けてからの時間を進める
	m_damageTimer += deltatime;
}

void Enemy::draw(uint64_t deltatime)
{
	// 借りそこねたら描かない（落ちるより原因を追いやすい）
	if (m_meshRenderer == nullptr)
	{
		return;
	}
	// 見た目だけ回す。m_srt は進む向きにも使うので、コピーを回す
	SRT drawSrt = m_srt;                                         // コピーを作る
	drawSrt.rot.y += RADIANS_PER_DEG * MODEL_FACING_OFFSET_DEG;  // コピーだけ 180° 回す

	Matrix4x4 worldMatrix = drawSrt.GetMatrix();                 // コピーから行列を作る
	Renderer::SetWorldMatrix(&worldMatrix);                      // それをGPUへ
	m_meshRenderer->Draw();                                      // 描く
}

void Enemy::dispose()
{

}

void Enemy::SetPlayers(Player* left, Player* right)
{
	// 2体を覚えておく
	m_leftPlayer  = left;
	m_rightPlayer = right;
}

void Enemy::UpdateRingHit(bool isRingHitting)
{
	// 入った瞬間だけ（今は当たっている・1フレーム前は当たっていない）。折り返しで入り直したぶんは無敵時間ではじく
	if (isRingHitting && !m_wasRingHitting && m_damageTimer >= DAMAGE_INTERVAL_US)
	{
		m_hp.Damage(RingWeapon::DAMAGE);
		m_damageTimer = 0;
		std::cout << "敵にダメージ" << std::endl;

		if (m_hp.IsEmpty())
		{
			std::cout << "敵を倒した" << std::endl;
			m_state = EnemyState::Dying;
			Destroy();  // 消す印。実際は次のフレームで消える
		}
	}

	m_wasRingHitting = isRingHitting;  // 次のフレームの「1フレーム前」になる
}

Player* Enemy::FindNearestPlayer() const
{
	// 2体がそろうまでは選べない
	if (m_leftPlayer == nullptr || m_rightPlayer == nullptr)
	{
		return nullptr;
	}

	const Vector3 enemyPos = getSRT().pos;

	// 敵から左右のプレイヤーへの矢印。プレイヤーは浮いて上下しているだけなので、高さは見ない
	Vector3 toLeft  = m_leftPlayer ->getSRT().pos - enemyPos;
	Vector3 toRight = m_rightPlayer->getSRT().pos - enemyPos;
	toLeft.y  = 0.0f;
	toRight.y = 0.0f;

	if (toLeft.Length() <= toRight.Length())
	{
		return m_leftPlayer;
	}
	return m_rightPlayer;
}

void Enemy::LookAtTarget()
{
	// 追いかける相手がおらんかったら今のまま
	Player* target = FindNearestPlayer();
	if (target == nullptr)
	{
		return;
	}

	// 敵からプレイヤーへの矢印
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

void Enemy::UpdateAttackPhase(uint64_t deltatime)
{
	m_attackPhaseTimerMicroseconds += deltatime;

	switch (m_attackPhase)
	{
	case EnemyAI::Chase:
		LookAtTarget();
		UpdateMove(deltatime);
		if (IsOverlappingAnyPlayer())
		{
			ChangeAttackPhase(EnemyAI::Windup);
		}
		break;

	case EnemyAI::Windup:
		// 止まって溜める
		if (m_attackPhaseTimerMicroseconds >= WINDUP_DURATION_US)
		{
			ChangeAttackPhase(EnemyAI::Active);
		}
		break;

	case EnemyAI::Active:
		// 当たり判定が出ているあいだに入ってきても当たる。1回の攻撃で１回だけ
		if (!m_isAttackLanded && IsOverlappingAnyPlayer())
		{
			Player::DamageSharedHp(ATTACK_DAMAGE);
			m_isAttackLanded = true;
			std::cout << "プレイヤーにダメージ" << std::endl;
		}
		if (m_attackPhaseTimerMicroseconds >= ACTIVE_DURATION_US)
		{
			ChangeAttackPhase(EnemyAI::Cooldown);
		}
		break;

	case EnemyAI::Cooldown:
		if (m_attackPhaseTimerMicroseconds >= COOLDOWN_DURATION_US)
		{
			ChangeAttackPhase(EnemyAI::Chase);
		}
		break;
	}
}

void Enemy::ChangeAttackPhase(EnemyAI nextPhase)
{
	m_attackPhase = nextPhase;
	m_attackPhaseTimerMicroseconds = 0;
	m_isAttackLanded = false;

	// 0=Chase 1=Windup 2=Active 3=Cooldown
	std::cout << "攻撃の段階：" << static_cast<int>(nextPhase) << std::endl;
}

bool Enemy::IsOverlappingAnyPlayer()
{
	const bool isOverlappingLeft  = IsEnemyOverlappingPlayer(this, m_leftPlayer);
	const bool isOverlappingRight = IsEnemyOverlappingPlayer(this, m_rightPlayer);
	return isOverlappingLeft || isOverlappingRight;
}