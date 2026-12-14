//----------------------------------------------------------------------------
//! @file  DirectInputPad.cpp
//! @brief DirectInput でコントローラーを読むクラス DirectInputPad の実装
//----------------------------------------------------------------------------
#include "DirectInputPad.h"

#include <iostream>

namespace
{
	//============================================================================
	//! @name スティックの値の範囲
	//============================================================================
	//!@{

	constexpr LONG AXIS_MIN = -1000;    //!< 左か上に端まで倒したときの値。真ん中が 0
	constexpr LONG AXIS_MAX =  1000;    //!< 右か下に端まで倒したときの値

	//!@}
	//============================================================================
	//! @name ボタンの番号
	//============================================================================
	//!@{

	constexpr int  BUTTON_COUNT       = 128;     //!< DIJOYSTATE2 の rgbButtons の要素数
	constexpr BYTE BUTTON_PRESSED_BIT = 0x80;    //!< 押していると rgbButtons で立つ、一番上のビット

	constexpr int SOUTH_BUTTON = 1;    //!< PS5 の × の番号。11/11 に測った値（○ は 2）

	//!@}
	//============================================================================
	//! @name 十字キーの角度
	//============================================================================
	//!@{

	//! 十字キーの上の角度。単位は100分の1度で、11/11 に測った値
	constexpr DWORD POV_UP       = 0;

	//! 十字キーの下の角度。単位は100分の1度で、11/11 に測った値
	constexpr DWORD POV_DOWN     = 18000;

	//! 十字キーを離しているときの値
	constexpr DWORD POV_CENTERED = 0xFFFFFFFF;

	//!@}

}    // namespace

//----------------------------------------------------------------------------
//! DirectInput を作り、つながっているコントローラーを探す
//----------------------------------------------------------------------------
bool DirectInputPad::Init(HINSTANCE instance, HWND window)
{
	ClearState();
	m_previousState = m_state;

	//---- DirectInput を作り、コントローラーを1台探す ----
	// system/CDirectInput の中の DirectInput は外から使えないため、このクラス用に作る
	HRESULT result = DirectInput8Create
	(
		instance,
		DIRECTINPUT_VERSION,
		IID_IDirectInput8,
		reinterpret_cast<void**>(&m_directInput),
		nullptr
	);
	if (FAILED(result))
	{
		return false;
	}

	// 見つかったコントローラーごとに OnDeviceFound が呼ばれ、m_deviceGuid に名札が入る
	m_directInput->EnumDevices(DI8DEVCLASS_GAMECTRL, OnDeviceFound, this, DIEDFL_ATTACHEDONLY);
	if (m_deviceGuid == GUID_NULL)
	{
		std::cout << "コントローラーが見つかりません" << std::endl;
		return false;
	}

	//---- 見つけたコントローラーを、読める状態にする ----
	result = m_directInput->CreateDevice(m_deviceGuid, &m_device, nullptr);
	if (FAILED(result))
	{
		return false;
	}

	// スティックとボタンを DIJOYSTATE2 の形で読む
	result = m_device->SetDataFormat(&c_dfDIJoystick2);
	if (FAILED(result))
	{
		return false;
	}

	// ゲームのウィンドウが前にあるときだけ読む。ほかのアプリケーションからも同じコントローラーを読めるようにする
	result = m_device->SetCooperativeLevel(window, DISCL_FOREGROUND | DISCL_NONEXCLUSIVE);
	if (FAILED(result))
	{
		return false;
	}

	if (!SetAxisRange())
	{
		return false;
	}

	m_isReady = true;
	std::cout << "コントローラーを見つけました" << std::endl;
	return true;
}

//----------------------------------------------------------------------------
//! 1フレームぶんのコントローラーの状態の読み取り
//----------------------------------------------------------------------------
void DirectInputPad::Update()
{
	if (!m_isReady)
	{
		return;
	}

	// 押した瞬間を見分けるため、読む前に今の状態を前のフレームの状態として残す
	m_previousState = m_state;

	// ウィンドウが後ろに回ると読めなくなるため、毎フレームつなぎ直す
	m_device->Acquire();

	// PS5 では何も起きないが、Poll を呼ばないと状態が更新されない機種がある
	m_device->Poll();

	HRESULT result = m_device->GetDeviceState(sizeof(m_state), &m_state);
	if (FAILED(result))
	{
		// コントローラーが抜けたときに、最後の傾きのまま動き続けないようにする
		ClearState();
	}
}

//----------------------------------------------------------------------------
//! DirectInput の後片付け
//----------------------------------------------------------------------------
void DirectInputPad::Dispose()
{
	if (m_device != nullptr)
	{
		m_device->Unacquire();
		m_device->Release();
		m_device = nullptr;
	}
	if (m_directInput != nullptr)
	{
		m_directInput->Release();
		m_directInput = nullptr;
	}
	m_isReady = false;
}

//----------------------------------------------------------------------------
//! Init でコントローラーが見つかり、読める状態かを判定する
//----------------------------------------------------------------------------
bool DirectInputPad::IsConnected() const
{
	return m_isReady;
}

//----------------------------------------------------------------------------
//! 左スティックの傾き
//----------------------------------------------------------------------------
Vector2 DirectInputPad::GetLeftStick() const
{
	return ToStickRatio(m_state.lX, m_state.lY);
}

//----------------------------------------------------------------------------
//! 右スティックの傾き
//----------------------------------------------------------------------------
Vector2 DirectInputPad::GetRightStick() const
{
	// PS5 の右スティックは lZ・lRz に入る。11/11 に測った結果
	return ToStickRatio(m_state.lZ, m_state.lRz);
}

//----------------------------------------------------------------------------
//! スティックの傾きの値（−1000〜1000）を割合にする
//----------------------------------------------------------------------------
Vector2 DirectInputPad::ToStickRatio(LONG tiltRight, LONG tiltDown) const
{
	const float maxTilt = static_cast<float>(AXIS_MAX);    // 割るために float に直した、端まで倒したときの値
	const float right   = static_cast<float>(tiltRight) / maxTilt;
	// DirectInput では下に倒すとプラスなので、上がプラスになるよう符号を反対にする
	const float up      = static_cast<float>(-tiltDown) / maxTilt;
	return Vector2(right, up);
}

//----------------------------------------------------------------------------
//! EnumDevices で見つかったコントローラーごとに呼ばれる関数
//----------------------------------------------------------------------------
BOOL CALLBACK DirectInputPad::OnDeviceFound(LPCDIDEVICEINSTANCE deviceInstance, LPVOID self)
{
	DirectInputPad* pad = static_cast<DirectInputPad*>(self);
	pad->m_deviceGuid = deviceInstance->guidInstance;

	// 1人で遊ぶゲームなので、最初の1台で探すのをやめる
	return DIENUM_STOP;
}

//----------------------------------------------------------------------------
//! 全部の軸の値の範囲を AXIS_MIN〜AXIS_MAX に決める
//----------------------------------------------------------------------------
bool DirectInputPad::SetAxisRange()
{
	// 軸ごとではなく、DIPH_DEVICE で全部の軸をまとめて決める
	DIPROPRANGE range;
	range.diph.dwSize       = sizeof(range);         // DirectInput で構造体の種類を見分けるための大きさ
	range.diph.dwHeaderSize = sizeof(range.diph);    // DirectInput で構造体の種類を見分けるための大きさ
	range.diph.dwObj        = 0;                     // DIPH_DEVICE のときは 0 にする決まり
	range.diph.dwHow        = DIPH_DEVICE;           // 全部の軸をまとめて決める
	range.lMin              = AXIS_MIN;              // 左か上に端まで倒したときの値
	range.lMax              = AXIS_MAX;              // 右か下に端まで倒したときの値

	HRESULT result = m_device->SetProperty(DIPROP_RANGE, &range.diph);
	return SUCCEEDED(result);
}

//----------------------------------------------------------------------------
//! ボタンを押した瞬間かを判定する
//----------------------------------------------------------------------------
bool DirectInputPad::IsButtonTriggered(PadButton button) const
{
	// PadButton を、PS5 のボタン番号と十字キーの角度に直す
	switch (button)
	{
	case PadButton::South:    return IsButtonNumberTriggered(SOUTH_BUTTON);
	case PadButton::DpadUp:   return IsPovTriggered(POV_UP);
	case PadButton::DpadDown: return IsPovTriggered(POV_DOWN);
	}
	return false;
}

//----------------------------------------------------------------------------
//! どれかのボタンを押した瞬間かを判定する
//----------------------------------------------------------------------------
bool DirectInputPad::IsAnyButtonTriggered() const
{
	for (int button = 0; button < BUTTON_COUNT; ++button)
	{
		if (IsButtonNumberTriggered(button))
		{
			return true;
		}
	}
	return false;
}

//----------------------------------------------------------------------------
//! rgbButtons の番号のボタンを押した瞬間かを判定する
//----------------------------------------------------------------------------
bool DirectInputPad::IsButtonNumberTriggered(int button) const
{
	const bool isPressed  = (m_state.rgbButtons[button] & BUTTON_PRESSED_BIT) != 0;
	const bool wasPressed = (m_previousState.rgbButtons[button] & BUTTON_PRESSED_BIT) != 0;
	return isPressed && !wasPressed;
}

//----------------------------------------------------------------------------
//! 十字キーを、その角度へ押した瞬間かを判定する
//----------------------------------------------------------------------------
bool DirectInputPad::IsPovTriggered(DWORD angle) const
{
	return m_state.rgdwPOV[0] == angle && m_previousState.rgdwPOV[0] != angle;
}

//----------------------------------------------------------------------------
//! m_state を、何も触っていない状態にする
//----------------------------------------------------------------------------
void DirectInputPad::ClearState()
{
	ZeroMemory(&m_state, sizeof(m_state));

	// 十字キーは 0 が上なので、0 のままだと上を押し続けている状態になる
	for (DWORD& pov : m_state.rgdwPOV)
	{
		pov = POV_CENTERED;
	}
}
