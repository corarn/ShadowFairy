#pragma once
#include <memory>
#include "system/IScene.h"
#include "system/SceneClassFactory.h"
#include "gameobject/gameobject.h"  // 使わんけど、SceneBase が消えるときに中身が要る
#include "system/CSprite.h"

class GameOverScene : public SceneBase
{
public:
	// コピー禁止
	GameOverScene(const GameOverScene&) = delete;
	GameOverScene& operator = (const GameOverScene&) = delete;

	explicit GameOverScene();

	void Init() override;
	void Update(uint64_t deltaTimeMicroseconds) override;
	void Draw(uint64_t deltaTimeMicroseconds) override;
	void Dispose() override;

private:
	std::unique_ptr<CSprite> m_gameOverText;
	std::unique_ptr<CSprite> m_pressSpace;
};

REGISTER_CLASS(GameOverScene)