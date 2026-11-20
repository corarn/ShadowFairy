#pragma once
#include <cstdint>

// 同じ種（seed）からは、毎回同じ並びの数を出す。ステージの並びを毎回同じにするため
class SeededRandom
{
public:
	explicit SeededRandom(uint32_t seed);

	float NextFloat();                                // 0 以上 1 未満
	float NextRange(float minValue, float maxValue);

private:
	uint32_t NextBits();

	uint32_t m_state = 0;
};
