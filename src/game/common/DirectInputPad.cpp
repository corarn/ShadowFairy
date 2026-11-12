#include "DirectInputPad.h"
#include <iostream>

namespace
{
	// スティックの傾きを、この範囲の数字で受け取る（真ん中が 0）
	constexpr LONG AXIS_MIN = -1000;
	constexpr LONG AXIS_MAX =  1000;

	// DIJOYSTATE2 のボタンの数（rgbButtons[128]）
	constexpr int  BUTTON_COUNT       = 128;
	// rgbButtons は、押していると一番上のビットが立つ
	constexpr BYTE BUTTON_PRESSED_BIT = 0x80;

	// PS5 の ×（11/11 に測った。○ は 2）
	constexpr int SOUTH_BUTTON = 1;

	// 十字キーの角度（100分の1度。11/11 に測った）
	constexpr DWORD POV_UP       = 0;
	constexpr DWORD POV_DOWN     = 18000;
	// 十字キーを離しているときの値
	constexpr DWORD POV_CENTERED = 0xFFFFFFFF;
}

bool DirectInputPad::Init(HINSTANCE instance, HWND window)
{
	ClearState();
	m_previousState = m_state;

	// system/CDirectInput の中の DirectInput は外から使えないので、自分用を作る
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

	// つながっているコントローラーを探す（見つかると OnDeviceFound が呼ばれる）
	m_directInput->EnumDevices(DI8DEVCLASS_GAMECTRL, OnDeviceFound, this, DIEDFL_ATTACHEDONLY);
	if (m_deviceGuid == GUID_NULL)
	{
		std::cout << "コントローラーが見つかりません" << std::endl;
		return false;
	}

	result = m_directInput->CreateDevice(m_deviceGuid, &m_device, nullptr);
	if (FAILED(result))
	{
		return false;
	}

	// スティックとボタンを DIJOYSTATE2 の形で受け取る
	result = m_device->SetDataFormat(&c_dfDIJoystick2);
	if (FAILED(result))
	{
		return false;
	}

	// ゲームの窓が前にあるときだけ読む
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

void DirectInputPad::Update()
{
	if (!m_isReady)
	{
		return;
	}

	// 押した瞬間を見分けるため、読む前に今の状態を「前のフレーム」として取っておく
	m_previousState = m_state;

	// 窓が後ろに回ると読めなくなるので、毎フレームつなぎ直す
	m_device->Acquire();

	// 「今の状態を作って」と頼む（PS5 では何も起きないが、頼まないと読めない機種がある）
	m_device->Poll();

	HRESULT result = m_device->GetDeviceState(sizeof(m_state), &m_state);
	if (FAILED(result))
	{
		ClearState();  // 抜けたときに、最後の傾きのまま動き続けないように
	}
}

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

bool DirectInputPad::IsConnected() const
{
	return m_isReady;
}

Vector2 DirectInputPad::GetLeftStick() const
{
	return ToStickRatio(m_state.lX, m_state.lY);
}

Vector2 DirectInputPad::GetRightStick() const
{
	// PS5 の右スティックは lZ・lRz（11/11 に測った）
	return ToStickRatio(m_state.lZ, m_state.lRz);
}

Vector2 DirectInputPad::ToStickRatio(LONG tiltRight, LONG tiltDown) const
{
	const float maxTilt = static_cast<float>(AXIS_MAX);
	const float right   = static_cast<float>(tiltRight) / maxTilt;
	// 下に倒すとプラスなので、上がプラスになるよう反対にする
	const float up      = static_cast<float>(-tiltDown) / maxTilt;
	return Vector2(right, up);
}

BOOL CALLBACK DirectInputPad::OnDeviceFound(LPCDIDEVICEINSTANCE deviceInstance, LPVOID self)
{
	DirectInputPad* pad = static_cast<DirectInputPad*>(self);
	pad->m_deviceGuid = deviceInstance->guidInstance;

	// 1人で遊ぶゲームなので、最初の1台で探すのをやめる
	return DIENUM_STOP;
}

bool DirectInputPad::SetAxisRange()
{
	// 軸ごとではなく DIPH_DEVICE で全部の軸をまとめて決める
	DIPROPRANGE range;
	range.diph.dwSize       = sizeof(range);
	range.diph.dwHeaderSize = sizeof(range.diph);
	range.diph.dwObj        = 0;
	range.diph.dwHow        = DIPH_DEVICE;
	range.lMin              = AXIS_MIN;
	range.lMax              = AXIS_MAX;

	HRESULT result = m_device->SetProperty(DIPROP_RANGE, &range.diph);
	return SUCCEEDED(result);
}

bool DirectInputPad::IsButtonTriggered(PadButton button) const
{
	// コントローラーの言葉（PadButton）を、PS5 のボタン番号・十字キーの角度に直す
	switch (button)
	{
	case PadButton::South:    return IsButtonNumberTriggered(SOUTH_BUTTON);
	case PadButton::DpadUp:   return IsPovTriggered(POV_UP);
	case PadButton::DpadDown: return IsPovTriggered(POV_DOWN);
	}
	return false;
}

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

bool DirectInputPad::IsButtonNumberTriggered(int button) const
{
	const bool isPressed  = (m_state.rgbButtons[button] & BUTTON_PRESSED_BIT) != 0;
	const bool wasPressed = (m_previousState.rgbButtons[button] & BUTTON_PRESSED_BIT) != 0;
	return isPressed && !wasPressed;
}

bool DirectInputPad::IsPovTriggered(DWORD angle) const
{
	return m_state.rgdwPOV[0] == angle && m_previousState.rgdwPOV[0] != angle;
}

void DirectInputPad::ClearState()
{
	ZeroMemory(&m_state, sizeof(m_state));

	// 十字キーは 0 が「上」なので、0 のままだと上を押し続けていることになる
	for (DWORD& pov : m_state.rgdwPOV)
	{
		pov = POV_CENTERED;
	}
}