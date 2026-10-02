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

	float targetAngleRad = 0.0f;  // 向きたい角度

	Player* FindNearestPlayer() const;  // 近いほうの妖精を返す

	void UpdateTargetAngle();                 // 近いほうの妖精に向く角度を決める
	void UpdateRotation(uint64_t deltatime);  // 向きたい角度へ少しずつ回る

	static constexpr float MODEL_SCALE = 0.4f;

	static constexpr float TURN_SPEED_DEG_PER_SEC = 90.0f;  // 1秒で回れる角度
	static constexpr float MIN_TARGET_DISTANCE_M  = 0.01f;  // 近いと向きが決まらない
};