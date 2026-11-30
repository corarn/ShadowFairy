#pragma once
#include <vector>
#include "WorldParticles.h"

// 広場の空中で、その場でまたたく星。パッと明るくなってすぐ消え、光るときに少しふくらむ
class TwinklingStars : public WorldParticles
{
public:
	// 星の出し方。min〜max から、生まれるたびに乱数で選ぶ
	struct Settings
	{
		int m_count = 0;

		// 生まれる場所（この円柱の中）
		float m_spawnCenterX   = 0.0f;
		float m_spawnCenterZ   = 0.0f;
		float m_spawnRadius    = 0.0f;
		float m_minSpawnHeight = 0.0f;
		float m_maxSpawnHeight = 0.0f;

		float m_minSize        = 0.0f;  // 一番光ったときの大きさ
		float m_maxSize        = 0.0f;
		float m_minPeakAlpha   = 0.0f;
		float m_maxPeakAlpha   = 0.0f;
		float m_minLifeSeconds = 1.0f;
		float m_maxLifeSeconds = 1.0f;
	};

	void Init(const Settings& starSettings);

private:
	// 星だけが使う値（親の粒と同じ番号で並べる）
	struct Motion
	{
		float m_peakSize  = 0.0f;
		float m_peakAlpha = 0.0f;
	};

	Settings m_settings;

	std::vector<Motion> m_motions;

	void Respawn(int index) override;
	void Move(int index, float deltaTimeSeconds) override;  // 場所は動かさず、明るさと大きさだけ変える
};
