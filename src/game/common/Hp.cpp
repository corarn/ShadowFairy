#include "Hp.h"
#include <algorithm>  // std::max, std::clamp を使うため

Hp::Hp(int requestedMaxHp)
	: maxHp(std::max(requestedMaxHp, MIN_MAX_HP))
{
	// 直した後の maxHp で満タンにする
	hp = maxHp;
}

void Hp::Damage(int amount)
{
	// 下は 0、上は maxHp で止める。マイナスのダメージが来ても maxHp を超えないように
	hp = std::clamp(hp - amount, 0, maxHp);
}

bool Hp::IsEmpty() const
{
	// == 0 にしないのは、クラスの中の関数が書き間違えてマイナスにしたときの保険
	return hp <= 0;
}

float Hp::GetRatio() const
{
	// int 同士で割ると切り捨てで 0 になるので、float にしてから割る
	return static_cast<float>(hp) / static_cast<float>(maxHp);
}

void Hp::Refill()
{
	hp = maxHp;
}
