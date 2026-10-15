#include "Hp.h"
#include <algorithm>  // std::max, std::clamp

Hp::Hp(int requestedMaxHp)
	: m_maxHp(std::max(requestedMaxHp, MIN_MAX_HP))
{
	m_hp = m_maxHp;  // 直した後の maxHp で満タンにする
}

void Hp::Damage(int amount)
{
	// マイナスのダメージでも maxHp を超えないよう、上下とも止める
	m_hp = std::clamp(m_hp - amount, 0, m_maxHp);
}

bool Hp::IsEmpty() const
{
	return m_hp <= 0;  // == 0 にしないのは、書き間違えでマイナスになったときの保険
}

float Hp::GetRatio() const
{
	// int 同士だと切り捨てで 0 になるので float で割る
	return static_cast<float>(m_hp) / static_cast<float>(m_maxHp);
}

void Hp::Refill()
{
	m_hp = m_maxHp;
}
