#include "InputLayer.h"
#include <iostream>
#include "system/Inputmanager.h"

namespace
{
	// 手を離しても最大50ずれるので、ほかの人のコントローラーでも勝手に歩かないよう200にした
	constexpr float STICK_DEAD_ZONE = 200.0f;
	// スティックを端まで倒したときの値（DirectInputPad で −1000〜1000 にした）
	constexpr float STICK_MAX_TILT  = 1000.0f;

	// PS5 の ×（11/11 に測った。○ は 2）
	constexpr int DECIDE_BUTTON = 1;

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
	PrintPressedButtons();
}

void InputLayer::Dispose()
{
	m_directInputPad.Dispose();
}

Vector2 InputLayer::GetMove(PlayerSide side) const
{
	Vector2 keyboardMove = Vector2(0.0f, 0.0f);
	if (side == PlayerSide::Left)
	{
		keyboardMove = GetKeyboardMove
		(
			LEFT_SIDE_UP_KEY,
			LEFT_SIDE_DOWN_KEY,
			LEFT_SIDE_LEFT_KEY,
			LEFT_SIDE_RIGHT_KEY
		);
	}
	else
	{
		keyboardMove = GetKeyboardMove
		(
			RIGHT_SIDE_UP_KEY,
			RIGHT_SIDE_DOWN_KEY,
			RIGHT_SIDE_LEFT_KEY,
			RIGHT_SIDE_RIGHT_KEY
		);
	}

	// ふつうはどちらか片方しか触らないので足すだけ（1を超えても Player::Move が1で止める）
	return keyboardMove + GetStickMove(side);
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

Vector2 InputLayer::GetStickMove(PlayerSide side) const
{
	if (!m_directInputPad.IsConnected())
	{
		return Vector2(0.0f, 0.0f);
	}

	// 左スティック＝lX・lY、右スティック＝lZ・lRz（11/11 に測った）
	const DIJOYSTATE2& state = m_directInputPad.GetState();
	LONG tiltRight = state.lX;
	LONG tiltDown  = state.lY;
	if (side == PlayerSide::Right)
	{
		tiltRight = state.lZ;
		tiltDown  = state.lRz;
	}

	// 下に倒すとプラスなので、奥がプラスになるよう反対にする
	const Vector2 stick = Vector2(static_cast<float>(tiltRight), static_cast<float>(-tiltDown));
	return ApplyDeadZone(stick);
}

Vector2 InputLayer::ApplyDeadZone(const Vector2& stick) const
{
	// 円の内側（倒し方が小さい）なら止める
	const float length = stick.Length();
	if (length < STICK_DEAD_ZONE)
	{
		return Vector2(0.0f, 0.0f);
	}

	// 円のふちで 0、端で 1 になるよう直す（斜めの端は 1000 を超えるので 1 で止める）
	float strength = (length - STICK_DEAD_ZONE) / (STICK_MAX_TILT - STICK_DEAD_ZONE);
	if (strength > 1.0f)
	{
		strength = 1.0f;
	}

	// 向きはそのままで、長さだけ strength にする
	return stick / length * strength;
}

void InputLayer::PrintPressedButtons() const
{
	// 押した瞬間だけ1行出る（押し続けても1行だけなら成功）
	if (m_directInputPad.IsAnyButtonTriggered())
	{
		std::cout << "何かのボタン" << std::endl;
	}
	if (m_directInputPad.IsButtonTriggered(DECIDE_BUTTON))
	{
		std::cout << "×" << std::endl;
	}
	if (m_directInputPad.IsDpadUpTriggered())
	{
		std::cout << "十字キー 上" << std::endl;
	}
	if (m_directInputPad.IsDpadDownTriggered())
	{
		std::cout << "十字キー 下" << std::endl;
	}
}