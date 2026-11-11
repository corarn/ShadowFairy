#include "InputLayer.h"
#include <iostream>
#include "system/Inputmanager.h"

namespace
{
	// 毎フレーム出すと読めない速さで流れるので、30フレーム（約0.5秒）に１回にする
	constexpr int PRINT_INTERVAL_FRAMES = 30;

	// 左手のキー
	constexpr int LEFT_SIDE_UP_KEY    = DIK_W;
	constexpr int LEFT_SIDE_DOWN_KEY  = DIK_S;
	constexpr int LEFT_SIDE_LEFT_KEY  = DIK_A;
	constexpr int LEFT_SIDE_RIGHT_KEY = DIK_D;

	// 右手のキー
	constexpr int RIGHT_SIDE_UP_KEY    = DIK_UP;
	constexpr int RIGHT_SIDE_DOWN_KEY  = DIK_DOWN;
	constexpr int RIGHT_SIDE_LEFT_KEY  = DIK_LEFT;
	constexpr int RIGHT_SIDE_RIGHT_KEY = DIK_RIGHT;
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

Vector2 InputLayer::GetMove(PlayerSide side) const
{
	if (side == PlayerSide::Left)
	{
		return GetKeyboardMove
		(
			LEFT_SIDE_UP_KEY,
			LEFT_SIDE_DOWN_KEY,
			LEFT_SIDE_LEFT_KEY,
			LEFT_SIDE_RIGHT_KEY
		);
	}
	return GetKeyboardMove
	(
		RIGHT_SIDE_UP_KEY,
		RIGHT_SIDE_DOWN_KEY,
		RIGHT_SIDE_LEFT_KEY,
		RIGHT_SIDE_RIGHT_KEY
	);
}

Vector2 InputLayer::GetKeyboardMove(int upKey, int downKey, int leftKey, int rightKey) const
{
	CInputManager& input = CInputManager::GetInstance();

	// 反対のキーを同時に押したら打ち消し合う（Player::Move から引っ越し）
	Vector2 move = Vector2(0.0f, 0.0f);
	if (input.IsKeyPressed(upKey))
	{
		move.y += 1.0f;
	}
	if (input.IsKeyPressed(downKey))
	{
		move.y -= 1.0f;
	}
	if (input.IsKeyPressed(leftKey))
	{
		move.x -= 1.0f;
	}
	if (input.IsKeyPressed(rightKey))
	{
		move.x += 1.0f;
	}
	return move;
}