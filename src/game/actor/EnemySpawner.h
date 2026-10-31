#pragma once
#include <vector>
#include "system/commontypes.h"

class SceneBase;
class Player;
class Enemy;

// 敵を出す係。今いる数と、あと何体出すかを数えて、足りなければ広場の中に出す
class EnemySpawner
{
public:
	EnemySpawner(SceneBase* scene, Player* left, Player* right);

	void Update();  // 倒れた敵を忘れて、足りないぶんを出す

	const std::vector<Enemy*>& GetEnemies() const;  // 今いる敵（当たり判定で使う）
	bool IsAllDefeated() const;                     // 全部出しきって、全部倒したか（クリアの条件）

private:
	SceneBase* m_scene = nullptr;  // 敵を作るのはシーン（addGameObject）

	// 敵に渡す、追いかける候補の2体（持ち主はシーン）
	Player* m_leftPlayer  = nullptr;
	Player* m_rightPlayer = nullptr;

	std::vector<Enemy*> m_enemies;  // 今いる敵（持ち主はシーン）

	int m_remainingSpawnCount = TOTAL_ENEMY_COUNT;  // あと何体出すか。0 で止める

	void ForgetDefeatedEnemies();          // 倒れた敵の住所を消す
	void SpawnEnemy();                     // 1体出す
	Vector3 ComputeSpawnPosition() const;  // 広場の中のランダムな場所

	// 敵の数
	static constexpr int TOTAL_ENEMY_COUNT     = 10;  // 全部で
	static constexpr int MAX_ALIVE_ENEMY_COUNT = 5;   // 同時に
};