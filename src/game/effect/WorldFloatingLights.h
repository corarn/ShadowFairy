#pragma once
#include <vector>
#include "WorldParticles.h"

// 広場をただよう丸い光の点。ゆっくり上がりながら横に揺れ、ふわっと現れてふわっと消える
// 動き方はタイトルの FloatingLights（画面のピクセル）と同じで、単位だけメートルにしたもの
class WorldFloatingLights : public WorldParticles
{
public:
	// 粒の出し方。min〜max から、生まれるたびに乱数で選ぶ
	struct Settings
	{
		int m_count = 0;

		// 生まれる場所（この円柱の中）
		float m_spawnCenterX   = 0.0f;
		float m_spawnCenterZ   = 0.0f;
		float m_spawnRadius    = 0.0f;
		float m_minSpawnHeight = 0.0f;
		float m_maxSpawnHeight = 0.0f;

		float m_minRiseSpeedPerSecond = 0.0f;  // マイナスなら下がる
		float m_maxRiseSpeedPerSecond = 0.0f;
		float m_minSwayAmplitude      = 0.0f;
		float m_maxSwayAmplitude      = 0.0f;
		float m_minSwayCycleSeconds   = 1.0f;
		float m_maxSwayCycleSeconds   = 1.0f;
		float m_minSize               = 0.0f;
		float m_maxSize               = 0.0f;
		float m_minPeakAlpha          = 0.0f;
		float m_maxPeakAlpha          = 0.0f;
		float m_minLifeSeconds        = 1.0f;
		float m_maxLifeSeconds        = 1.0f;
	};

	void Init(const Settings& lightSettings);

private:
	// 光の点だけが使う値（親の粒と同じ番号で並べる）
	struct Motion
	{
		Vector3 m_swayCenter    = Vector3(0.0f, 0.0f, 0.0f);  // 揺れの中心。上がっていく
		Vector3 m_swayDirection = Vector3(1.0f, 0.0f, 0.0f);  // 揺れる向き（地面に平行・長さ1）

		float m_riseSpeedPerSecond = 0.0f;
		float m_swayAmplitude      = 0.0f;
		float m_swayCycleSeconds   = 1.0f;

		float m_peakAlpha = 0.0f;  // 一生の真ん中で一番明るくなる濃さ
	};

	Settings m_settings;

	std::vector<Motion> m_motions;

	void Respawn(int index) override;
	void Move(int index, float deltaTimeSeconds) override;
};
