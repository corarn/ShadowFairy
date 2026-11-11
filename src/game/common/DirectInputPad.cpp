#include "DirectInputPad.h"
#include <iostream>

namespace
{
	// スティックの傾きを、この範囲の数字で受け取る（真ん中が 0）
	constexpr LONG AXIS_MIN = -1000;
	constexpr LONG AXIS_MAX =  1000;
}

bool DirectInputPad::Init(HINSTANCE instance, HWND window)
{
	ZeroMemory(&m_state, sizeof(m_state));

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

	// 窓が後ろに回ると読めなくなるので、毎フレームつなぎ直す
	m_device->Acquire();

	// 「今の状態を作って」と頼む（PS5 では何も起きないが、頼まないと読めない機種がある）
	m_device->Poll();

	HRESULT result = m_device->GetDeviceState(sizeof(m_state), &m_state);
	if (FAILED(result))
	{
		ZeroMemory(&m_state, sizeof(m_state));  // 抜けたときに、最後の傾きのまま動き続けないように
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

const DIJOYSTATE2& DirectInputPad::GetState() const
{
	return m_state;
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