#include "KeyInput.h"
#include "system/Inputmanager.h"

namespace
{
	// DirectInput が見分けるキーの数（DIK_ の番号は 0〜255）
	constexpr int KEYBOARD_KEY_COUNT = 256;

	constexpr int DECIDE_KEY = DIK_SPACE;
}

bool IsAnyKeyTriggered()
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

bool IsDecideKeyTriggered()
{
	return CInputManager::GetInstance().IsKeyTriggered(DECIDE_KEY);
}