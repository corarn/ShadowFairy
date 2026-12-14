//----------------------------------------------------------------------------
//! @file  GameOverScene.h
//! @brief ゲームオーバーの画面 GameOverScene の宣言
//----------------------------------------------------------------------------
#pragma once
#include <memory>             // 値メンバーの型 std::unique_ptr
#include "system/IScene.h"    // 基底クラス SceneBase
#include "system/SceneClassFactory.h"
// GameObject は使わないが、SceneBase の後片付けで GameObject の中身（完全な型）が必要
#include "gameobject/gameobject.h"
#include "system/CSprite.h"    // std::unique_ptr で持つ型 CSprite

//============================================================================
//! ゲームオーバーの画面
//! @detail 「GAME OVER」の文字を出し、決定のボタンでタイトルの画面に戻ります。
//============================================================================
class GameOverScene : public SceneBase
{
public:
	//--------------------------------------------------------------
	//! @name 初期化
	//--------------------------------------------------------------
	//!@{

	//! コピーで作れなくする
	GameOverScene(const GameOverScene&) = delete;
	GameOverScene& operator = (const GameOverScene&) = delete;    //!< コピーで代入できなくする

	//  画像は Init で作るため、ここでは何もしない
	explicit GameOverScene();

	//!@}
	//--------------------------------------------------------------
	//! @name SceneBase の継承関数
	//--------------------------------------------------------------
	//!@{

	//  文字の画像を作る
	void Init() override;

	//  決定のボタンが押されたら、タイトルの画面に切り替える
	//! @param [in] deltaTimeMicroseconds 使わない
	void Update(uint64_t deltaTimeMicroseconds) override;

	//  文字の画像を、画面の真ん中に描く
	//! @param [in] deltaTimeMicroseconds 使わない
	void Draw(uint64_t deltaTimeMicroseconds) override;

	//  文字の画像を手放す
	void Dispose() override;

	//!@}

private:
	//--------------------------------------------------------------
	//! @name 所有する画像
	//--------------------------------------------------------------
	//!@{

	std::unique_ptr<CSprite> m_gameOverText;    //!< 「GAME OVER」の文字
	std::unique_ptr<CSprite> m_pressSpace;      //!< 「Press Space」の文字

	//!@}
};

REGISTER_CLASS(GameOverScene)
