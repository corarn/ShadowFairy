#include "InputLayer.h"
#include <iostream>

namespace
{
	// 毎フレーム出すと読めない速さで流れるので、30フレーム（約0.5秒）に１回にする
	constexpr int PRINT_INTERVAL_FRAMES = 30;
}

InputLayer& InputLayer::GetInstance()
{
	static InputLayer instance;  // 最初に呼ばれたときに1回だけ作られる
	return instance;
}

void InputLayer::Init(HINSTANCE instance, HWND window)
{
	// 見つからなくてもキーボードで遊べるので、結果は見ない
	m_directInputPad.Init(instance, window);
}

void InputLayer::Update()
{
	m_directInputPad.Update();
	PrintPadAxes();
}

void InputLayer::Dispose()
{
	m_directInputPad.Dispose();
}

void InputLayer::PrintPadAxes()
{
	if (!m_directInputPad.IsConnected())
	{
		return;
	}

	++m_framesSincePrint;
	if (m_framesSincePrint < PRINT_INTERVAL_FRAMES)
	{
		return;
	}
	m_framesSincePrint = 0;

	const DIJOYSTATE2& state = m_directInputPad.GetState();
	std::cout << "X:" << state.lX << " Y:" << state.lY << " Z:" << state.lZ
		<< " Rx:" << state.lRx << " Ry:" << state.lRy << " Rz:" << state.lRz << std::endl;
}