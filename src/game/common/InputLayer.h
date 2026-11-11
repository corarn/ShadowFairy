#pragma once
#include "DirectInputPad.h"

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

private:
	InputLayer() = default;

	void PrintPadAxes();  // どの軸がどのスティックか確かめるため

	DirectInputPad m_directInputPad;
	int            m_framesSincePrint = 0;
};