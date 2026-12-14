//----------------------------------------------------------------------------
//! @file  HpBarMotion.cpp
//! @brief HP バーに見せる長さを動かすクラス HpBarMotion の実装
//----------------------------------------------------------------------------
#include "HpBarMotion.h"
#include "game/common/Units.h"
#include <cmath>

namespace
{
	//============================================================================
	//! @name 赤と白の動き方
	//============================================================================
	//!@{

	//! ダメージを受けてから、白を止めておく時間（0.4 秒）
	constexpr uint64_t CHIP_HOLD_DURATION_MICROSECONDS = 400 * MICROSECONDS_PER_MILLISECOND;

	constexpr float    SHOWN_FOLLOW_PER_SECOND         = 25.0f;    //!< 赤が追いつく速さ。大きいほど速い
	constexpr float    CHIP_FOLLOW_PER_SECOND          = 5.0f;     //!< 白が縮む速さ。大きいほど速い

	//!@}

}    // namespace

//----------------------------------------------------------------------------
//! 1フレームぶん、赤と白の長さを本当の HP に近づける
//----------------------------------------------------------------------------
void HpBarMotion::Update(float hpRatio, uint64_t deltaTimeMicroseconds)
{
	const float deltaTimeSeconds = deltaTimeMicroseconds / MICROSECONDS_PER_SECOND;

	// 赤はすばやく本当の HP に近づける
	// exp で、このフレームで差を残す割合を出すと、フレームの長さが変わっても同じ速さで近づく
	const float shownKeepRatio = std::exp(-SHOWN_FOLLOW_PER_SECOND * deltaTimeSeconds);    // 0〜1。フレームが長いほど小さい
	m_shownRatio = hpRatio + (m_shownRatio - hpRatio) * shownKeepRatio;

	// 白を止めている間は、残りの時間を減らすだけ
	if (m_chipHoldRemainingMicroseconds > 0)
	{
		// uint64_t で 0 より下まで引くと巨大な数になるため、先に比べる
		if (deltaTimeMicroseconds >= m_chipHoldRemainingMicroseconds)
		{
			m_chipHoldRemainingMicroseconds = 0;
		}
		else
		{
			m_chipHoldRemainingMicroseconds -= deltaTimeMicroseconds;
		}
		return;
	}

	// 止め終わったら、白をゆっくり赤に近づける
	const float chipKeepRatio = std::exp(-CHIP_FOLLOW_PER_SECOND * deltaTimeSeconds);    // 赤より 1 に近く、ゆっくり縮む
	m_chipRatio = m_shownRatio + (m_chipRatio - m_shownRatio) * chipKeepRatio;
}

//----------------------------------------------------------------------------
//! ダメージを受けた瞬間に呼び、白をしばらく止める
//----------------------------------------------------------------------------
void HpBarMotion::StartChipHold()
{
	m_chipHoldRemainingMicroseconds = CHIP_HOLD_DURATION_MICROSECONDS;
}

//----------------------------------------------------------------------------
//! 赤の長さ
//----------------------------------------------------------------------------
float HpBarMotion::GetShownRatio() const
{
	return m_shownRatio;
}

//----------------------------------------------------------------------------
//! 白の長さ
//----------------------------------------------------------------------------
float HpBarMotion::GetChipRatio() const
{
	return m_chipRatio;
}
