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

	// 使うモデルの登録名
	static constexpr const char* MESH_KEY = "Enemy";

private:

	// 描画に使うモデル。持ち主は MeshManager
	CStaticMeshRenderer* meshRenderer = nullptr;

	// 追いかける候補の2体（持ち主はシーン）
	Player* leftPlayer  = nullptr;
	Player* rightPlayer = nullptr;

	Player* FindNearestPlayer() const;  // 近いほうを選ぶ

	void LookAtTarget();                      // 近いほうにすぐに向く
	void UpdateMove(uint64_t deltatime);      // 進む

	// 見た目
	static constexpr float MODEL_SCALE = 0.4f;

	// 振り向き
	static constexpr float MIN_TARGET_DISTANCE_M = 0.01f;  // 近いと向きが決まらない

	// 進む・止まる
	static constexpr float MOVE_SPEED_PER_SEC = 3.0f;  // 速度
	static constexpr float BODY_RADIUS_M      = 0.4f;  // 当たりの大きさ
};