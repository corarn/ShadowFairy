#include "WorldFloatingLights.h"
#include <cmath>                    // std::sin, std::cos, std::sqrt
#include "system/RandomEngine.h"

namespace
{
	constexpr const char* LIGHT_DOT_PATH = "assets/texture/effect/light_dot.png";

	// 粒の色（薄紫・桃色・白）。タイトルの FloatingLights と同じ色にして、同じ世界に見せる
	const std::vector<Color> LIGHT_COLORS =
	{
		Color(0.85f, 0.70f, 1.00f, 1.0f),
		Color(1.00f, 0.75f, 0.95f, 1.0f),
		Color(1.00f, 1.00f, 1.00f, 1.0f),
	};
	const int LIGHT_COLOR_COUNT = static_cast<int>(LIGHT_COLORS.size());
}

void WorldFloatingLights::Init(const Settings& lightSettings)
{
	m_settings = lightSettings;

	// 親が CreateParticles の中で Respawn と Move を呼ぶので、自分の列を先に用意する（逆だと無い番号を書いて落ちる）
	m_motions.resize(m_settings.m_count);
	CreateParticles(m_settings.m_count, LIGHT_DOT_PATH);
}

void WorldFloatingLights::Respawn(int index)
{
	Particle& particle = GetParticle(index);
	Motion&   motion   = m_motions[index];

	// 円の中にむらなく散らす（半径は平方根をとらないと中心に集まる）
	const float angleRadians = RandomRange(0.0f, 2.0f * PI);
	const float radiusRatio  = std::sqrt(RandomRange(0.0f, 1.0f));
	motion.m_swayCenter.x    = m_settings.m_spawnCenterX + m_settings.m_spawnRadius * radiusRatio * std::cos(angleRadians);
	motion.m_swayCenter.y    = RandomRange(m_settings.m_minSpawnHeight, m_settings.m_maxSpawnHeight);
	motion.m_swayCenter.z    = m_settings.m_spawnCenterZ + m_settings.m_spawnRadius * radiusRatio * std::sin(angleRadians);

	// 揺れる向きも粒ごとに変える（全部が同じ向きに揺れると、風に流されているように見える）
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

void WorldFloatingLights::Move(int index, float deltaTimeSeconds)
{
	Particle& particle = GetParticle(index);
	Motion&   motion   = m_motions[index];

	motion.m_swayCenter.y += motion.m_riseSpeedPerSecond * deltaTimeSeconds;

	// 揺れ = 中心 + 揺れる向き × 振れ幅 × sin
	const float swayOffset = motion.m_swayAmplitude * std::sin((2.0f * PI / motion.m_swayCycleSeconds) * particle.m_ageSeconds);
	particle.m_position    = motion.m_swayCenter + motion.m_swayDirection * swayOffset;

	// 一生を 0〜1 にして sin の山1つ（ふわっと現れて、ふわっと消える）
	const float lifeProgress = particle.m_ageSeconds / particle.m_lifeSeconds;
	particle.m_alpha         = motion.m_peakAlpha * std::sin(PI * lifeProgress);
}
