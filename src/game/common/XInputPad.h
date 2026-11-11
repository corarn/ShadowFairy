#pragma once
#include <Windows.h>
#include <Xinput.h>

// XInput で、0番のコントローラー1台を読む（Xbox のコントローラー用）
class XInputPad
{
public:
	bool Init();  // 見つからなければ false（PS5 かキーボードで遊べる）
	void Update();

	bool IsConnected() const;
	const XINPUT_GAMEPAD& GetGamepad() const;

private:
	bool         m_isConnected = false;
	XINPUT_STATE m_state;                // Init で 0 にする
};
