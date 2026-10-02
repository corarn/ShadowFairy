#pragma once
#include "gameobject/gameobject.h"

class Player;
class CStaticMeshRenderer;

class Enemy : public gameobject
{
public:
	// シーンから生成される。親に SceneBase* を渡すのは gameobject の決まり
	explicit Enemy(SceneBase* scene);

	void init() override;
	void update(uint64_t deltatime) override;
	void draw(uint64_t deltatime) override;
	void dispose() override;

	// 追いかける候補の2体をもらう
	void SetPlayers(Player* left, Player* right);

	// 使うモデルの登録名。
	static constexpr const char* MESH_KEY = "Enemy";

private:

	// 描画に使うモデル。持ち主は MeshManager
	CStaticMeshRenderer* meshRenderer = nullptr;

	// 追いかける候補の2体（持ち主はシーン）
	Player* leftFairy  = nullptr;
	Player* rightFairy = nullptr;

	// 近いほうの妖精を返す
	Player* FindNearestPlayer() const;  

	// モデルの大きさ
	static constexpr float MODEL_SCALE = 0.4f;
};