//----------------------------------------------------------------------------
//! @file  EnemyHpBar.h
//! @brief 敵の頭の上に HP のバーを出すクラス EnemyHpBar の宣言
//----------------------------------------------------------------------------
#pragma once

#include <cstdint>
#include <memory>    // 値メンバーの型 std::unique_ptr
#include <vector>
#include "gameobject/gameobject.h"    // 基底クラス GameObject
#include "system/CSprite.h"           // std::unique_ptr で持つ型 CSprite

//! バーを出す敵。ポインタの一覧で持つだけなので、完全な定義は game/actor/Enemy.h にある
class Enemy;

//! 画面の位置を計算するカメラ。ポインタで持つだけなので、完全な定義は game/camera/FollowCamera.h にある
class FollowCamera;

//============================================================================
//! 今いる敵1体ずつの頭の上に、HP の割合を小さいバーで出すクラス
//! @detail バーの画像は1組だけ作り、敵の数だけ位置を変えて描きます。
//============================================================================
class EnemyHpBar : public GameObject
{
public:
	//--------------------------------------------------------------
	//! @name 初期化
	//--------------------------------------------------------------
	//!@{

	//  所有者のシーンを指定した生成
	//! @param [in] scene このバーの所有者であるシーン
	explicit EnemyHpBar(SceneBase* scene);

	//!@}
	//--------------------------------------------------------------
	//! @name GameObject の継承関数
	//--------------------------------------------------------------
	//!@{

	//  バーの画像を作り、色を付ける
	void Init() override;

	//  何もしない。今いる敵は Draw の中で読む
	//! @param [in] deltaTimeMicroseconds 使わない
	void Update(uint64_t deltaTimeMicroseconds) override;

	//  今いる敵の頭の上に、バーを描く
	//! @param [in] deltaTimeMicroseconds 使わない
	void Draw(uint64_t deltaTimeMicroseconds) override;

	//  バーの画像の後片付け
	void Dispose() override;

	//!@}
	//--------------------------------------------------------------
	//! @name 設定
	//--------------------------------------------------------------
	//!@{

	//  バーを出す敵の一覧を指定する。作った直後に1回呼ぶ
	//! @param [in] enemies 敵の一覧。一覧の場所だけを持つため、このバーより長く残るものを渡す
	void SetEnemies(const std::vector<Enemy*>& enemies);

	//  画面の位置を計算するカメラを指定する。作った直後に1回呼ぶ
	//! @param [in] camera 頭の上の位置を画面の位置に直すカメラ。持ち主はシーン
	void SetCamera(const FollowCamera* camera);

	//!@}

private:
	//--------------------------------------------------------------
	//! @name 所有する画像
	//--------------------------------------------------------------
	//!@{

	//! バーの背景。3つとも同じ白い画像で、色はマテリアルで付ける
	std::unique_ptr<CSprite> m_background;
	std::unique_ptr<CSprite> m_gauge;    //!< 今の HP の長さ
	std::unique_ptr<CSprite> m_chip;     //!< 減ったぶんを白く残す長さ

	//!@}
	//--------------------------------------------------------------
	//! @name 借りている部品
	//--------------------------------------------------------------
	//!@{

	const std::vector<Enemy*>* m_enemies = nullptr;    //!< 持ち主は EnemySpawner
	const FollowCamera* m_camera         = nullptr;    //!< 持ち主はシーン

	//!@}
};
