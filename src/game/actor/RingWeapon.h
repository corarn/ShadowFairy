#pragma once
#include "gameobject/gameobject.h"

class Player;
class CStaticMeshRenderer;

// 2体を結ぶ線の上を往復する武器
// プレイヤーは往復中も動くので、座標ではなく「左からの距離」と「向き」で持ち、座標は毎フレーム計算する
class RingWeapon : public GameObject
{
public:
	explicit RingWeapon(SceneBase* scene);  // 親に SceneBase* を渡すのは GameObject の決まり

	void Init() override;
	void Update(uint64_t deltaTimeMicroseconds) override;
	void Draw(uint64_t deltaTimeMicroseconds) override;
	void Dispose() override;

	void SetPlayers(Player* left, Player* right);          // 生成後に呼ぶ（addGameObject は make_unique<T>(this) 固定）

	static constexpr const char* MESH_KEY = "RingWeapon";  // PlayScene がこの名前でモデルを預ける

	static constexpr float HIT_RADIUS = 0.2f;              // 当たり判定の大きさ

	static constexpr int DAMAGE = 10;                      // 1回通ったときに減らすHP

private:
	// 往復の両端（持ち主はシーン）
	Player* m_leftPlayer  = nullptr;
	Player* m_rightPlayer = nullptr;

	float m_distanceFromLeft = 0.0f;  // 左のプレイヤーからの距離
	float m_direction        = 1.0f;  // +1 = 右へ、-1 = 左へ

	CStaticMeshRenderer* m_meshRenderer = nullptr;  // 持ち主は MeshManager

	void UpdateMovement(uint64_t deltaTimeMicroseconds);  // 端に着いたら折り返す
	Vector3 ComputePosition() const;                      // 距離から線の上の座標を出す

	static constexpr float SPEED_PER_SECOND = 10.0f;
	static constexpr float MODEL_SCALE      = 0.2f;  // cylinder.obj（直径2m）を 0.4m の輪にする
};