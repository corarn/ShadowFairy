#include "HpBarMotion.h"
#include "game/common/Units.h"
#include <cmath>  // std::exp

namespace
{
	constexpr uint64_t CHIP_HOLD_DURATION_MICROSECONDS = 400 * MICROSECONDS_PER_MILLISECOND;  // 白を止めておく時間
	constexpr float    SHOWN_FOLLOW_PER_SECOND         = 25.0f;                               // 赤が追いつく速さ。大きいほど速い
	constexpr float    CHIP_FOLLOW_PER_SECOND          = 5.0f;                                // 白が縮む速さ
}

void HpBarMotion::Update(float hpRatio, uint64_t deltaTimeMicroseconds)
{
	const float deltaTimeSeconds = deltaTimeMicroseconds / MICROSECONDS_PER_SECOND;

	// 赤はすばやく本当の HP に近づける
	const float shownKeepRatio = std::exp(-SHOWN_FOLLOW_PER_SECOND * deltaTimeSeconds);  // このフレームで差を残す割合
	m_shownRatio = hpRatio + (m_shownRatio - hpRatio) * shownKeepRatio;

	// 白を止めているあいだは、残りの時間を減らすだけ
	if (m_chipHoldRemainingMicroseconds > 0)
	{
		// uint64_t は 0 より下まで引くと巨大な数になるので、先に比べる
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
	const float chipKeepRatio = std::exp(-CHIP_FOLLOW_PER_SECOND * deltaTimeSeconds);  // このフレームで差を残す割合
	m_chipRatio = m_shownRatio + (m_chipRatio - m_shownRatio) * chipKeepRatio;
}

void HpBarMotion::StartChipHold()
{
	m_chipHoldRemainingMicroseconds = CHIP_HOLD_DURATION_MICROSECONDS;
}

float HpBarMotion::GetShownRatio() const
{
	return m_shownRatio;
}

float HpBarMotion::GetChipRatio() const
{
	return m_chipRatio;
}
