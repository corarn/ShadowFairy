//----------------------------------------------------------------------------
//! @file  EnemySpawner.cpp
//! @brief 広場に敵を出すクラス EnemySpawner の実装
//----------------------------------------------------------------------------
#include "EnemySpawner.h"
#include <cmath>
#include "system/RandomEngine.h"
#include "game/actor/Enemy.h"
#include "game/field/Field.h"

namespace
{
	//============================================================================
	//! @name 敵の出し方
	//============================================================================
	//!@{

	//! 敵を置くレイヤー。0 が背景、1 が敵、2 がプレイヤー、3 が UI
	constexpr int ENEMY_LAYER = 1;

	//! 広場に同時に出せる敵の数
	constexpr int MAX_ALIVE_ENEMY_COUNT = 5;

	//!@}

	//----------------------------------------------------------------------------
	//! min 以上 max 未満のランダムな数
	//! @param  [in] min 一番小さい値
	//! @param  [in] max 一番大きい値（この値は出ない）
	//! @return min 以上 max 未満の数
	//! @detail RandomEngine では double で返るため、float に直します。
	//----------------------------------------------------------------------------
	float RandomRange(float min, float max)
	{
		return static_cast<float>(RandomEngine::Tls().UniformReal(min, max));
	}

}    // namespace

//----------------------------------------------------------------------------
//! 敵を作るシーンと、敵に渡すプレイヤーを指定した生成
//----------------------------------------------------------------------------
EnemySpawner::EnemySpawner(SceneBase* scene, Player* left, Player* right)
	: m_scene(scene), m_leftPlayer(left), m_rightPlayer(right)
{
}

//----------------------------------------------------------------------------
//! 倒れた敵を一覧から外し、足りないぶんの敵を出す
//----------------------------------------------------------------------------
void EnemySpawner::Update()
{
	ForgetDefeatedEnemies();

	// 同時に出せる数まで、出す敵が残っている限り出す
	while (static_cast<int>(m_enemies.size()) < MAX_ALIVE_ENEMY_COUNT && m_remainingSpawnCount > 0)
	{
		SpawnEnemy();
	}
}

//----------------------------------------------------------------------------
//! 今いる敵の一覧。当たり判定と HP バーで使う
//----------------------------------------------------------------------------
const std::vector<Enemy*>& EnemySpawner::GetEnemies() const
{
	return m_enemies;
}

//----------------------------------------------------------------------------
//! 全部の敵を出し終わり、全部倒したかを判定する。クリアの条件に使う
//----------------------------------------------------------------------------
bool EnemySpawner::IsAllDefeated() const
{
	return m_remainingSpawnCount == 0 && m_enemies.empty();
}

//----------------------------------------------------------------------------
//! 消える印が付いた敵を、一覧から外す
//----------------------------------------------------------------------------
void EnemySpawner::ForgetDefeatedEnemies()
{
	// 印が付いた敵は次のフレームでシーンから消えるため、ポインタを持ったままだと消えた敵を読んで止まる
	std::erase_if(m_enemies,
		[](const Enemy* enemy)
		{
			return enemy->IsDestroyed();
		});
}

//----------------------------------------------------------------------------
//! 敵を1体出す
//----------------------------------------------------------------------------
void EnemySpawner::SpawnEnemy()
{
	Enemy* enemy = m_scene->AddGameObject<Enemy>(ENEMY_LAYER);
	enemy->SetPosition(ComputeSpawnPosition());
	enemy->SetPlayers(m_leftPlayer, m_rightPlayer);

	m_enemies.push_back(enemy);
	m_remainingSpawnCount--;
}

//----------------------------------------------------------------------------
//! 敵を出す場所
//----------------------------------------------------------------------------
Vector3 EnemySpawner::ComputeSpawnPosition() const
{
	// 中心から見た向きと、中心からの距離を別々に決める
	const float angleRadians = RandomRange(0.0f, 2.0f * PI);
	// 距離をそのままランダムにすると、円の中心の近くに集まる。sqrt を通すと、円の中に同じ濃さで散らばる
	const float distance = Field::ARENA_RADIUS * std::sqrt(RandomRange(0.0f, 1.0f));

	const float x = Field::ARENA_CENTER_X + distance * std::cos(angleRadians);
	const float z = Field::ARENA_CENTER_Z + distance * std::sin(angleRadians);

	return Vector3(x, 0.0f, z);
}
