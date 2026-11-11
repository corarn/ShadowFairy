#pragma once
#include "system/CDirectInput.h"

// DirectInput で、最初に見つかったコントローラー1台を読む（PS5 のコントローラー用）
class DirectInputPad
{
public:
	bool Init(HINSTANCE instance, HWND window);  // 見つからなければ false（キーボードだけで遊べる）
	void Update();
	void Dispose();

	bool IsConnected() const;
	const DIJOYSTATE2& GetState() const;

private:
	// EnumDevices が見つけたコントローラーごとに呼ばれる（DirectInput の決まりで static にする）
	static BOOL CALLBACK OnDeviceFound(LPCDIDEVICEINSTANCE deviceInstance, LPVOID self);

	bool SetAxisRange();

	LPDIRECTINPUT8       m_directInput = nullptr;
	LPDIRECTINPUTDEVICE8 m_device      = nullptr;
	GUID                 m_deviceGuid  = GUID_NULL;  // 見つけたコントローラーの名札
	bool                 m_isReady     = false;
	DIJOYSTATE2          m_state;                    // Init で 0 にする
};