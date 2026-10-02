#include "Hp.h"
#include <algorithm>  // std::max, std::clamp

Hp::Hp(int requestedMaxHp)
	: maxHp(std::max(requestedMaxHp, MIN_MAX_HP))
{
	hp = maxHp;  // 直した後の maxHp で満タンにする
}

void Hp::Damage(int amount)
{
	// マイナスのダメージでも maxHp を超えないよう、上下とも止める
	hp = std::clamp(hp - amount, 0, maxHp);
}

bool Hp::IsEmpty() const
{
	return hp <= 0;  // == 0 にしないのは、書き間違えでマイナスになったときの保険
}

float Hp::GetRatio() const
{
	// int 同士だと切り捨てで 0 になるので float で割る
	return static_cast<float>(hp) / static_cast<float>(maxHp);
}

void Hp::Refill()
{
	hp = maxHp;
}
