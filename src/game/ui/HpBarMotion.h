#pragma once
#include <cstdint>

// HP バーに見せる値。減ったぶんを白く残して、少し待ってから縮める（カストロさんの GameFeeling の HealthBar と同じしくみ）
// 本当の HP は Hp が持つ。ここは見せ方だけ
class HpBarMotion
{
public:
	void Update(float hpRatio, uint64_t deltaTimeMicroseconds);  // 毎フレーム。今の HP の割合をもらう
	void StartChipHold();                                        // ダメージを受けた瞬間に呼ぶ。白をしばらく止める

	float GetShownRatio() const;  // 赤の長さ（0.0 〜 1.0）
	float GetChipRatio() const;   // 白の長さ（0.0 〜 1.0）

private:
	float    m_shownRatio                    = 1.0f;  // 赤
	float    m_chipRatio                     = 1.0f;  // 白。減る前の HP を少し残す
	uint64_t m_chipHoldRemainingMicroseconds = 0;     // 0 より大きいあいだは白を動かさない
};
