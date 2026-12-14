//----------------------------------------------------------------------------
//! @file  WorldFloatingLights.cpp
//! @brief 広場を漂う丸い光の点 WorldFloatingLights の実装
//----------------------------------------------------------------------------
#include "WorldFloatingLights.h"

#include <cmath>

#include "system/RandomEngine.h"

namespace
{
	constexpr const char* LIGHT_DOT_PATH = "assets/texture/effect/light_dot.png";

	//! 光の点の色。薄紫・桃色・淡い橙
	//! 白では雪に見えたため、広場のランタンの明かりの色にして落ち着かせた
	const std::vector<Color> LIGHT_COLORS =
	{
		Color(0.85f, 0.70f, 1.00f, 1.0f),
		Color(1.00f, 0.75f, 0.95f, 1.0f),
		Color(1.00f, 0.72f, 0.40f, 1.0f),
	};
	const int LIGHT_COLOR_COUNT = static_cast<int>(LIGHT_COLORS.size());

}    // namespace

//----------------------------------------------------------------------------
//! 光の点を作り、全部の光の点を出す
//----------------------------------------------------------------------------
void WorldFloatingLights::Init(const Settings& lightSettings)
{
	m_settings = lightSettings;

	// CreateParticles の中で Respawn と Move が呼ばれるため、自分の配列を先に用意する
	// 順番が逆だと、まだない番号に書き込んで止まる
	m_motions.resize(m_settings.m_count);
	CreateParticles(m_settings.m_count, LIGHT_DOT_PATH, ParticleBlend::Additive);
}

//----------------------------------------------------------------------------
//! index 番目を、出たばかりの光の点にする
//----------------------------------------------------------------------------
void WorldFloatingLights::Respawn(int index)
{
	Particle& particle = GetParticle(index);
	Motion&   motion   = m_motions[index];

	motion.m_swayCenter = RandomPointInCylinder(m_settings.m_spawnCenterX, m_settings.m_spawnCenterZ, m_settings.m_spawnRadius, m_settings.m_minSpawnHeight, m_settings.m_maxSpawnHeight);

	// 全部が同じ向きに揺れると、風に流されているように見えるため、揺れる向きも光の点ごとに変える
	const float swayAngleRadians = RandomRange(0.0f, 2.0f * PI);
	motion.m_swayDirection       = Vector3(std::cos(swayAngleRadians), 0.0f, std::sin(swayAngleRadians));

	motion.m_riseSpeedPerSecond = RandomRange(m_settings.m_minRiseSpeedPerSecond, m_settings.m_maxRiseSpeedPerSecond);
	motion.m_swayAmplitude      = RandomRange(m_settings.m_minSwayAmplitude, m_settings.m_maxSwayAmplitude);
	motion.m_swayCycleSeconds   = RandomRange(m_settings.m_minSwayCycleSeconds, m_settings.m_maxSwayCycleSeconds);
	motion.m_peakAlpha          = RandomRange(m_settings.m_minPeakAlpha, m_settings.m_maxPeakAlpha);

	particle.m_size        = RandomRange(m_settings.m_minSize, m_settings.m_maxSize);
	particle.m_lifeSeconds = RandomRange(m_settings.m_minLifeSeconds, m_settings.m_maxLifeSeconds);
	particle.m_color       = LIGHT_COLORS[RandomEngine::Tls().UniformInt(0, LIGHT_COLOR_COUNT - 1)];
}

//----------------------------------------------------------------------------
//! index 番目を1フレームぶん上げ、揺らし、濃さを変える
//----------------------------------------------------------------------------
void WorldFloatingLights::Move(int index, float deltaTimeSeconds)
{
	Particle& particle = GetParticle(index);
	Motion&   motion   = m_motions[index];

	motion.m_swayCenter.y += motion.m_riseSpeedPerSecond * deltaTimeSeconds;

	// 揺れは、中心 + 揺れる向き × 揺れる幅 × sin
	const float swayOffset = motion.m_swayAmplitude * std::sin((2.0f * PI / motion.m_swayCycleSeconds) * particle.m_ageSeconds);
	particle.m_position    = motion.m_swayCenter + motion.m_swayDirection * swayOffset;

	// 寿命を 0〜1 に直し、sin の山1つで濃さを変える。ふわっと現れて、ふわっと消える
	const float lifeProgress = particle.m_ageSeconds / particle.m_lifeSeconds;
	particle.m_alpha         = motion.m_peakAlpha * std::sin(PI * lifeProgress);
}
