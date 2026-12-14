//----------------------------------------------------------------------------
//! @file  Hp.h
//! @brief HP の数字を持つクラス Hp の宣言
//----------------------------------------------------------------------------
#pragma once

//============================================================================
//! HP の数字だけを持つクラス
//! @detail 持ち主を知らないので、「死んだ」ではなく「空っぽ」と呼びます。
//!         いつも 0 ≦ m_hp ≦ m_maxHp、1 ≦ m_maxHp が成り立ちます。
//============================================================================
class Hp
{
public:
	//  HP の上限を指定した生成。HP は満タンで始まる
	//! @param [in] requestedMaxHp HP の上限。0 以下なら 1 にする（GetRatio で 0 で割らないため）
	explicit Hp(int requestedMaxHp);

	//  HP を減らす。0 より下と、上限より上にはならない
	//! @param [in] amount 減らす量。マイナスなら増える
	void Damage(int amount);

	//  HP が 0 以下かを判定する
	//! @retval true  HP が 0 以下
	//! @retval false HP が残っている
	bool IsEmpty() const;

	//  HP の残りの割合
	//! @return 0.0〜1.0。HP バーの長さに使う
	float GetRatio() const;

	//  HP を満タンに戻す
	//! @detail static の変数は起動したときに1回しか初期化されないため、シーンを始めるたびにこの関数で満タンに戻します。
	void Refill();

private:
	int m_hp    = 0;             //!< 今の HP
	int m_maxHp = MIN_MAX_HP;    //!< HP の上限

	static constexpr int MIN_MAX_HP = 1;    //!< HP の上限の一番小さい値。GetRatio で 0 で割らないため 1
};
