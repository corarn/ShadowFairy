#pragma once
#include "DirectInputPad.h"
#include "XInputPad.h"
#include "system/commontypes.h"

// どちらの手で動かすプレイヤーか（左手＝WASD・左スティック、右手＝矢印・右スティック）
enum class PlayerSide
{
	Left,
	Right
};

// キーボードとコントローラーをまとめて、ゲームに「移動・決定」を渡す層
class InputLayer
{
public:
	InputLayer(const InputLayer&)            = delete;
	InputLayer& operator=(const InputLayer&) = delete;
	InputLayer(InputLayer&&)                 = delete;
	InputLayer& operator=(InputLayer&&)      = delete;

	static InputLayer& GetInstance();

	void Init(HINSTANCE instance, HWND window);
	void Update();
	void Dispose();

	Vector2 GetMove(PlayerSide side) const;  // x＝右へ、y＝奥へ。どちらも −1〜1

	// 押した瞬間（キーボードとコントローラーのどちらでも）
	bool IsDecideTriggered() const;    // スペース・×
	bool IsAnyTriggered() const;       // 何かのキー・何かのボタン
	bool IsMenuUpTriggered() const;    // ↑キー・十字キーの上
	bool IsMenuDownTriggered() const;  // ↓キー・十字キーの下

private:
	InputLayer() = default;

	Vector2 GetKeyboardMove
	(
		int upKey,
		int downKey,
		int leftKey,
		int rightKey
	) const;
	Vector2 GetStickMove(PlayerSide side) const;
	Vector2 ApplyDeadZone(const Vector2& stick) const;
	bool IsAnyKeyTriggered() const;
	void PrintXboxPad();  // 4a の確かめ用（4c で消す）

	DirectInputPad m_directInputPad;
	XInputPad      m_xInputPad;
	int            m_framesSincePrint = 0;  // 4a の確かめ用（4c で消す）
	GamePad*       m_activePad = nullptr;   // Init で選んだ、いま使っているパッド（なければキーボードだけ）
};