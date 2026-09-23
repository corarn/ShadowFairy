#pragma once
#include "gameobject/gameobject.h"

class Player;
class CStaticMeshRenderer;

// 2体の妖精を結ぶ線の上を往復する武器
// 位置を座標で持たず、「左の妖精から測った距離」と「進む向き」だけで持つ。
// 妖精は往復中も動き続けるので、座標を持つ渡船から外れてしまう。
// 座標は毎フレーム計算しなおす
class RingWeapon : public gameobject
{
public:
	// シーンから生成される。親に SceneBase* を渡すのは gameobject の決まり
	explicit RingWeapon(SceneBase* scene) : gameobject(scene)
	{
	}

	void init() override;
	void update(uint64_t deltatime) override;
	void draw(uint64_t deltatime) override;
	void dispose() override;

	// 生成後に PlayScene が呼ぶ。往復の両端になる2体を借りる。
	// コンストラクタで渡せないのは、addGameObject が make_unique<T>(this)固定だから
	void SetPlayers(Player* left, Player* right);

	// 使うモデルの登録名。PlayScene がこの名前で MeshManager に登録する。
	static constexpr const char* MESH_KEY = "RingWeapon";

private:
	// ---往復の両端。持ち主はシーンなので、ここは借りているだけ---
	Player* leftFairy  = nullptr;
	Player* rightFairy = nullptr;

	// 左の妖精から測った距離。これと向きの2つだけで、リングの位置が決まる
	float distanceFromLeft = 0.0f;

	// +1.0 = 右の妖精へ進む、 -1.0f = 左の妖精へ進む
	float direction = 1.0f;

	// 描画に使うモデル。持ち主は MeshManager なので、ここは借りているだけ
	CStaticMeshRenderer* meshRenderer = nullptr;

	// 距離と向きを進める。端についたら折り返す。update から呼ぶ
	void UpdateMovement(uint64_t deltatime);

	// 今の距離から、2体を結ぶ線の上の座標を計算する
	Vector3 ComputePosition() const;

	// 1秒あたりに進む距離。PER_SECは単位
	static constexpr float SPEED_PER_SEC = 10.0f;

	// cylinder.obj は直径２ｍ・高さ１ｍ。妖精（1.2ｍ）が扱う輪として0.4ｍにする
	static constexpr float MODEL_SCALE = 0.2f;
};