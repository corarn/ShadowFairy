#include "Collision.h"
#include "game/actor/Player.h"

void SeparatePlayers(Player* left, Player* right)
{
	// 2体がそろっていないうちは何もしない
	if (left == nullptr || right == nullptr)
	{
		return;
	}

	const Vector3 leftPos  = left->getSRT().pos;
	const Vector3 rightPos = right->getSRT().pos;

	// right から left へ向かう矢印。left はこの向き、right は逆向きへ離す
	// 高さは見ない。浮いて上下しているだけで、地面の上のゲームだから
	Vector3 awayFromRight = leftPos - rightPos;
	awayFromRight.y = 0.0f;

	const float distance  = awayFromRight.Length();
	const float radiusSum = Player::BODY_RADIUS_M * 2.0f;
	const float overlap   = radiusSum - distance;

	// 0以下なら重なっていない
	if (overlap <= 0.0f)
	{
		return;
	}

	// 向きだけ使うので長さを1にそろえる
	// ぴったり同じ位置だと向きが決まらないが、Normalize は NaN にせず0を返すので壊れない
	awayFromRight.Normalize();

	// 半分ずつ離す。片方だけだと、押し合ったとき必ず片方が勝つ
	const Vector3 halfPush = awayFromRight * (overlap * 0.5f);
	left->setPosition(leftPos + halfPush);
	right->setPosition(rightPos - halfPush);
}