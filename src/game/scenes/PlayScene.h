#pragma once
#include "system/IScene.h"
#include "system/SceneClassFactory.h"
#include "gameobject/gameobject.h"
#include "game/camera/FollowCamera.h"
#include "game/actor/EnemySpawner.h"
#include "game/effect/WorldFloatingLights.h"
#include "game/effect/TwinklingStars.h"
#include "game/effect/FallingPetals.h"
#include "game/effect/FlutteringButterflies.h"

class Player;
class RingWeapon;
class Enemy;
class HpBar;

// 遊ぶ画面。2体のプレイヤー・リング・敵・地面を作り、当たり判定とカメラを呼ぶ順番を決める
class PlayScene : public SceneBase
{
public:
	// コピー禁止
	PlayScene(const PlayScene&) = delete;
	PlayScene& operator = (const PlayScene&) = delete;

	explicit PlayScene();  // 引数を足したときの暗黙の型変換を防ぐ

	void Init() override;
	void Update(uint64_t deltaTimeMicroseconds) override;
	void Draw(uint64_t deltaTimeMicroseconds) override;
	void Dispose() override;

private:
	std::unique_ptr<FollowCamera> m_camera;  // 描画の前提を決める側なので、GameObject にせずシーンが持つ

	// 操作する2体（持ち主は m_gameobjects）。update でカメラの向きを配るために覚えておく
	Player* m_leftPlayer  = nullptr;
	Player* m_rightPlayer = nullptr;

	// 当たり判定で使う（持ち主は m_gameobjects）
	RingWeapon* m_ring = nullptr;

	// 共有HPの割合を毎フレーム渡す（持ち主は m_gameobjects）
	HpBar* m_hpBar = nullptr;

	std::unique_ptr<EnemySpawner> m_enemySpawner;  // 敵を出す係

	// 広場に浮かぶ粒（3D の後・UI の前に描く）
	WorldFloatingLights   m_ambientLights;           // 広場全体にただよう光の点
	TwinklingStars        m_twinklingStars;          // 空中でまたたく星
	FallingPetals         m_fallingPetals;           // 上から落ちてくる花びら
	FlutteringButterflies m_flutteringButterflies;   // ふらふら飛ぶ光る蝶

	static bool m_isResourceLoaded;  // MeshManager は消えないので、2回目のプレイで読み直さないための印
	
	void LoadResources();  // init から1回だけ呼ぶ

	void UpdateGameObjects(uint64_t deltaTimeMicroseconds);

	void DrawGameObjects(uint64_t deltaTimeMicroseconds, int firstLayer, int lastLayer);  // firstLayer〜lastLayer だけ描く（両方とも含む）

	void RegisterGmdlModel  // .gmdl のモデル1つの読み込みと登録
	(
		const char* meshKey,
		const char* modelPath
	);
};

REGISTER_CLASS(PlayScene)