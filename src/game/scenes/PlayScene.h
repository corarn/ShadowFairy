//----------------------------------------------------------------------------
//! @file  PlayScene.h
//! @brief 遊ぶ画面 PlayScene の宣言
//----------------------------------------------------------------------------
#pragma once
#include "system/IScene.h"    // 基底クラス SceneBase
#include "system/SceneClassFactory.h"
#include "gameobject/gameobject.h"
#include "game/camera/FollowCamera.h"             // std::unique_ptr で持つ型 FollowCamera
#include "game/actor/EnemySpawner.h"              // std::unique_ptr で持つ型 EnemySpawner
#include "game/effect/WorldFloatingLights.h"      // 値メンバーの型 WorldFloatingLights
#include "game/effect/TwinklingStars.h"           // 値メンバーの型 TwinklingStars
#include "game/effect/FallingPetals.h"            // 値メンバーの型 FallingPetals
#include "game/effect/FlutteringButterflies.h"    // 値メンバーの型 FlutteringButterflies

//! 操作する2体。ポインタで持つだけなので、完全な定義は game/actor/Player.h にある
class Player;

//! 2体の間を往復するリング。ポインタで持つだけなので、完全な定義は game/actor/RingWeapon.h にある
class RingWeapon;

//! 敵。ポインタで扱うだけなので、完全な定義は game/actor/Enemy.h にある
class Enemy;

//! 共有 HP のバー。ポインタで持つだけなので、完全な定義は game/ui/HpBar.h にある
class HpBar;

//============================================================================
//! 遊ぶ画面
//! @detail 2体のプレイヤー・リング・敵・ステージを作り、当たり判定とカメラを呼ぶ順番を決めます。
//============================================================================
class PlayScene : public SceneBase
{
public:
	//--------------------------------------------------------------
	//! @name 初期化
	//--------------------------------------------------------------
	//!@{

	//! コピーで作れなくする
	PlayScene(const PlayScene&) = delete;
	PlayScene& operator = (const PlayScene&) = delete;    //!< コピーで代入できなくする

	//  何もしない。物は Init で作る
	//! @detail explicit は、引数を足したときに暗黙の型変換を防ぐために付けています。
	explicit PlayScene();

	//!@}
	//--------------------------------------------------------------
	//! @name SceneBase の継承関数
	//--------------------------------------------------------------
	//!@{

	//  モデルとシェーダーを読み込み、ステージ・プレイヤー・リング・カメラ・UI・広場の粒を作る
	void Init() override;

	//  物を動かし、当たり判定を調べ、クリアとゲームオーバーを判定し、カメラを動かす
	//! @param [in] deltaTimeMicroseconds 前のフレームからの経過時間（マイクロ秒）
	void Update(uint64_t deltaTimeMicroseconds) override;

	//  3D の物、広場の粒、UI の順に描く
	//! @param [in] deltaTimeMicroseconds 前のフレームからの経過時間（マイクロ秒）
	void Draw(uint64_t deltaTimeMicroseconds) override;

	//  広場の粒が GPU に作ったものを手放す
	void Dispose() override;

	//!@}

private:
	//--------------------------------------------------------------
	//! @name 所有する部品
	//--------------------------------------------------------------
	//!@{

	//! カメラ。描画の前提を決める側なので、GameObject にせず、シーンで持つ
	std::unique_ptr<FollowCamera> m_camera;

	//!@}
	//--------------------------------------------------------------
	//! @name 借りている部品
	//--------------------------------------------------------------
	//!@{

	//! 左のプレイヤー。持ち主は m_gameobjects。Update でカメラの向きを渡すために持つ
	Player* m_leftPlayer  = nullptr;
	Player* m_rightPlayer = nullptr;    //!< 右のプレイヤー。左と同じく、カメラの向きを渡すために持つ

	RingWeapon* m_ring = nullptr;    //!< 当たり判定で使う。持ち主は m_gameobjects

	HpBar* m_hpBar = nullptr;    //!< 共有 HP の割合を毎フレーム渡す。持ち主は m_gameobjects

	//!@}
	//--------------------------------------------------------------
	//! @name 所有する部品
	//--------------------------------------------------------------
	//!@{

	std::unique_ptr<EnemySpawner> m_enemySpawner;    //!< 敵を出すクラス

	//! 広場全体を漂う光の点。広場に浮かぶ粒は全部、3D の物の後、UI の前に描く
	WorldFloatingLights   m_ambientLights;
	TwinklingStars        m_twinklingStars;           //!< 空中でまたたく星
	FallingPetals         m_fallingPetals;            //!< 上から落ちてくる花びら
	FlutteringButterflies m_flutteringButterflies;    //!< ふらふら飛ぶ光る蝶

	//!@}
	//--------------------------------------------------------------
	//! @name 状態値
	//--------------------------------------------------------------
	//!@{

	//! モデルとシェーダーを読み込んだか
	//! MeshManager の中身はシーンが変わっても残るため、2回目のプレイで読み直さないように使う
	static bool m_isResourceLoaded;

	//!@}
	//--------------------------------------------------------------
	//! @name 内部処理
	//--------------------------------------------------------------
	//!@{

	//  モデルとシェーダーを読み込み、登録する。Init から1回だけ呼ぶ
	void LoadResources();

	//  消える印がない物を動かし、印がある物を取り除き、追加待ちの物を加える
	//! @param [in] deltaTimeMicroseconds 前のフレームからの経過時間（マイクロ秒）
	void UpdateGameObjects(uint64_t deltaTimeMicroseconds);

	//  firstLayer〜lastLayer のレイヤーの物だけを描く。firstLayer と lastLayer も含む
	//! @param [in] deltaTimeMicroseconds 前のフレームからの経過時間（マイクロ秒）
	//! @param [in] firstLayer            描く最初のレイヤー
	//! @param [in] lastLayer             描く最後のレイヤー
	void DrawGameObjects
	(
		uint64_t deltaTimeMicroseconds, 
		int firstLayer,
		int lastLayer
	);

	//  .gmdl のモデルを1つ読み込み、MeshManager に登録する
	//! @param [in] meshKey   登録名
	//! @param [in] modelPath .gmdl のファイルのパス
	void RegisterGmdlModel
	(
		const char* meshKey,
		const char* modelPath
	);

	//!@}
};

REGISTER_CLASS(PlayScene)
