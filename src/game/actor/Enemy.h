#pragma once
#include "gameobject/gameobject.h"

class CStaticMeshRenderer;

class Enemy : public gameobject
{
public:
	// シーンから生成される。親に SceneBase* を渡すのは gameobject の決まり
	explicit Enemy(SceneBase* scene) : gameobject(scene)
	{
	}

	void init() override;
	void update(uint64_t deltatime) override;
	void draw(uint64_t deltatime) override;
	void dispose() override;

	// 使うモデルの登録名。
	static constexpr const char* MESH_KEY = "Enemy";

private:

	// 描画に使うモデル。持ち主は MeshManager
	CStaticMeshRenderer* meshRenderer = nullptr;

	// モデルの大きさ
	static constexpr float MODEL_SCALE = 0.4f;
};