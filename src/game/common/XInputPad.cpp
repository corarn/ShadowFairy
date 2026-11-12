#include "XInputPad.h"
#include <iostream>
#pragma comment(lib, "xinput.lib")

namespace
{
	// 1人で遊ぶゲームなので、最初の1台（0番）だけを読む
	constexpr DWORD PLAYER_INDEX = 0;

	// スティックを端まで倒したときの値（XInput の決まり）
	constexpr float XINPUT_MAX_TILT = 32767.0f;
}

bool XInputPad::Init()
{
	ZeroMemory(&m_state, sizeof(m_state));

	// つながっていない番号を毎フレーム調べると重いので、探すのは最初の1回だけ（DirectInputPad と同じ）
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

void XInputPad::Update()
{
	if (!m_isConnected)
	{
		return;
	}

	// 押した瞬間を見分けるため、読む前に今のボタンを「前のフレーム」として取っておく
	m_previousButtons = m_state.Gamepad.wButtons;

	DWORD result = XInputGetState(PLAYER_INDEX, &m_state);
	if (result != ERROR_SUCCESS)
	{
		// 抜けたら、最後の傾きのまま動き続けないように 0 にして、もう読まない
		ZeroMemory(&m_state, sizeof(m_state));
		m_isConnected = false;
	}
}

bool XInputPad::IsConnected() const
{
	return m_isConnected;
}

const XINPUT_GAMEPAD& XInputPad::GetGamepad() const
{
	return m_state.Gamepad;
}

Vector2 XInputPad::GetLeftStick() const
{
	return ToStickRatio(m_state.Gamepad.sThumbLX, m_state.Gamepad.sThumbLY);
}

Vector2 XInputPad::GetRightStick() const
{
	return ToStickRatio(m_state.Gamepad.sThumbRX, m_state.Gamepad.sThumbRY);
}

bool XInputPad::IsButtonTriggered(PadButton button) const
{
	// コントローラーの言葉（PadButton）を、XInput のボタンのビットに直す
	switch (button)
	{
	case PadButton::South:    return IsButtonMaskTriggered(XINPUT_GAMEPAD_A);
	case PadButton::DpadUp:   return IsButtonMaskTriggered(XINPUT_GAMEPAD_DPAD_UP);
	case PadButton::DpadDown: return IsButtonMaskTriggered(XINPUT_GAMEPAD_DPAD_DOWN);
	}
	return false;
}

bool XInputPad::IsAnyButtonTriggered() const
{
	// 今押していて、前は押していなかったビットだけが残る
	const WORD triggeredButtons = static_cast<WORD>(m_state.Gamepad.wButtons & ~m_previousButtons);
	return triggeredButtons != 0;
}

Vector2 XInputPad::ToStickRatio(SHORT tiltRight, SHORT tiltUp) const
{
	// 上に倒すとプラスなので、PS5 と違って反対にしなくていい（−32768 は 1 を少し超えるが、InputLayer::ApplyDeadZone が 1 で止める）
	const float right = static_cast<float>(tiltRight) / XINPUT_MAX_TILT;
	const float up    = static_cast<float>(tiltUp) / XINPUT_MAX_TILT;
	return Vector2(right, up);
}

bool XInputPad::IsButtonMaskTriggered(WORD buttonMask) const
{
	const bool isPressed  = (m_state.Gamepad.wButtons & buttonMask) != 0;
	const bool wasPressed = (m_previousButtons & buttonMask) != 0;
	return isPressed && !wasPressed;
}
