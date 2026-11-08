#pragma once
#include <cstdint>
#include <memory>
#include <vector>
#include "gameobject/gameobject.h"
#include "system/CSprite.h"

class Enemy;
class FollowCamera;

// 今いる敵1体ずつの頭の上に、HP の割合を小さいバーで出す（1本を敵の数だけ描き回す）
class EnemyHpBar : public GameObject
{
public:
	explicit EnemyHpBar(SceneBase* scene);

	void Init() override;
	void Update(uint64_t deltaTimeMicroseconds) override;
	void Draw(uint64_t deltaTimeMicroseconds) override;
	void Dispose() override;

	void SetEnemies(const std::vector<Enemy*>& enemies);  // 作った直後に1回。一覧の住所を覚える
	void SetCamera(const FollowCamera* camera);           // 作った直後に1回

private:
	std::unique_ptr<CSprite> m_background;  // 白い画像。色はマテリアルで掛ける
	std::unique_ptr<CSprite> m_gauge;       // 同じ白い画像
	std::unique_ptr<CSprite> m_chip;        // 同じ白い画像。減ったぶんを白く残す

	const std::vector<Enemy*>* m_enemies = nullptr;  // 持ち主は EnemySpawner
	const FollowCamera* m_camera         = nullptr;  // 持ち主はシーン
};