#include "EnemySpawner.h"
#include <cmath>  // std::sin, std::cos, std::sqrt
#include "system/RandomEngine.h"
#include "game/actor/Enemy.h"
#include "game/field/Field.h"

namespace
{
	// レイヤー：0=背景 1=敵 2=プレイヤー 3=UI
	constexpr int ENEMY_LAYER = 1;

	// 敵の数
	constexpr int MAX_ALIVE_ENEMY_COUNT = 5;  // 同時に

	// RandomEngine は double で返すので float に直す
	float RandomRange(float min, float max)
	{
		return static_cast<float>(RandomEngine::Tls().UniformReal(min, max));
	}
}

EnemySpawner::EnemySpawner(SceneBase* scene, Player* left, Player* right)
	: m_scene(scene), m_leftPlayer(left), m_rightPlayer(right)
{
}

void EnemySpawner::Update()
{
	ForgetDefeatedEnemies();

	// 同時に出せる数まで、残りがあるかぎり出す
	while (static_cast<int>(m_enemies.size()) < MAX_ALIVE_ENEMY_COUNT && m_remainingSpawnCount > 0)
	{
		SpawnEnemy();
	}
}

const std::vector<Enemy*>& EnemySpawner::GetEnemies() const
{
	return m_enemies;
}

bool EnemySpawner::IsAllDefeated() const
{
	// 出す残りがあるうち・広場に敵がいるうちはクリアではない
	return m_remainingSpawnCount == 0 && m_enemies.empty();
}

void EnemySpawner::ForgetDefeatedEnemies()
{
	// 次のフレームで本棚から消えるので、住所を持ったままだと落ちる
	std::erase_if(m_enemies,
		[](const Enemy* enemy)
		{
			return enemy->IsDestroyed();
		});
}

void EnemySpawner::SpawnEnemy()
{
	Enemy* enemy = m_scene->AddGameObject<Enemy>(ENEMY_LAYER);
	enemy->SetPosition(ComputeSpawnPosition());
	enemy->SetPlayers(m_leftPlayer, m_rightPlayer);

	m_enemies.push_back(enemy);
	m_remainingSpawnCount--;
}

Vector3 EnemySpawner::ComputeSpawnPosition() const
{
	// 向き（どちらへ）と、中心からの距離（どれだけ）を別々に決める
	const float angleRadians = RandomRange(0.0f, 2.0f * PI);
	const float distance = Field::ARENA_RADIUS * std::sqrt(RandomRange(0.0f, 1.0f));  // sqrt がないと中心に集まる

	const float x = Field::ARENA_CENTER_X + distance * std::cos(angleRadians);
	const float z = Field::ARENA_CENTER_Z + distance * std::sin(angleRadians);

	return Vector3(x, 0.0f, z);
}