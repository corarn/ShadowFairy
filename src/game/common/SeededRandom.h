//----------------------------------------------------------------------------
//! @file  SeededRandom.h
//! @brief 種から決まった並びの乱数を作るクラス SeededRandom の宣言
//----------------------------------------------------------------------------
#pragma once

#include <cstdint>    // 値メンバーの型 uint32_t

//============================================================================
//! 同じ種（seed）からは、毎回同じ並びの数を作るクラス
//! @detail ステージの並びを、起動するたびに同じにするために使います。
//!         作り方は xorshift です。ビットをずらして混ぜるだけなので軽く計算できます。
//============================================================================
class SeededRandom
{
public:
	//  種を指定した生成
	//! @param [in] seed 乱数の種。0 は FALLBACK_SEED に置き換える
	explicit SeededRandom(uint32_t seed);

	//  次の 0 以上 1 未満の小数
	float NextFloat();

	//  次の minValue 以上 maxValue 未満の小数
	//! @param  [in] minValue 範囲の下限
	//! @param  [in] maxValue 範囲の上限。この値は出ない
	//! @return minValue 以上 maxValue 未満の小数
	float NextRange(float minValue, float maxValue);

private:
	//  xorshift で m_state を進める
	//! @return 進めた後の m_state
	uint32_t NextBits();

	uint32_t m_state = 0;    //!< 最後に作った数。次の数はこの値から作る
};
