#pragma once
#include "DirectInputPad.h"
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
	void PrintPressedButtons() const;

	DirectInputPad m_directInputPad;
};