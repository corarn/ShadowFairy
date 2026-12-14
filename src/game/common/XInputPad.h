//----------------------------------------------------------------------------
//! @file  XInputPad.h
//! @brief XInput でコントローラーを読むクラス XInputPad の宣言
//----------------------------------------------------------------------------
#pragma once

#include <Windows.h>
#include <Xinput.h>     // 値メンバーの型 XINPUT_STATE

#include "GamePad.h"    // 基底クラス GamePad

//============================================================================
//! XInput で、0番のコントローラー1台を読むクラス（Xbox のコントローラー用）
//============================================================================
class XInputPad : public GamePad
{
public:
	//  0番のコントローラーがつながっているかを調べる
	//! @retval true  見つかり、読める状態になった
	//! @retval false 見つからなかった。PS5 のコントローラーかキーボードで遊べるので、ゲームは続けてよい
	bool Init();

	//  1フレームぶんのコントローラーの状態の読み取り
	void Update() override;

	//  コントローラーを読める状態かを判定する
	//! @retval true  読める状態
	//! @retval false Init で見つからなかったか、途中で抜けた
	bool IsConnected() const;

	//  左スティックの傾き
	//! @return 端まで倒すと長さ 1。x は右、y は上がプラス
	Vector2 GetLeftStick() const override;

	//  右スティックの傾き
	//! @return 端まで倒すと長さ 1。x は右、y は上がプラス
	Vector2 GetRightStick() const override;

	//  ボタンを押した瞬間かを判定する
	//! @param  [in] button 調べるボタン
	//! @retval true        前のフレームは離していて、今のフレームで押した
	//! @retval false       押していないか、前のフレームから押し続けている
	bool IsButtonTriggered(PadButton button) const override;

	//  どれかのボタンを押した瞬間かを判定する
	//! @retval true  前のフレームは離していて、今のフレームで押したボタンがある
	//! @retval false 押した瞬間のボタンがない
	bool IsAnyButtonTriggered() const override;

private:
	//  スティックの傾きの値（−32768〜32767）を割合にする
	//! @param  [in] tiltRight 右に倒すとプラスの値
	//! @param  [in] tiltUp    上に倒すとプラスの値
	//! @return x は右、y は上がプラスで、端まで倒すと 1 になる割合
	Vector2 ToStickRatio(SHORT tiltRight, SHORT tiltUp) const;

	//  wButtons のビットのボタンを押した瞬間かを判定する
	//! @param  [in] buttonMask XINPUT_GAMEPAD_ で始まるボタンのビット
	//! @retval true            前のフレームは離していて、今のフレームで押した
	//! @retval false           押した瞬間ではない
	bool IsButtonMaskTriggered(WORD buttonMask) const;

	bool         m_isConnected = false;    //!< 読める状態なら true
	XINPUT_STATE m_state;                  //!< 今のフレームの状態。Init で 0 にする

	//! 前のフレームの wButtons。押した瞬間を見分けるために持つ
	WORD         m_previousButtons = 0;
};
