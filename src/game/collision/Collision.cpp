//----------------------------------------------------------------------------
//! @file  Collision.cpp
//! @brief プレイヤー・リング・敵の当たり判定をする関数の実装
//----------------------------------------------------------------------------
#include "Collision.h"
#include "game/actor/Player.h"
#include "game/actor/RingWeapon.h"
#include "game/actor/Enemy.h"
#include "game/common/FlatVector.h"

//----------------------------------------------------------------------------
//! めり込んだぶんを半分ずつ離す。プレイヤーが動いた後・カメラの前に呼ぶ
//----------------------------------------------------------------------------
void SeparatePlayers(Player* left, Player* right)
{
	// 2体がそろうまでは何もしない
	if (left == nullptr || right == nullptr)
	{
		return;
	}

	const Vector3 leftPos  = left->GetSRT().pos;
	const Vector3 rightPos = right->GetSRT().pos;

	Vector3 awayFromRight = ComputeFlatVector(rightPos, leftPos);

	const float distance  = awayFromRight.Length();
	const float radiusSum = Player::BODY_RADIUS * 2.0f;
	const float overlap   = radiusSum - distance;    // めり込んだ長さ（メートル）。0 以下なら離れている

	if (overlap <= 0.0f)
	{
		return;
	}

	// 2体が同じ位置で長さが 0 でも、Normalize は NaN ではなく 0 を返すため、そのまま呼べる
	awayFromRight.Normalize();

	// 片方だけを押し戻すと、押し合いで必ず片方が勝つため、半分ずつ離す
	const Vector3 halfPush = awayFromRight * (overlap * 0.5f);
	left->SetPosition(leftPos + halfPush);
	right->SetPosition(rightPos - halfPush);
}

//----------------------------------------------------------------------------
//! リングが敵に触れていたら true（高さは見ない）。HP は減らさない
//----------------------------------------------------------------------------
bool IsRingHittingEnemy(RingWeapon* ringWeapon, Enemy* enemy)
{
	// どちらかがまだいなければ、当たっていないことにする
	if (ringWeapon == nullptr || enemy == nullptr)
	{
		return false;
	}

	const Vector3 ringWeaponPos = ringWeapon->GetSRT().pos;
	const Vector3 enemyPos      = enemy->GetSRT().pos;

	const Vector3 enemyToRing = ComputeFlatVector(enemyPos, ringWeaponPos);

	const float distance = enemyToRing.Length();

	const float radiusSum = RingWeapon::HIT_RADIUS + Enemy::BODY_RADIUS;

	if (distance <= radiusSum)
	{
		return true;
	}
	return false;
}


//----------------------------------------------------------------------------
//! 敵が player にすり抜けたまま重なっていたら true（高さは見ない）。HP は減らさない
//----------------------------------------------------------------------------
bool IsEnemyOverlappingPlayer(Enemy* enemy, Player* player)
{
	// どちらかがまだいなければ、重なっていないことにする
	if (enemy == nullptr || player == nullptr)
	{
		return false;
	}

	const Vector3 enemyPos  = enemy->GetSRT().pos;
	const Vector3 playerPos = player->GetSRT().pos;

	// プレイヤーは浮いているため、高さを除いた距離で比べる
	const Vector3 enemyToPlayer = ComputeFlatVector(enemyPos, playerPos);

	const float distance  = enemyToPlayer.Length();
	const float radiusSum = Enemy::BODY_RADIUS + Player::BODY_RADIUS;

	if (distance <= radiusSum)
	{
		return true;
	}
	return false;
}

//----------------------------------------------------------------------------
//! 敵の攻撃の円に player の体が触れていたら true（高さは見ない）。HP は減らさない
//----------------------------------------------------------------------------
bool IsPlayerInEnemyAttackRange(Enemy* enemy, Player* player)
{
	// どちらかがまだいなければ、届いていないことにする
	if (enemy == nullptr || player == nullptr)
	{
		return false;
	}

	const Vector3 enemyToPlayer = ComputeFlatVector(enemy->GetSRT().pos, player->GetSRT().pos);

	const float distance  = enemyToPlayer.Length();
	// プレイヤーの中心ではなく、体のはしが攻撃の円に触れたら当たりにする
	const float radiusSum = Enemy::ATTACK_RADIUS + Player::BODY_RADIUS;

	if (distance <= radiusSum)
	{
		return true;
	}
	return false;
}