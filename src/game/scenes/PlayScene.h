#pragma once
#include "system/IScene.h"
#include "system/SceneClassFactory.h"
#include "gameobject/gameobject.h"
#include "game/camera/FollowCamera.h"

class Player;

class PlayScene : public SceneBase
{
public:
	// @brief コピー禁止
	PlayScene(const PlayScene&) = delete;
	PlayScene& operator = (const PlayScene&) = delete;

	// 引数を足したときに暗黙の型変換が起きないよう、慣習として explicit を付けている
	explicit PlayScene();

	void init() override;
	void update(uint64_t deltatime) override;
	void draw(uint64_t deltatime) override;
	void dispose() override;

private:
	// カメラは gameobject にせずシーンが持つ。描画の前提を決める側だから
	std::unique_ptr<FollowCamera> camera;

	// ---操作する２体。持ち主は m_gameobjects なので、ここは借りているだけ---
	// init で作ったあとも、update でカメラの向きを配るために覚えておく
	Player* leftFairy  = nullptr;
	Player* rightFairy = nullptr;

	// モデルとシェーダーをGPUに用意。 init から1回だけ呼ぶ
	void LoadResources();

	void UpdateGameObjects(uint64_t deltatime);

	void DrawGameObjects(uint64_t deltatime);

	// モデル1つ分の読み込みと登録。モデルが増えるたびに同じ6行を書かないため
	// テクスチャの置き場所はモデルごとに違うので、呼ぶ側から受け取る
	void RegisterModel(const char* meshKey, const char* modelPath, const char* textureDir);
};

REGISTER_CLASS(PlayScene)