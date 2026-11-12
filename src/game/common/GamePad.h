#pragma once
#include "system/commontypes.h"

// 機種が違っても同じ名前で呼ぶボタン（South＝右手の4つのボタンの下）
enum class PadButton
{
	South,     // PS5 の ×・Xbox の A
	DpadUp,
	DpadDown
};

// コントローラーなら必ずできることの一覧（中身は DirectInputPad・XInputPad が書く）
class GamePad
{
public:
	virtual ~GamePad() = default;  // 親のポインタで消しても、子の後片付けが呼ばれるように

	virtual void Update() = 0;

	// 端まで倒すと長さ 1。x＝右、y＝上
	virtual Vector2 GetLeftStick() const  = 0;
	virtual Vector2 GetRightStick() const = 0;

	// 前のフレームは離していて、今押した
	virtual bool IsButtonTriggered(PadButton button) const = 0;
	virtual bool IsAnyButtonTriggered() const              = 0;
};
