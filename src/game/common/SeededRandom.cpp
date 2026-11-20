#include "SeededRandom.h"

namespace
{
	// xorshift（ビットをずらして混ぜるだけの、軽い作り方）で決まっている、ずらす量
	constexpr uint32_t XORSHIFT_LEFT_FIRST  = 13;
	constexpr uint32_t XORSHIFT_RIGHT       = 17;
	constexpr uint32_t XORSHIFT_LEFT_SECOND = 5;

	// 0〜1 の小数にするとき。float が正確に表せる上位 24bit だけを使い、2 の 24 乗で割る
	constexpr uint32_t FLOAT_BITS_SHIFT = 8;
	constexpr float    TO_ZERO_ONE      = 1.0f / 16777216.0f;

	constexpr uint32_t FALLBACK_SEED = 20261113;  // 種が 0 だと、ずっと 0 しか出ないので代わりに使う
}

SeededRandom::SeededRandom(uint32_t seed)
	: m_state(seed)
{
	if (m_state == 0)
	{
		m_state = FALLBACK_SEED;
	}
}

float SeededRandom::NextFloat()
{
	return static_cast<float>(NextBits() >> FLOAT_BITS_SHIFT) * TO_ZERO_ONE;
}

float SeededRandom::NextRange(float minValue, float maxValue)
{
	return minValue + (maxValue - minValue) * NextFloat();
}

uint32_t SeededRandom::NextBits()
{
	m_state ^= m_state << XORSHIFT_LEFT_FIRST;
	m_state ^= m_state >> XORSHIFT_RIGHT;
	m_state ^= m_state << XORSHIFT_LEFT_SECOND;
	return m_state;
}
