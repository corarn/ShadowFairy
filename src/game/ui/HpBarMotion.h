//----------------------------------------------------------------------------
//! @file  HpBarMotion.h
//! @brief HP バーに見せる長さを動かすクラス HpBarMotion の宣言
//----------------------------------------------------------------------------
#pragma once

#include <cstdint>    // 値メンバーの型 uint64_t

//============================================================================
//! HP バーに見せる長さを動かすクラス
//! @detail 減ったぶんを白く残し、少し待ってから縮めます。カストロさんの GameFeeling の HealthBar と同じ仕組みです。
//!         本当の HP は Hp クラスで持ち、このクラスでは見せ方だけを持ちます。
//============================================================================
class HpBarMotion
{
public:
	//  1フレームぶん、赤と白の長さを本当の HP に近づける
	//! @param [in] hpRatio               今の HP の割合（0.0〜1.0）
	//! @param [in] deltaTimeMicroseconds 前のフレームからの経過時間（マイクロ秒）
	void Update(float hpRatio, uint64_t deltaTimeMicroseconds);

	//  ダメージを受けた瞬間に呼び、白をしばらく止める
	void StartChipHold();

	//  赤の長さ
	//! @return 0.0〜1.0
	float GetShownRatio() const;

	//  白の長さ
	//! @return 0.0〜1.0
	float GetChipRatio() const;

private:
	float    m_shownRatio                    = 1.0f;  //!< 赤の長さ
	float    m_chipRatio                     = 1.0f;  //!< 白の長さ。減る前の HP を少し残す
	uint64_t m_chipHoldRemainingMicroseconds = 0;     //!< 0 より大きい間は白を動かさない
};
