//----------------------------------------------------------------------------
//! @file  InputLayer.h
//! @brief キーボードとコントローラーの入力をまとめるクラス InputLayer の宣言
//----------------------------------------------------------------------------
#pragma once

#include "DirectInputPad.h"        // 値メンバーの型 DirectInputPad
#include "XInputPad.h"             // 値メンバーの型 XInputPad
#include "system/commontypes.h"    // 戻り値の型 Vector2

//--------------------------------------------------------------
//! どちらの手で動かすプレイヤーか
//--------------------------------------------------------------
enum class PlayerSide
{
	Left,    //!< 左手。WASD キーと左スティック
	Right    //!< 右手。矢印キーと右スティック
};

//============================================================================
//! キーボードとコントローラーをまとめて、ゲームに移動と決定の入力を渡すクラス
//! @detail ゲームの側では、キーの種類やコントローラーの機種を知らずに入力を読めます。
//!         1つだけあればよいので、GetInstance で取り出して使います。
//============================================================================
class InputLayer
{
public:
	//--------------------------------------------------------------
	//! @name 初期化
	//--------------------------------------------------------------
	//!@{

	//! コピーで作れなくする。1つだけにするため、コピーと移動を全部できなくする
	InputLayer(const InputLayer&)            = delete;
	InputLayer& operator=(const InputLayer&) = delete;    //!< コピーで代入できなくする
	InputLayer(InputLayer&&)                 = delete;    //!< 移動で作れなくする
	InputLayer& operator=(InputLayer&&)      = delete;    //!< 移動で代入できなくする

	//  ただ1つの InputLayer の取り出し
	//! @return 最初に呼ばれたときに作られた InputLayer
	static InputLayer& GetInstance();

	//  つながっているコントローラーを探し、使うコントローラーを選ぶ
	//! @param [in] instance アプリケーションのインスタンスのハンドル
	//! @param [in] window   ゲームのウィンドウ
	void Init(HINSTANCE instance, HWND window);

	//  1フレームぶんのコントローラーの状態の読み取り
	void Update();

	//  コントローラーの後片付け
	void Dispose();

	//!@}
	//--------------------------------------------------------------
	//! @name 取得
	//--------------------------------------------------------------
	//!@{

	//  プレイヤーを動かす入力
	//! @param  [in] side どちらの手で動かすプレイヤーか
	//! @return x は右へ、y は奥へ。どちらも −1〜1
	Vector2 GetMove(PlayerSide side) const;

	//  決定の入力（スペースキー・×）を押した瞬間かを判定する
	//! @retval true  キーボードかコントローラーのどちらかで押した瞬間
	//! @retval false 押した瞬間ではない
	bool IsDecideTriggered() const;

	//  何かのキーか、何かのボタンを押した瞬間かを判定する
	//! @retval true  キーボードかコントローラーのどちらかで押した瞬間
	//! @retval false 押した瞬間ではない
	bool IsAnyTriggered() const;

	//  メニューの上（↑キー・十字キーの上）を押した瞬間かを判定する
	//! @retval true  キーボードかコントローラーのどちらかで押した瞬間
	//! @retval false 押した瞬間ではない
	bool IsMenuUpTriggered() const;

	//  メニューの下（↓キー・十字キーの下）を押した瞬間かを判定する
	//! @retval true  キーボードかコントローラーのどちらかで押した瞬間
	//! @retval false 押した瞬間ではない
	bool IsMenuDownTriggered() const;

	//!@}

private:
	//--------------------------------------------------------------
	//! @name 初期化
	//--------------------------------------------------------------
	//!@{

	//  GetInstance の中でだけ作るため private にする
	InputLayer() = default;

	//!@}
	//--------------------------------------------------------------
	//! @name 内部処理
	//--------------------------------------------------------------
	//!@{

	//  4つのキーからの移動の入力
	//! @param  [in] upKey    奥へ動かすキーの DIK_ の番号
	//! @param  [in] downKey  手前へ動かすキーの DIK_ の番号
	//! @param  [in] leftKey  左へ動かすキーの DIK_ の番号
	//! @param  [in] rightKey 右へ動かすキーの DIK_ の番号
	//! @return x と y がそれぞれ −1・0・1 のどれか。反対のキーを同時に押すと 0
	Vector2 GetKeyboardMove
	(
		int upKey,
		int downKey,
		int leftKey,
		int rightKey
	) const;

	//  スティックからの移動の入力
	//! @param  [in] side 左手なら左スティック、右手なら右スティックを読む
	//! @return ApplyDeadZone を通した傾き。コントローラーがないときは 0
	Vector2 GetStickMove(PlayerSide side) const;

	//  スティックの小さな傾きを 0 にし、残りを 0〜1 に広げ直す
	//! @param  [in] stick スティックの傾き
	//! @return 傾きが STICK_DEAD_ZONE より小さいと 0。端まで倒すと長さ 1
	Vector2 ApplyDeadZone(const Vector2& stick) const;

	//  何かのキーを押した瞬間かを判定する
	//! @retval true  押した瞬間のキーがある
	//! @retval false 押した瞬間のキーがない
	bool IsAnyKeyTriggered() const;

	//!@}
	//--------------------------------------------------------------
	//! @name 所有するコントローラー
	//--------------------------------------------------------------
	//!@{

	DirectInputPad m_directInputPad;    //!< PS5 のコントローラー
	XInputPad      m_xInputPad;         //!< Xbox のコントローラー

	//! Init で選んだ、今使っているコントローラー。見つからなければ nullptr で、キーボードだけで遊ぶ
	GamePad*       m_activePad = nullptr;

	//!@}
};
