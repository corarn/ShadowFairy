//----------------------------------------------------------------------------
//! @file  EnemySpawner.h
//! @brief 広場に敵を出すクラス EnemySpawner の宣言
//----------------------------------------------------------------------------
#pragma once
#include <vector>                   // 値メンバーの型 std::vector
#include "system/commontypes.h"     // 引数と戻り値の型 Vector3

class SceneBase;
class Player;
class Enemy;

//============================================================================
//! 広場に敵を出すクラス
//! @detail 今いる敵の数と、あと何体出すかを数え、同時に出せる数より少なければ広場の中に出します。
//============================================================================
class EnemySpawner
{
public:
	//  敵を作るシーンと、敵に渡すプレイヤーを指定した生成
	//! @param [in] scene 敵を作るシーン
	//! @param [in] left  左のプレイヤー。持ち主はシーン
	//! @param [in] right 右のプレイヤー。持ち主はシーン
	EnemySpawner(SceneBase* scene, Player* left, Player* right);

	//  倒れた敵を一覧から外し、足りないぶんの敵を出す
	void Update();

	//  今いる敵の一覧。当たり判定と HP バーで使う
	const std::vector<Enemy*>& GetEnemies() const;

	//  全部の敵を出し終わり、全部倒したかを判定する。クリアの条件に使う
	//! @retval true  全部倒した
	//! @retval false まだ出していない敵か、広場に残っている敵がいる
	bool IsAllDefeated() const;

private:
	SceneBase* m_scene = nullptr;  //!< 敵を作る（addGameObject を呼ぶ）シーン

	// 敵に渡す、追いかける候補の2体。持ち主はシーン
	Player* m_leftPlayer  = nullptr;
	Player* m_rightPlayer = nullptr;

	std::vector<Enemy*> m_enemies;  //!< 今いる敵。持ち主はシーン

	int m_remainingSpawnCount = TOTAL_ENEMY_COUNT;  //!< あと何体出すか。0 で出すのをやめる

	//  消える印が付いた敵を、一覧から外す
	void ForgetDefeatedEnemies();

	//  敵を1体出す
	void SpawnEnemy();

	//  敵を出す場所
	//! @return 広場の中のランダムな位置。高さは 0
	Vector3 ComputeSpawnPosition() const;

	//! 1回のプレイで出す敵の数。メンバーの最初の値（宣言の = ）に使うため、.h に置く
	static constexpr int TOTAL_ENEMY_COUNT = 10;
};
