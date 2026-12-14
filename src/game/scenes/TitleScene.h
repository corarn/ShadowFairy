//----------------------------------------------------------------------------
//! @file  TitleScene.h
//! @brief タイトルの画面 TitleScene の宣言
//----------------------------------------------------------------------------
#pragma once
#include <array>              // 値メンバーの型 std::array
#include <memory>             // 値メンバーの型 std::unique_ptr
#include "system/IScene.h"    // 基底クラス SceneBase
#include "system/SceneClassFactory.h"
// GameObject は使わないが、SceneBase の後片付けで GameObject の中身（完全な型）が必要
#include "gameobject/gameobject.h"
#include "system/CSprite.h"                // std::unique_ptr で持つ型 CSprite
#include "game/effect/FloatingLights.h"    // 値メンバーの型 FloatingLights
#include "game/common/AverageTimer.h"      // 値メンバーの型 AverageTimer

//============================================================================
//! タイトルの画面
//! @detail 最初の絵で何かのキーを待ち、押されたら、猫のアップの演出を見せてから、ボタンの画面に移ります。
//!         ボタンの画面では、羽ばたき・まばたき・光の粒・光る枠で、絵が止まって見えないようにしています。
//============================================================================
class TitleScene : public SceneBase
{
public:
	//--------------------------------------------------------------
	//! @name 初期化
	//--------------------------------------------------------------
	//!@{

	//! コピーで作れなくする
	TitleScene(const TitleScene&) = delete;
	TitleScene& operator = (const TitleScene&) = delete;    //!< コピーで代入できなくする

	//  画像は Init で作るため、ここでは何もしない
	explicit TitleScene();

	//!@}
	//--------------------------------------------------------------
	//! @name SceneBase の継承関数
	//--------------------------------------------------------------
	//!@{

	//  画像と光の粒を作り、タイトルの曲を流す
	void Init() override;

	//  光の粒を動かし、キーを待ち、演出を進め、ボタンを選ばせる
	//! @param [in] deltaTimeMicroseconds 前のフレームからの経過時間（マイクロ秒）
	void Update(uint64_t deltaTimeMicroseconds) override;

	//  ボタンの画面・猫のアップ・最初の絵を、下から順に重ねて描く
	//! @param [in] deltaTimeMicroseconds 使わない
	void Draw(uint64_t deltaTimeMicroseconds) override;

	//  画像と光の粒を手放す
	void Dispose() override;

	//!@}

	//! ボタンの数。m_labels の大きさに使うため、m_labels より先に書く
	static constexpr int BUTTON_COUNT = 4;

private:
	//--------------------------------------------------------------
	//! @name ボタンの画面の絵
	//--------------------------------------------------------------
	//!@{

	//! 羽のない猫の背景。羽は別の画像で重ねる
	std::unique_ptr<CSprite> m_background;

	std::unique_ptr<CSprite> m_wingLeft;         //!< 左の羽
	std::unique_ptr<CSprite> m_wingRight;        //!< 右の羽
	std::unique_ptr<CSprite> m_wingLeftGlow;     //!< 光った左の羽。濃さを変えて、羽を光らせる
	std::unique_ptr<CSprite> m_wingRightGlow;    //!< 光った右の羽。濃さを変えて、羽を光らせる

	std::unique_ptr<CSprite> m_eyesClosed;    //!< 目を閉じた絵。一瞬だけ重ねて、まばたきにする

	//!@}
	//--------------------------------------------------------------
	//! @name 光の粒
	//--------------------------------------------------------------
	//!@{

	FloatingLights m_ambientLights;    //!< ボタンの画面全体に出す光の粒
	FloatingLights m_wingSparkles;     //!< ボタンの画面で、羽のまわりに出す光の粒

	//! 最初の絵で、画面全体の光の粒。猫の場所がボタンの画面と違うため、別に持つ
	FloatingLights m_splashLights;
	FloatingLights m_splashWingSparkles;    //!< 最初の絵で、羽のまわりに出す光の粒

	//! 光の粒を描く時間の平均。インスタンシングの前後で速さを比べるために測り、120 フレームごとに出す
	AverageTimer m_lightsDrawTimer
	{
		"FloatingLights draw (410 lights)", 120
	};

	//!@}
	//--------------------------------------------------------------
	//! @name ボタン
	//--------------------------------------------------------------
	//!@{

	//! 選んでいるボタンに重ねる枠。1枚を、どのボタンにも使う
	std::unique_ptr<CSprite> m_choiceFrame;

	//! ボタンの文字。上から、スタート・設定・操作説明・終了
	std::array<std::unique_ptr<CSprite>, BUTTON_COUNT> m_labels;

	int m_selectedButton = 0;    //!< 選んでいるボタンの番号。0 が一番上

	//!@}
	//--------------------------------------------------------------
	//! @name 演出の絵
	//--------------------------------------------------------------
	//!@{

	std::unique_ptr<CSprite> m_intro;    //!< 猫のアップ

	//! 猫のアップに重ねるロゴ。サブタイトルと出る時間をずらすため、2枚に分ける
	std::unique_ptr<CSprite> m_introLogo;
	std::unique_ptr<CSprite> m_introSubtitle;    //!< 猫のアップに重ねるサブタイトル

	std::unique_ptr<CSprite> m_splash;         //!< 最初の絵
	std::unique_ptr<CSprite> m_pressAnyKey;    //!< 最初の絵に重ねる「Press Any Key」

	//!@}
	//--------------------------------------------------------------
	//! @name 状態値
	//--------------------------------------------------------------
	//!@{

	float m_elapsedSeconds   = 0.0f;     //!< 画面が始まってからの秒。光る枠などの sin に使う
	bool  m_hasPressedAnyKey = false;    //!< 最初の絵で、もうキーを押したか

	//! キーを押してからの秒。演出の切り替えのタイミングは、全部この値で決める
	float m_introSeconds     = 0.0f;

	//!@}
	//--------------------------------------------------------------
	//! @name Update から呼ぶ関数
	//--------------------------------------------------------------
	//!@{

	//  最初の絵で、何かのキーが押されるのを待つ
	void WaitForAnyKey();

	//  上下の入力で、選ぶボタンを動かす。一番下の次は一番上に戻る
	void MoveSelection();

	//  決定の入力で、選んでいるボタンの行き先へ進む
	void Decide();

	//!@}
	//--------------------------------------------------------------
	//! @name Draw から呼ぶ関数
	//--------------------------------------------------------------
	//!@{

	//  羽の横幅を縮めたり戻したりして羽ばたかせ、光った羽を重ねる
	void DrawWings();

	//  決まった間隔の最後の一瞬だけ、目を閉じた絵を重ねる
	void DrawEyesBlink();

	//  選んでいるボタンに枠を重ねる。濃さと大きさを変え、息をしているように見せる
	void DrawChoiceFrame();

	//  猫のアップを、寄った所から引いて描き、最後は薄くして消す
	void DrawIntro();

	//  猫のアップの上に、文字を順に出して消す
	void DrawIntroText();

	//  最初の絵と「Press Any Key」を描く。キーを押したら薄くして消す
	void DrawSplash();

	//!@}
	//--------------------------------------------------------------
	//! @name 判定
	//--------------------------------------------------------------
	//!@{

	//  猫のアップが消えきったかを判定する。消えきるまでは、ボタンを選ばせない
	//! @retval true  消えきった
	//! @retval false まだキーを押していないか、演出の途中
	bool IsIntroFinished() const;

	//!@}
};

REGISTER_CLASS(TitleScene)
