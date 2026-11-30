#pragma once
#include <vector>
#include "WorldParticles.h"

// 広場の上から落ちてくる花びら。横に揺れながら、くるくる回り、ひらひら裏返る
// 光ではないので、明るい床の上でも色が白く飛ばないよう、ふつうに重ねて描く
class FallingPetals : public WorldParticles
{
public:
	// 花びらの出し方。min〜max から、生まれるたびに乱数で選ぶ
	struct Settings
	{
		int m_count = 0;

		// 生まれる場所（この円柱の中）
		float m_spawnCenterX   = 0.0f;
		float m_spawnCenterZ   = 0.0f;
		float m_spawnRadius    = 0.0f;
		float m_minSpawnHeight = 0.0f;
		float m_maxSpawnHeight = 0.0f;

		float m_minFallSpeedPerSecond   = 0.0f;
		float m_maxFallSpeedPerSecond   = 0.0f;
		float m_minSwayAmplitude        = 0.0f;
		float m_maxSwayAmplitude        = 0.0f;
		float m_minSwayCycleSeconds     = 1.0f;
		float m_maxSwayCycleSeconds     = 1.0f;
		float m_minSpinRadiansPerSecond = 0.0f;  // 回る速さ。右回りか左回りかは乱数で決める
		float m_maxSpinRadiansPerSecond = 0.0f;
		float m_minFlipCycleSeconds     = 1.0f;  // 裏返って元に戻るまで
		float m_maxFlipCycleSeconds     = 1.0f;
		float m_minSize                 = 0.0f;
		float m_maxSize                 = 0.0f;
		float m_minPeakAlpha            = 0.0f;
		float m_maxPeakAlpha            = 0.0f;
		float m_minLifeSeconds          = 1.0f;  // 床に着く前に消えるよう、Respawn で短くすることがある
		float m_maxLifeSeconds          = 1.0f;
	};

	void Init(const Settings& petalSettings);

private:
	// 花びらだけが使う値（親の粒と同じ番号で並べる）
	struct Motion
	{
		Vector3 m_swayCenter    = Vector3(0.0f, 0.0f, 0.0f);  // 揺れの中心。落ちていく
		Vector3 m_swayDirection = Vector3(1.0f, 0.0f, 0.0f);  // 揺れる向き（地面に平行・長さ1）

		float m_fallSpeedPerSecond   = 0.0f;
		float m_swayAmplitude        = 0.0f;
		float m_swayCycleSeconds     = 1.0f;
		float m_spinRadiansPerSecond = 0.0f;  // マイナスなら逆回り
		float m_flipCycleSeconds     = 1.0f;

		float m_peakAlpha = 0.0f;
	};

	Settings m_settings;

	std::vector<Motion> m_motions;

	void Respawn(int index) override;
	void Move(int index, float deltaTimeSeconds) override;
};
