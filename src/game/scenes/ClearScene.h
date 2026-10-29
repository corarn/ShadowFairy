#pragma once
#include <memory>
#include "system/IScene.h"
#include "system/SceneClassFactory.h"
#include "gameobject/gameobject.h"  // 使わんけど、SceneBase が消えるときに中身が要る
#include "system/CSprite.h"

class ClearScene : public SceneBase
{
public:
	// コピー禁止
	ClearScene(const ClearScene&) = delete;
	ClearScene& operator = (const ClearScene&) = delete;

	explicit ClearScene();

	void Init() override;
	void Update(uint64_t deltaTimeMicroseconds) override;
	void Draw(uint64_t deltaTimeMicroseconds) override;
	void Dispose() override;

private:
	std::unique_ptr<CSprite> m_clearText;
	std::unique_ptr<CSprite> m_pressSpace;
};

REGISTER_CLASS(ClearScene)