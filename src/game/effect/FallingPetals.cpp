#include "FallingPetals.h"
#include <algorithm>                // std::min
#include <cmath>                    // std::sin, std::cos, std::abs
#include "system/RandomEngine.h"

namespace
{
	constexpr const char* PETAL_PATH = "assets/texture/effect/petal.png";

	// 花びらの色（桃色・桃色がかった薄紫）。タイトルの絵の花びらの色に合わせた
	const std::vector<Color> PETAL_COLORS =
	{
		Color(1.00f, 0.72f, 0.85f, 1.0f),
		Color(0.92f, 0.70f, 1.00f, 1.0f),
	};
	const int PETAL_COLOR_COUNT = static_cast<int>(PETAL_COLORS.size());

	// 生まれてから見えるまで・消え始めてから消えるまで。短いとパッと出て消えるように見える
	constexpr float FADE_SECONDS = 1.0f;

	// 一番裏返ったときの横幅（元の何倍か）。0 にすると線になって一瞬消えて見える
	constexpr float MIN_WIDTH_SCALE = 0.2f;
}

void FallingPetals::Init(const Settings& petalSettings)
{
	m_settings = petalSettings;

	// 親が CreateParticles の中で Respawn と Move を呼ぶので、自分の列を先に用意する（逆だと無い番号を書いて落ちる）
	m_motions.resize(m_settings.m_count);
	CreateParticles(m_settings.m_count, PETAL_PATH, ParticleBlend::AlphaBlend);
}

void FallingPetals::Respawn(int index)
{
	Particle& particle = GetParticle(index);
	Motion&   motion   = m_motions[index];

	motion.m_swayCenter = RandomPointInCylinder(m_settings.m_spawnCenterX, m_settings.m_spawnCenterZ, m_settings.m_spawnRadius, m_settings.m_minSpawnHeight, m_settings.m_maxSpawnHeight);

	// 揺れる向きも花びらごとに変える（全部が同じ向きに揺れると、風に流されているように見える）
	const float swayAngleRadians = RandomRange(0.0f, 2.0f * PI);
	motion.m_swayDirection       = Vector3(std::cos(swayAngleRadians), 0.0f, std::sin(swayAngleRadians));

	motion.m_fallSpeedPerSecond = RandomRange(m_settings.m_minFallSpeedPerSecond, m_settings.m_maxFallSpeedPerSecond);
	motion.m_swayAmplitude      = RandomRange(m_settings.m_minSwayAmplitude, m_settings.m_maxSwayAmplitude);
	motion.m_swayCycleSeconds   = RandomRange(m_settings.m_minSwayCycleSeconds, m_settings.m_maxSwayCycleSeconds);
	motion.m_flipCycleSeconds   = RandomRange(m_settings.m_minFlipCycleSeconds, m_settings.m_maxFlipCycleSeconds);
	motion.m_peakAlpha          = RandomRange(m_settings.m_minPeakAlpha, m_settings.m_maxPeakAlpha);

	// 右回りと左回りを半分ずつ
	motion.m_spinRadiansPerSecond = RandomRange(m_settings.m_minSpinRadiansPerSecond, m_settings.m_maxSpinRadiansPerSecond);
	const bool isCounterClockwise = RandomEngine::Tls().UniformInt(0, 1) == 0;
	if (isCounterClockwise)
	{
		motion.m_spinRadiansPerSecond = -motion.m_spinRadiansPerSecond;
	}

	particle.m_rotationRadians = RandomRange(0.0f, 2.0f * PI);
	particle.m_size            = RandomRange(m_settings.m_minSize, m_settings.m_maxSize);
	particle.m_color           = PETAL_COLORS[RandomEngine::Tls().UniformInt(0, PETAL_COLOR_COUNT - 1)];

	// 床（y=0）に着く前に消えるよう、床までの時間より長く生きない（床にめり込んで見えないように）
	const float secondsToFloor = motion.m_swayCenter.y / motion.m_fallSpeedPerSecond;
	particle.m_lifeSeconds     = std::min(RandomRange(m_settings.m_minLifeSeconds, m_settings.m_maxLifeSeconds), secondsToFloor);
}

void FallingPetals::Move(int index, float deltaTimeSeconds)
{
	Particle& particle = GetParticle(index);
	Motion&   motion   = m_motions[index];

	motion.m_swayCenter.y -= motion.m_fallSpeedPerSecond * deltaTimeSeconds;

	// 揺れ = 中心 + 揺れる向き × 振れ幅 × sin
	const float swayOffset = motion.m_swayAmplitude * std::sin((2.0f * PI / motion.m_swayCycleSeconds) * particle.m_ageSeconds);
	particle.m_position    = motion.m_swayCenter + motion.m_swayDirection * swayOffset;

	particle.m_rotationRadians += motion.m_spinRadiansPerSecond * deltaTimeSeconds;

	// 裏返り：|cos| で 1 → 0 → 1 をくり返し、MIN_WIDTH_SCALE〜1 に縮める（|cos| の山1つが、裏返って戻る1回）
	const float flip        = std::abs(std::cos((PI / motion.m_flipCycleSeconds) * particle.m_ageSeconds));
	particle.m_widthScale   = MIN_WIDTH_SCALE + (1.0f - MIN_WIDTH_SCALE) * flip;

	// 濃さ：はじめの FADE_SECONDS で出てきて、最後の FADE_SECONDS で消える。その間はずっと一番の濃さ
	// 例：一生 8秒なら、0秒→0、0.5秒→半分、1〜7秒→一番の濃さ、7.5秒→半分、8秒→0
	const float fadeIn  = particle.m_ageSeconds / FADE_SECONDS;
	const float fadeOut = (particle.m_lifeSeconds - particle.m_ageSeconds) / FADE_SECONDS;
	particle.m_alpha    = motion.m_peakAlpha * std::clamp(std::min(fadeIn, fadeOut), 0.0f, 1.0f);
}
