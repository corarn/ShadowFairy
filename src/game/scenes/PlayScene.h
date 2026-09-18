#pragma once
#include "system/IScene.h"
#include "system/SceneClassFactory.h"
#include "gameobject/gameobject.h"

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
};

REGISTER_CLASS(PlayScene)