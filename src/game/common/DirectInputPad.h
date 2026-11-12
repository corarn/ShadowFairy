#pragma once
#include "system/CDirectInput.h"
#include "GamePad.h"

// DirectInput で、最初に見つかったコントローラー1台を読む（PS5 のコントローラー用）
class DirectInputPad : public GamePad
{
public:
	bool Init(HINSTANCE instance, HWND window);  // 見つからなければ false（キーボードだけで遊べる）
	void Update() override;
	void Dispose();

	bool IsConnected() const;

	Vector2 GetLeftStick() const override;
	Vector2 GetRightStick() const override;
	bool IsButtonTriggered(PadButton button) const override;
	bool IsAnyButtonTriggered() const override;

private:
	// EnumDevices が見つけたコントローラーごとに呼ばれる（DirectInput の決まりで static にする）
	static BOOL CALLBACK OnDeviceFound(LPCDIDEVICEINSTANCE deviceInstance, LPVOID self);

	bool SetAxisRange();
	Vector2 ToStickRatio(LONG tiltRight, LONG tiltDown) const;  // −1000〜1000 を割合にする
	bool IsButtonNumberTriggered(int button) const;             // rgbButtons の番号で調べる
	bool IsPovTriggered(DWORD angle) const;
	void ClearState();  // 何も触っていない状態にする

	LPDIRECTINPUT8       m_directInput = nullptr;
	LPDIRECTINPUTDEVICE8 m_device      = nullptr;
	GUID                 m_deviceGuid  = GUID_NULL;  // 見つけたコントローラーの名札
	bool                 m_isReady     = false;
	DIJOYSTATE2          m_state;                    // Init で 0 にする
	DIJOYSTATE2          m_previousState;            // 前のフレームの m_state（押した瞬間を見分けるため）
};