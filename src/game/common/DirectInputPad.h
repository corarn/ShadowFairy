//----------------------------------------------------------------------------
//! @file  DirectInputPad.h
//! @brief DirectInput でコントローラーを読むクラス DirectInputPad の宣言
//----------------------------------------------------------------------------
#pragma once

#include "system/CDirectInput.h"    // 値メンバーの型 LPDIRECTINPUT8・DIJOYSTATE2
#include "GamePad.h"                // 基底クラス GamePad

//============================================================================
//! DirectInput で、最初に見つかったコントローラー1台を読むクラス
//! @detail PS5 のコントローラーは XInput で読めないため、DirectInput で読みます。
//============================================================================
class DirectInputPad : public GamePad
{
public:
	//--------------------------------------------------------------
	//! @name 初期化と後片付け
	//--------------------------------------------------------------
	//!@{

	//  DirectInput を作り、つながっているコントローラーを探す
	//! @param  [in] instance アプリケーションのインスタンスのハンドル
	//! @param  [in] window   ゲームのウィンドウ。このウィンドウが前にあるときだけ読む
	//! @retval true          コントローラーが見つかり、読める状態になった
	//! @retval false         見つからなかった。キーボードだけで遊べるので、ゲームは続けてよい
	bool Init(HINSTANCE instance, HWND window);

	//!@}
	//--------------------------------------------------------------
	//! @name GamePad の継承関数
	//--------------------------------------------------------------
	//!@{

	//  1フレームぶんのコントローラーの状態の読み取り
	void Update() override;

	//!@}
	//--------------------------------------------------------------
	//! @name 初期化と後片付け
	//--------------------------------------------------------------
	//!@{

	//  DirectInput の後片付け
	void Dispose();

	//!@}
	//--------------------------------------------------------------
	//! @name 取得
	//--------------------------------------------------------------
	//!@{

	//  Init でコントローラーが見つかり、読める状態かを判定する
	//! @retval true  読める状態
	//! @retval false 見つからなかった
	bool IsConnected() const;

	//!@}
	//--------------------------------------------------------------
	//! @name GamePad の継承関数
	//--------------------------------------------------------------
	//!@{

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

	//!@}

private:
	//--------------------------------------------------------------
	//! @name 内部処理
	//--------------------------------------------------------------
	//!@{

	//  EnumDevices で見つかったコントローラーごとに呼ばれる関数
	//! @param  [in] deviceInstance 見つかったコントローラーの情報
	//! @param  [in] self           Init で渡した DirectInputPad のポインタ
	//! @return 探すのを続けるかどうか。最初の1台で止めるため、いつも DIENUM_STOP
	//! @detail DirectInput の決まりで、ふつうの関数として呼ばれるため static にします。
	static BOOL CALLBACK OnDeviceFound(LPCDIDEVICEINSTANCE deviceInstance, LPVOID self);

	//  全部の軸の値の範囲を AXIS_MIN〜AXIS_MAX に決める
	//! @retval true  決められた
	//! @retval false 決められなかった
	bool SetAxisRange();

	//  スティックの傾きの値（−1000〜1000）を割合にする
	//! @param  [in] tiltRight 右に倒すとプラスの値
	//! @param  [in] tiltDown  下に倒すとプラスの値
	//! @return x は右、y は上がプラスで、端まで倒すと 1 になる割合
	Vector2 ToStickRatio(LONG tiltRight, LONG tiltDown) const;

	//  rgbButtons の番号のボタンを押した瞬間かを判定する
	//! @param  [in] button rgbButtons の番号（0〜127）
	//! @retval true        前のフレームは離していて、今のフレームで押した
	//! @retval false       押した瞬間ではない
	bool IsButtonNumberTriggered(int button) const;

	//  十字キーを、その角度へ押した瞬間かを判定する
	//! @param  [in] angle 十字キーの角度（100分の1度。上が 0）
	//! @retval true       前のフレームは別の角度で、今のフレームでこの角度になった
	//! @retval false      押した瞬間ではない
	bool IsPovTriggered(DWORD angle) const;

	//  m_state を、何も触っていない状態にする
	void ClearState();

	//!@}
	//--------------------------------------------------------------
	//! @name 所有する DirectInput のリソース
	//--------------------------------------------------------------
	//!@{

	LPDIRECTINPUT8       m_directInput = nullptr;    //!< Dispose で Release する
	LPDIRECTINPUTDEVICE8 m_device      = nullptr;    //!< Dispose で Release する

	//!@}
	//--------------------------------------------------------------
	//! @name 状態値
	//--------------------------------------------------------------
	//!@{

	GUID                 m_deviceGuid  = GUID_NULL;    //!< 見つけたコントローラーの名札
	bool                 m_isReady     = false;        //!< Init がすべて成功したら true
	DIJOYSTATE2          m_state;                      //!< 今のフレームの状態。Init で 0 にする

	//! 前のフレームの m_state。押した瞬間を見分けるために持つ
	DIJOYSTATE2          m_previousState;

	//!@}
};
