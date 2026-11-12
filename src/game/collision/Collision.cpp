#include "Collision.h"
#include "game/actor/Player.h"
#include "game/actor/RingWeapon.h"
#include "game/actor/Enemy.h"
#include "game/common/FlatVector.h"

void SeparatePlayers(Player* left, Player* right)
{
	// 2体がそろうまでは何もしない
	if (left == nullptr || right == nullptr)
	{
		return;
	}

	const Vector3 leftPos  = left->GetSRT().pos;
	const Vector3 rightPos = right->GetSRT().pos;

	// right → left の向き。高さは見ない
	Vector3 awayFromRight = ComputeFlatVector(rightPos, leftPos);

	const float distance  = awayFromRight.Length();
	const float radiusSum = Player::BODY_RADIUS * 2.0f;
	const float overlap   = radiusSum - distance;

	if (overlap <= 0.0f)
	{
		return;  // 重なっていない
	}

	awayFromRight.Normalize();  // 同じ位置でも NaN にならず 0 が返るので壊れない

	// 半分ずつ離す。片方だけだと押し合いで必ず片方が勝つ
	const Vector3 halfPush = awayFromRight * (overlap * 0.5f);
	left->SetPosition(leftPos + halfPush);
	right->SetPosition(rightPos - halfPush);
}

bool IsRingHittingEnemy(RingWeapon* ringWeapon, Enemy* enemy)
{
	// どちらかがまだいなければ、当たっていないことにする
	if (ringWeapon == nullptr || enemy == nullptr)
	{
		return false;
	}

	const Vector3 ringWeaponPos = ringWeapon->GetSRT().pos;
	const Vector3 enemyPos      = enemy->GetSRT().pos;

	// 敵 → リングの向き。高さは見ない
	const Vector3 enemyToRing = ComputeFlatVector(enemyPos, ringWeaponPos);

	const float distance = enemyToRing.Length();

	const float radiusSum = RingWeapon::HIT_RADIUS + Enemy::BODY_RADIUS;

	if (distance <= radiusSum)
	{
		return true;
	}
	return false;
}


bool IsEnemyOverlappingPlayer(Enemy* enemy, Player* player)
{
	// どちらかがまだいなければ、重なっていないことにする
	if (enemy == nullptr || player == nullptr)
	{
		return false;
	}

	const Vector3 enemyPos  = enemy->GetSRT().pos;
	const Vector3 playerPos = player->GetSRT().pos;

	// 敵 → プレイヤーの向き。プレイヤーは浮いているので高さは見ない
	const Vector3 enemyToPlayer = ComputeFlatVector(enemyPos, playerPos);

	const float distance  = enemyToPlayer.Length();
	const float radiusSum = Enemy::BODY_RADIUS + Player::BODY_RADIUS;

	if (distance <= radiusSum)
	{
		return true;
	}
	return false;
}

bool IsPlayerInEnemyAttackRange(Enemy* enemy, Player* player)
{
	// どちらかがまだいなければ、届いていないことにする
	if (enemy == nullptr || player == nullptr)
	{
		return false;
	}

	const Vector3 enemyToPlayer = ComputeFlatVector(enemy->GetSRT().pos, player->GetSRT().pos);

	const float distance  = enemyToPlayer.Length();
	const float radiusSum = Enemy::ATTACK_RADIUS + Player::BODY_RADIUS;  // 体のはしが円に触れたら当たり

	if (distance <= radiusSum)
	{
		return true;
	}
	return false;
}