//----------------------------------------------------------------------------
//! @file  InputLayer.cpp
//! @brief キーボードとコントローラーの入力をまとめるクラス InputLayer の実装
//----------------------------------------------------------------------------
#include "InputLayer.h"

#include "system/Inputmanager.h"

namespace
{
	//============================================================================
	//! @name スティック
	//============================================================================
	//!@{

	//! これより小さい傾きは 0 にする
	//! 手を離していても傾きが出る。PS5 は最大 0.05（50/1000）、Xbox は約 0.066（2163/32767）
	//! ほかの人のコントローラーでも、触っていないのにプレイヤーが歩かないよう、測った値より大きい 0.2 にした
	constexpr float STICK_DEAD_ZONE = 0.2f;

	constexpr float STICK_MAX_TILT  = 1.0f;    //!< 端まで倒したときの傾き。GamePad は割合で返すため 1

	//!@}
	//============================================================================
	//! @name ボタンの割り当て
	//============================================================================
	//!@{

	//! 決定のボタン。PS5 は ×、Xbox は A。ここを変えると、全部の機種で割り当てが変わる
	constexpr PadButton DECIDE_BUTTON    = PadButton::South;
	constexpr PadButton MENU_UP_BUTTON   = PadButton::DpadUp;      //!< メニューの上。十字キーの上
	constexpr PadButton MENU_DOWN_BUTTON = PadButton::DpadDown;    //!< メニューの下。十字キーの下

	//!@}
	//============================================================================
	//! @name キーの割り当て
	//============================================================================
	//!@{

	constexpr int KEYBOARD_KEY_COUNT = 256;    //!< DirectInput で見分けるキーの数。DIK_ の番号は 0〜255

	constexpr int DECIDE_KEY    = DIK_SPACE;    //!< 決定のキー
	constexpr int MENU_UP_KEY   = DIK_UP;       //!< メニューの上のキー
	constexpr int MENU_DOWN_KEY = DIK_DOWN;     //!< メニューの下のキー

	//! 左手のプレイヤーで、画面の奥へ進むキー
	constexpr int LEFT_SIDE_UP_KEY    = DIK_W;
	constexpr int LEFT_SIDE_DOWN_KEY  = DIK_S;    //!< 画面の手前へ進むキー
	constexpr int LEFT_SIDE_LEFT_KEY  = DIK_A;    //!< 画面の左へ進むキー
	constexpr int LEFT_SIDE_RIGHT_KEY = DIK_D;    //!< 画面の右へ進むキー

	//! 右手のプレイヤーで、画面の奥へ進むキー。右手のキーは、メニューの上下と同じキーを使う
	constexpr int RIGHT_SIDE_UP_KEY    = DIK_UP;
	constexpr int RIGHT_SIDE_DOWN_KEY  = DIK_DOWN;     //!< 画面の手前へ進むキー
	constexpr int RIGHT_SIDE_LEFT_KEY  = DIK_LEFT;     //!< 画面の左へ進むキー
	constexpr int RIGHT_SIDE_RIGHT_KEY = DIK_RIGHT;    //!< 画面の右へ進むキー

	//!@}

}    // namespace

//----------------------------------------------------------------------------
//! ただ1つの InputLayer の取り出し
//----------------------------------------------------------------------------
InputLayer& InputLayer::GetInstance()
{
	// 関数の中の static は、最初に呼ばれたときに1回だけ作られる
	static InputLayer instance;
	return instance;
}

//----------------------------------------------------------------------------
//! つながっているコントローラーを探し、使うコントローラーを選ぶ
//----------------------------------------------------------------------------
void InputLayer::Init(HINSTANCE instance, HWND window)
{
	// 見つからなくてもキーボードで遊べるため、結果は見ない
	m_directInputPad.Init(instance, window);
	m_xInputPad.Init();

	// Xbox のコントローラーは DirectInput でも見つかるため、XInput で見つかったほうを先に選ぶ
	if (m_xInputPad.IsConnected())
	{
		m_activePad = &m_xInputPad;
	}
	else if (m_directInputPad.IsConnected())
	{
		m_activePad = &m_directInputPad;
	}
}

//----------------------------------------------------------------------------
//! 1フレームぶんのコントローラーの状態の読み取り
//----------------------------------------------------------------------------
void InputLayer::Update()
{
	// 使っているコントローラーだけを読む。PS5 でも Xbox でも、呼び方は同じ
	if (m_activePad != nullptr)
	{
		m_activePad->Update();
	}
}

//----------------------------------------------------------------------------
//! コントローラーの後片付け
//----------------------------------------------------------------------------
void InputLayer::Dispose()
{
	m_directInputPad.Dispose();
}

//----------------------------------------------------------------------------
//! プレイヤーを動かす入力
//----------------------------------------------------------------------------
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

	// ふつうはキーボードとスティックのどちらか片方しか触らないため、足すだけにする
	// 両方を触って長さが 1 を超えても、Player::Move の中で 1 に止める
	return keyboardMove + GetStickMove(side);
}

//----------------------------------------------------------------------------
//! 4つのキーからの移動の入力
//----------------------------------------------------------------------------
Vector2 InputLayer::GetKeyboardMove(int upKey, int downKey, int leftKey, int rightKey) const
{
	CInputManager& input = CInputManager::GetInstance();

	// 反対のキーを同時に押すと、足して 0 になる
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

//----------------------------------------------------------------------------
//! スティックからの移動の入力
//----------------------------------------------------------------------------
Vector2 InputLayer::GetStickMove(PlayerSide side) const
{
	if (m_activePad == nullptr)
	{
		return Vector2(0.0f, 0.0f);
	}

	Vector2 stick = m_activePad->GetLeftStick();
	if (side == PlayerSide::Right)
	{
		stick = m_activePad->GetRightStick();
	}
	return ApplyDeadZone(stick);
}

//----------------------------------------------------------------------------
//! スティックの小さな傾きを 0 にし、残りを 0〜1 に広げ直す
//----------------------------------------------------------------------------
Vector2 InputLayer::ApplyDeadZone(const Vector2& stick) const
{
	const float length = stick.Length();
	if (length < STICK_DEAD_ZONE)
	{
		return Vector2(0.0f, 0.0f);
	}

	// STICK_DEAD_ZONE の傾きで 0、端まで倒して 1 になるように直す
	// 斜めに端まで倒すと 1 を超える機種があるため、1 で止める
	float strength = (length - STICK_DEAD_ZONE) / (STICK_MAX_TILT - STICK_DEAD_ZONE);    // 傾き 0.6 なら 0.5
	if (strength > 1.0f)
	{
		strength = 1.0f;
	}

	// 向きは変えずに、長さだけを strength にする
	return stick / length * strength;
}

//----------------------------------------------------------------------------
//! 決定の入力（スペースキー・×）を押した瞬間かを判定する
//----------------------------------------------------------------------------
bool InputLayer::IsDecideTriggered() const
{
	const bool isKeyTriggered    = CInputManager::GetInstance().IsKeyTriggered(DECIDE_KEY);
	const bool isButtonTriggered = m_activePad != nullptr && m_activePad->IsButtonTriggered(DECIDE_BUTTON);
	return isKeyTriggered || isButtonTriggered;
}

//----------------------------------------------------------------------------
//! 何かのキーか、何かのボタンを押した瞬間かを判定する
//----------------------------------------------------------------------------
bool InputLayer::IsAnyTriggered() const
{
	const bool isButtonTriggered = m_activePad != nullptr && m_activePad->IsAnyButtonTriggered();
	return IsAnyKeyTriggered() || isButtonTriggered;
}

//----------------------------------------------------------------------------
//! メニューの上（↑キー・十字キーの上）を押した瞬間かを判定する
//----------------------------------------------------------------------------
bool InputLayer::IsMenuUpTriggered() const
{
	const bool isKeyTriggered  = CInputManager::GetInstance().IsKeyTriggered(MENU_UP_KEY);
	const bool isDpadTriggered = m_activePad != nullptr && m_activePad->IsButtonTriggered(MENU_UP_BUTTON);
	return isKeyTriggered || isDpadTriggered;
}

//----------------------------------------------------------------------------
//! メニューの下（↓キー・十字キーの下）を押した瞬間かを判定する
//----------------------------------------------------------------------------
bool InputLayer::IsMenuDownTriggered() const
{
	const bool isKeyTriggered  = CInputManager::GetInstance().IsKeyTriggered(MENU_DOWN_KEY);
	const bool isDpadTriggered = m_activePad != nullptr && m_activePad->IsButtonTriggered(MENU_DOWN_BUTTON);
	return isKeyTriggered || isDpadTriggered;
}

//----------------------------------------------------------------------------
//! 何かのキーを押した瞬間かを判定する
//----------------------------------------------------------------------------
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
