#include "InputLayer.h"
#include <iostream>
#include "system/Inputmanager.h"

namespace
{
	// 手を離しても PS5 は最大 0.05（50/1000）、Xbox は約 0.066（2163/32767）ずれるので、ほかの人のコントローラーでも勝手に歩かないよう 0.2 にした
	constexpr float STICK_DEAD_ZONE = 0.2f;
	// スティックを端まで倒したとき（GamePad は割合で返す）
	constexpr float STICK_MAX_TILT  = 1.0f;

	// ボタンの割り当て（変えるときはここだけ直せば、全部の機種に効く）
	constexpr PadButton DECIDE_BUTTON    = PadButton::South;
	constexpr PadButton MENU_UP_BUTTON   = PadButton::DpadUp;
	constexpr PadButton MENU_DOWN_BUTTON = PadButton::DpadDown;

	// 毎フレーム出すと読めない速さで流れるので、30フレーム（約0.5秒）に1回にする（4a の確かめ用）
	constexpr int PRINT_INTERVAL_FRAMES = 30;

	// DirectInput が見分けるキーの数（DIK_ の番号は 0〜255。KeyInput から引っ越し）
	constexpr int KEYBOARD_KEY_COUNT = 256;

	// 決定とメニューのキー（KeyInput・TitleScene から引っ越し）
	constexpr int DECIDE_KEY    = DIK_SPACE;
	constexpr int MENU_UP_KEY   = DIK_UP;
	constexpr int MENU_DOWN_KEY = DIK_DOWN;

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
	m_xInputPad.Init();

	// Xbox は DirectInput にも見えるので、XInput で見つかったほうを先に選ぶ
	if (m_xInputPad.IsConnected())
	{
		m_activePad = &m_xInputPad;
	}
	else if (m_directInputPad.IsConnected())
	{
		m_activePad = &m_directInputPad;
	}
}

void InputLayer::Update()
{
	// 使っているパッドだけ読む（中身が PS5 でも Xbox でも、この1行で済む）
	if (m_activePad != nullptr)
	{
		m_activePad->Update();
	}
	PrintXboxPad();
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
	if (m_activePad == nullptr)
	{
		return Vector2(0.0f, 0.0f);
	}

	// 左手のプレイヤー＝左スティック、右手のプレイヤー＝右スティック
	Vector2 stick = m_activePad->GetLeftStick();
	if (side == PlayerSide::Right)
	{
		stick = m_activePad->GetRightStick();
	}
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

	// 円のふちで 0、端で 1 になるよう直す（斜めの端は 1 を超えるので 1 で止める）
	float strength = (length - STICK_DEAD_ZONE) / (STICK_MAX_TILT - STICK_DEAD_ZONE);
	if (strength > 1.0f)
	{
		strength = 1.0f;
	}

	// 向きはそのままで、長さだけ strength にする
	return stick / length * strength;
}

bool InputLayer::IsDecideTriggered() const
{
	const bool isKeyTriggered    = CInputManager::GetInstance().IsKeyTriggered(DECIDE_KEY);
	const bool isButtonTriggered = m_activePad != nullptr && m_activePad->IsButtonTriggered(DECIDE_BUTTON);
	return isKeyTriggered || isButtonTriggered;
}

bool InputLayer::IsAnyTriggered() const
{
	const bool isButtonTriggered = m_activePad != nullptr && m_activePad->IsAnyButtonTriggered();
	return IsAnyKeyTriggered() || isButtonTriggered;
}

bool InputLayer::IsMenuUpTriggered() const
{
	const bool isKeyTriggered  = CInputManager::GetInstance().IsKeyTriggered(MENU_UP_KEY);
	const bool isDpadTriggered = m_activePad != nullptr && m_activePad->IsButtonTriggered(MENU_UP_BUTTON);
	return isKeyTriggered || isDpadTriggered;
}

bool InputLayer::IsMenuDownTriggered() const
{
	const bool isKeyTriggered  = CInputManager::GetInstance().IsKeyTriggered(MENU_DOWN_KEY);
	const bool isDpadTriggered = m_activePad != nullptr && m_activePad->IsButtonTriggered(MENU_DOWN_BUTTON);
	return isKeyTriggered || isDpadTriggered;
}

bool InputLayer::IsAnyKeyTriggered() const
{
	CInputManager& input = CInputManager::GetInstance();

	for (int key = 0; key < KEYBOARD_KEY_COUNT; ++key)
	{
		if (input.IsKeyTriggered(key))
		{
			return true;
		}
	}
	return false;
}

void InputLayer::PrintXboxPad()
{
	if (!m_xInputPad.IsConnected())
	{
		return;
	}

	++m_framesSincePrint;
	if (m_framesSincePrint < PRINT_INTERVAL_FRAMES)
	{
		return;
	}
	m_framesSincePrint = 0;

	const XINPUT_GAMEPAD& gamepad = m_xInputPad.GetGamepad();
	std::cout << "LX:" << gamepad.sThumbLX << " LY:" << gamepad.sThumbLY
		<< " RX:" << gamepad.sThumbRX << " RY:" << gamepad.sThumbRY
		<< " Buttons:" << gamepad.wButtons << std::endl;
}