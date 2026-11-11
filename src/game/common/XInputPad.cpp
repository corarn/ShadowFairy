#include "XInputPad.h"
#include <iostream>
#pragma comment(lib, "xinput.lib")

namespace
{
	// 1人で遊ぶゲームなので、最初の1台（0番）だけを読む
	constexpr DWORD PLAYER_INDEX = 0;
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
