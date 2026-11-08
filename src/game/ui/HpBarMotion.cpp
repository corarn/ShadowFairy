#include "HpBarMotion.h"
#include "game/common/Units.h"

namespace
{
	constexpr uint64_t CHIP_HOLD_DURATION_MICROSECONDS = 400 * MICROSECONDS_PER_MILLISECOND;  // 白を止めておく時間（カストロさんと同じ 0.4 秒）
}

void HpBarMotion::Update(float hpRatio, uint64_t deltaTimeMicroseconds)
{
	m_shownRatio = hpRatio;  // 赤はすぐに本当の HP にそろえる（ステップ2でなめらかにする）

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

	m_chipRatio = m_shownRatio;  // 止め終わったら、白を赤にそろえる（ステップ2でゆっくり縮める）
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
