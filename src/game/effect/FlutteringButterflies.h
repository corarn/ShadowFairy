#pragma once
#include <vector>
#include "WorldParticles.h"

// 広場をふらふら飛ぶ光る蝶。羽ばたき（横幅を縮める）ながら、向きを少しずつ変えて進み、手すりの外には出ない
// 光は画像に描き込み、ふつうに重ねて描く（足し算だと明るい床の上で白く飛ぶので）
class FlutteringButterflies : public WorldParticles
{
public:
	// 蝶の出し方。min〜max から、生まれるたびに乱数で選ぶ
	struct Settings
	{
		int m_count = 0;

		// 生まれる場所（この円柱の中）。飛べる範囲も同じ円の中
		float m_spawnCenterX   = 0.0f;
		float m_spawnCenterZ   = 0.0f;
		float m_spawnRadius    = 0.0f;
		float m_minSpawnHeight = 0.0f;
		float m_maxSpawnHeight = 0.0f;

		float m_minSpeedPerSecond       = 0.0f;  // 横に進む速さ
		float m_maxSpeedPerSecond       = 0.0f;
		float m_minTurnRadiansPerSecond = 0.0f;  // 向きを変える一番の速さ
		float m_maxTurnRadiansPerSecond = 0.0f;
		float m_minTurnCycleSeconds     = 1.0f;  // 右へ曲がって左へ曲がって戻るまで
		float m_maxTurnCycleSeconds     = 1.0f;
		float m_minFlapCycleSeconds     = 1.0f;  // 羽を閉じて開くまで
		float m_maxFlapCycleSeconds     = 1.0f;
		float m_minBobAmplitude         = 0.0f;  // 上下の浮き沈みの幅
		float m_maxBobAmplitude         = 0.0f;
		float m_minBobCycleSeconds      = 1.0f;
		float m_maxBobCycleSeconds      = 1.0f;
		float m_minSize                 = 0.0f;
		float m_maxSize                 = 0.0f;
		float m_minPeakAlpha            = 0.0f;
		float m_maxPeakAlpha            = 0.0f;
		float m_minLifeSeconds          = 1.0f;
		float m_maxLifeSeconds          = 1.0f;
	};

	void Init(const Settings& butterflySettings);

private:
	// 蝶だけが使う値（親の粒と同じ番号で並べる）
	struct Motion
	{
		float m_x              = 0.0f;  // 地面の上の位置（高さは浮き沈みで決める）
		float m_z              = 0.0f;
		float m_baseHeight     = 0.0f;
		float m_headingRadians = 0.0f;  // 進む向き（x 軸から z 軸へ回る角度）

		float m_speedPerSecond       = 0.0f;
		float m_turnRadiansPerSecond = 0.0f;
		float m_turnCycleSeconds     = 1.0f;
		float m_flapCycleSeconds     = 1.0f;
		float m_bobAmplitude         = 0.0f;
		float m_bobCycleSeconds      = 1.0f;

		float m_peakAlpha = 0.0f;
	};

	Settings m_settings;

	std::vector<Motion> m_motions;

	void Respawn(int index) override;
	void Move(int index, float deltaTimeSeconds) override;

	void SteerInsideArena(Motion& motion, float deltaTimeSeconds) const;  // 円の外に出たら、真ん中へ向きを変える
};
