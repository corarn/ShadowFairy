//----------------------------------------------------------------------------
//! @file  GamePad.h
//! @brief 機種に関係ないコントローラーの呼び方を並べた基底クラス GamePad の宣言
//----------------------------------------------------------------------------
#pragma once

#include "system/commontypes.h"    // 戻り値の型 Vector2

//--------------------------------------------------------------
//! 機種が違っても同じ名前で呼ぶボタン
//--------------------------------------------------------------
enum class PadButton
{
	South,     //!< 右手の4つのボタンの下。PS5 の ×・Xbox の A
	DpadUp,    //!< 十字キーの上
	DpadDown   //!< 十字キーの下
};

//============================================================================
//! どの機種のコントローラーでもできることを並べた基底クラス
//! @detail 中身は機種ごとの子クラス（DirectInputPad・XInputPad）に書きます。
//============================================================================
class GamePad
{
public:
	//  親のポインタで消しても、子の後片付けが呼ばれるようにするための virtual
	virtual ~GamePad() = default;

	//  1フレームぶんのコントローラーの状態の読み取り
	virtual void Update() = 0;

	//  左スティックの傾き
	//! @return 端まで倒すと長さ 1。x は右、y は上がプラス
	virtual Vector2 GetLeftStick() const  = 0;

	//  右スティックの傾き
	//! @return 端まで倒すと長さ 1。x は右、y は上がプラス
	virtual Vector2 GetRightStick() const = 0;

	//  ボタンを押した瞬間かを判定する
	//! @param  [in] button 調べるボタン
	//! @retval true        前のフレームは離していて、今のフレームで押した
	//! @retval false       押していないか、前のフレームから押し続けている
	virtual bool IsButtonTriggered(PadButton button) const = 0;

	//  どれかのボタンを押した瞬間かを判定する
	//! @retval true  前のフレームは離していて、今のフレームで押したボタンがある
	//! @retval false 押した瞬間のボタンがない
	virtual bool IsAnyButtonTriggered() const              = 0;
};
