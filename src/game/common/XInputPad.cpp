//----------------------------------------------------------------------------
//! @file  XInputPad.cpp
//! @brief XInput でコントローラーを読むクラス XInputPad の実装
//----------------------------------------------------------------------------
#include "XInputPad.h"

#include <iostream>
#pragma comment(lib, "xinput.lib")

namespace
{
	//============================================================================
	//! @name コントローラー
	//============================================================================
	//!@{

	//! 1人で遊ぶゲームなので、最初の1台（0番）だけを読む
	constexpr DWORD PLAYER_INDEX = 0;

	//! スティックを端まで倒したときの値。XInput で決まっている値
	constexpr float XINPUT_MAX_TILT = 32767.0f;

	//!@}

}    // namespace

//----------------------------------------------------------------------------
//! 0番のコントローラーがつながっているかを調べる
//----------------------------------------------------------------------------
bool XInputPad::Init()
{
	ZeroMemory(&m_state, sizeof(m_state));

	// つながっていない番号を毎フレーム調べると重いため、探すのは最初の1回だけにする
	DWORD result = XInputGetState(PLAYER_INDEX, &m_state);
	if (result != ERROR_SUCCESS)
	{
		std::cout << "Xbox のコントローラーが見つかりません" << std::endl;
		return false;
	}

	m_isConnected = true;
	std::cout << "Xbox のコントローラーを見つけました" << std::endl;
	return true;
}

//----------------------------------------------------------------------------
//! 1フレームぶんのコントローラーの状態の読み取り
//----------------------------------------------------------------------------
void XInputPad::Update()
{
	if (!m_isConnected)
	{
		return;
	}

	// 押した瞬間を見分けるため、読む前に今のボタンを前のフレームのボタンとして残す
	m_previousButtons = m_state.Gamepad.wButtons;

	DWORD result = XInputGetState(PLAYER_INDEX, &m_state);
	if (result != ERROR_SUCCESS)
	{
		// 抜けたときに最後の傾きのまま動き続けないよう 0 にし、それからは読まない
		ZeroMemory(&m_state, sizeof(m_state));
		m_isConnected = false;
	}
}

//----------------------------------------------------------------------------
//! コントローラーを読める状態かを判定する
//----------------------------------------------------------------------------
bool XInputPad::IsConnected() const
{
	return m_isConnected;
}

//----------------------------------------------------------------------------
//! 左スティックの傾き
//----------------------------------------------------------------------------
Vector2 XInputPad::GetLeftStick() const
{
	return ToStickRatio(m_state.Gamepad.sThumbLX, m_state.Gamepad.sThumbLY);
}

//----------------------------------------------------------------------------
//! 右スティックの傾き
//----------------------------------------------------------------------------
Vector2 XInputPad::GetRightStick() const
{
	return ToStickRatio(m_state.Gamepad.sThumbRX, m_state.Gamepad.sThumbRY);
}

//----------------------------------------------------------------------------
//! ボタンを押した瞬間かを判定する
//----------------------------------------------------------------------------
bool XInputPad::IsButtonTriggered(PadButton button) const
{
	// PadButton を、XInput のボタンのビットに直す
	switch (button)
	{
	case PadButton::South:    return IsButtonMaskTriggered(XINPUT_GAMEPAD_A);
	case PadButton::DpadUp:   return IsButtonMaskTriggered(XINPUT_GAMEPAD_DPAD_UP);
	case PadButton::DpadDown: return IsButtonMaskTriggered(XINPUT_GAMEPAD_DPAD_DOWN);
	}
	return false;
}

//----------------------------------------------------------------------------
//! どれかのボタンを押した瞬間かを判定する
//----------------------------------------------------------------------------
bool XInputPad::IsAnyButtonTriggered() const
{
	// 今押していて、前のフレームは押していなかったボタンのビットだけが残る
	const WORD triggeredButtons = static_cast<WORD>(m_state.Gamepad.wButtons & ~m_previousButtons);
	return triggeredButtons != 0;
}

//----------------------------------------------------------------------------
//! スティックの傾きの値（−32768〜32767）を割合にする
//----------------------------------------------------------------------------
Vector2 XInputPad::ToStickRatio(SHORT tiltRight, SHORT tiltUp) const
{
	// XInput では上に倒すとプラスなので、DirectInput と違って符号を反対にしない
	// −32768 で割合が 1 を少し超えるが、InputLayer::ApplyDeadZone の中で 1 に止める
	const float right = static_cast<float>(tiltRight) / XINPUT_MAX_TILT;
	const float up    = static_cast<float>(tiltUp) / XINPUT_MAX_TILT;
	return Vector2(right, up);
}

//----------------------------------------------------------------------------
//! wButtons のビットのボタンを押した瞬間かを判定する
//----------------------------------------------------------------------------
bool XInputPad::IsButtonMaskTriggered(WORD buttonMask) const
{
	const bool isPressed  = (m_state.Gamepad.wButtons & buttonMask) != 0;
	const bool wasPressed = (m_previousButtons & buttonMask) != 0;
	return isPressed && !wasPressed;
}
