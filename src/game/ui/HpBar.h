//----------------------------------------------------------------------------
//! @file  HpBar.h
//! @brief 画面の上に HP のバーを出すクラス HpBar の宣言
//----------------------------------------------------------------------------
#pragma once

#include <cstdint>
#include <memory>                      // 値メンバーの型 std::unique_ptr
#include "gameobject/gameobject.h"     // 基底クラス GameObject
#include "system/CSprite.h"            // std::unique_ptr で持つ型 CSprite

//============================================================================
//! HP の割合を、画面の上に枠つきのバーで出すクラス
//! @detail 割合は、SetRatio で毎フレーム設定されます。敵やボスのバーにも使えるようにするためです。
//!         ゲージの色は割合で緑・黄・赤と変わり、変わるときは少し時間をかけて移ります。
//============================================================================
class HpBar : public GameObject
{
public:
	//--------------------------------------------------------------
	//! @name 初期化
	//--------------------------------------------------------------
	//!@{

	//  所有者のシーンを指定した生成
	//! @param [in] scene このバーの所有者であるシーン
	explicit HpBar(SceneBase* scene);

	//!@}
	//--------------------------------------------------------------
	//! @name GameObject の継承関数
	//--------------------------------------------------------------
	//!@{

	//  枠とゲージの画像を作り、満タンの色で始める
	void Init() override;

	//  ゲージの色を、HP の割合に対応する色へ少しずつ移す
	//! @param [in] deltaTimeMicroseconds 前のフレームからの経過時間（マイクロ秒）
	void Update(uint64_t deltaTimeMicroseconds) override;

	//  枠とゲージを描く
	//! @param [in] deltaTimeMicroseconds 使わない
	void Draw(uint64_t deltaTimeMicroseconds) override;

	//  枠とゲージの画像の後片付け
	void Dispose() override;

	//!@}
	//--------------------------------------------------------------
	//! @name 設定
	//--------------------------------------------------------------
	//!@{

	//  ゲージの長さの割合を指定する
	//! @param [in] ratio HP の残りの割合（0.0〜1.0）
	void SetRatio(float ratio);

	//!@}

private:
	std::unique_ptr<CSprite> m_frame;  //!< バーの枠
	std::unique_ptr<CSprite> m_gauge;  //!< 白い画像。色はマテリアルで付ける

	float m_hpRatio = 1.0f;    //!< HP の残りの割合（0.0〜1.0）

	// ゲージの色の移り変わり
	Color    m_shownColor;                        //!< 今、画面に出している色
	Color    m_fromColor;                         //!< 移り始めたときの色
	Color    m_targetColor;                       //!< 移り先の色。HP の割合に対応する色
	uint64_t m_colorChangeTimerMicroseconds = 0;  //!< 移り始めてからの時間

	//  HP の割合に合わせたゲージの色
	//! @param  [in] hpRatio HP の残りの割合（0.0〜1.0）
	//! @return DANGER_RATIO 以下なら赤、WARNING_RATIO 以下なら黄、それより多ければ緑
	Color ComputeTargetColor(float hpRatio) const;
};
