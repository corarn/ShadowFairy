#pragma once
#include <Windows.h>
#include <Xinput.h>
#include "GamePad.h"

// XInput で、0番のコントローラー1台を読む（Xbox のコントローラー用）
class XInputPad : public GamePad
{
public:
	bool Init();  // 見つからなければ false（PS5 かキーボードで遊べる）
	void Update() override;

	bool IsConnected() const;
	const XINPUT_GAMEPAD& GetGamepad() const;

	Vector2 GetLeftStick() const override;
	Vector2 GetRightStick() const override;
	bool IsButtonTriggered(PadButton button) const override;
	bool IsAnyButtonTriggered() const override;

private:
	Vector2 ToStickRatio(SHORT tiltRight, SHORT tiltUp) const;  // −32768〜32767 を割合にする
	bool IsButtonMaskTriggered(WORD buttonMask) const;           // wButtons のビットで調べる

	bool         m_isConnected = false;
	XINPUT_STATE m_state;                // Init で 0 にする
	WORD         m_previousButtons = 0;  // 前のフレームの wButtons（押した瞬間を見分けるため）
};
