//----------------------------------------------------------------------------
//! @file  FallingPetals.cpp
//! @brief 広場の上から落ちてくる花びら FallingPetals の実装
//----------------------------------------------------------------------------
#include "FallingPetals.h"

#include <algorithm>
#include <cmath>

#include "system/RandomEngine.h"

namespace
{
	constexpr const char* PETAL_PATH = "assets/texture/effect/petal.png";

	//! 花びらの色。桃色と、桃色がかった薄紫。タイトルの絵の花びらの色に合わせた
	const std::vector<Color> PETAL_COLORS =
	{
		Color(1.00f, 0.72f, 0.85f, 1.0f),
		Color(0.92f, 0.70f, 1.00f, 1.0f),
	};
	const int PETAL_COLOR_COUNT = static_cast<int>(PETAL_COLORS.size());

	//! 出てから見えきるまでと、消え始めてから消えるまでの時間。短いと、パッと出て消えるように見える
	constexpr float FADE_SECONDS = 1.0f;

	//! 一番裏返ったときの横幅（元の何倍か）。0 にすると線になり、一瞬消えて見える
	constexpr float MIN_WIDTH_SCALE = 0.2f;

}    // namespace

//----------------------------------------------------------------------------
//! 花びらを作り、全部の花びらを出す
//----------------------------------------------------------------------------
void FallingPetals::Init(const Settings& petalSettings)
{
	m_settings = petalSettings;

	// CreateParticles の中で Respawn と Move が呼ばれるため、自分の配列を先に用意する
	// 順番が逆だと、まだない番号に書き込んで止まる
	m_motions.resize(m_settings.m_count);
	CreateParticles(m_settings.m_count, PETAL_PATH, ParticleBlend::AlphaBlend);
}

//----------------------------------------------------------------------------
//! index 番目を、出たばかりの花びらにする
//----------------------------------------------------------------------------
void FallingPetals::Respawn(int index)
{
	Particle& particle = GetParticle(index);
	Motion&   motion   = m_motions[index];

	motion.m_swayCenter = RandomPointInCylinder(m_settings.m_spawnCenterX, m_settings.m_spawnCenterZ, m_settings.m_spawnRadius, m_settings.m_minSpawnHeight, m_settings.m_maxSpawnHeight);

	// 全部が同じ向きに揺れると、風に流されているように見えるため、揺れる向きも花びらごとに変える
	const float swayAngleRadians = RandomRange(0.0f, 2.0f * PI);
	motion.m_swayDirection       = Vector3(std::cos(swayAngleRadians), 0.0f, std::sin(swayAngleRadians));

	motion.m_fallSpeedPerSecond = RandomRange(m_settings.m_minFallSpeedPerSecond, m_settings.m_maxFallSpeedPerSecond);
	motion.m_swayAmplitude      = RandomRange(m_settings.m_minSwayAmplitude, m_settings.m_maxSwayAmplitude);
	motion.m_swayCycleSeconds   = RandomRange(m_settings.m_minSwayCycleSeconds, m_settings.m_maxSwayCycleSeconds);
	motion.m_flipCycleSeconds   = RandomRange(m_settings.m_minFlipCycleSeconds, m_settings.m_maxFlipCycleSeconds);
	motion.m_peakAlpha          = RandomRange(m_settings.m_minPeakAlpha, m_settings.m_maxPeakAlpha);

	// 右回りと左回りを半分ずつにする
	motion.m_spinRadiansPerSecond = RandomRange(m_settings.m_minSpinRadiansPerSecond, m_settings.m_maxSpinRadiansPerSecond);
	const bool isClockwise = RandomEngine::Tls().UniformInt(0, 1) == 0;
	if (isClockwise)
	{
		motion.m_spinRadiansPerSecond = -motion.m_spinRadiansPerSecond;
	}

	particle.m_rotationRadians = RandomRange(0.0f, 2.0f * PI);
	particle.m_size            = RandomRange(m_settings.m_minSize, m_settings.m_maxSize);
	particle.m_color           = PETAL_COLORS[RandomEngine::Tls().UniformInt(0, PETAL_COLOR_COUNT - 1)];

	// 床にめり込んで見えないよう、寿命は床（y=0）に着くまでの時間より長くしない
	const float secondsToFloor = motion.m_swayCenter.y / motion.m_fallSpeedPerSecond;
	particle.m_lifeSeconds     = std::min(RandomRange(m_settings.m_minLifeSeconds, m_settings.m_maxLifeSeconds), secondsToFloor);
}

//----------------------------------------------------------------------------
//! index 番目を1フレームぶん落とし、揺らし、回し、裏返す
//----------------------------------------------------------------------------
void FallingPetals::Move(int index, float deltaTimeSeconds)
{
	Particle& particle = GetParticle(index);
	Motion&   motion   = m_motions[index];

	motion.m_swayCenter.y -= motion.m_fallSpeedPerSecond * deltaTimeSeconds;

	// 揺れは、中心 + 揺れる向き × 揺れる幅 × sin
	const float swayOffset = motion.m_swayAmplitude * std::sin((2.0f * PI / motion.m_swayCycleSeconds) * particle.m_ageSeconds);
	particle.m_position    = motion.m_swayCenter + motion.m_swayDirection * swayOffset;

	particle.m_rotationRadians += motion.m_spinRadiansPerSecond * deltaTimeSeconds;

	// 裏返り：|cos| で 1 → 0 → 1 をくり返し、横幅を MIN_WIDTH_SCALE〜1 の間で縮める
	// |cos| の山1つが、裏返って戻る1回
	const float flip        = std::abs(std::cos((PI / motion.m_flipCycleSeconds) * particle.m_ageSeconds));
	particle.m_widthScale   = MIN_WIDTH_SCALE + (1.0f - MIN_WIDTH_SCALE) * flip;

	// 濃さ：はじめの FADE_SECONDS で現れ、最後の FADE_SECONDS で消える。その間は一番の濃さのまま
	// 例：寿命 8 秒なら、0 秒で 0、0.5 秒で半分、1〜7 秒で一番の濃さ、7.5 秒で半分、8 秒で 0
	const float fadeIn  = particle.m_ageSeconds / FADE_SECONDS;
	const float fadeOut = (particle.m_lifeSeconds - particle.m_ageSeconds) / FADE_SECONDS;
	particle.m_alpha    = motion.m_peakAlpha * std::clamp(std::min(fadeIn, fadeOut), 0.0f, 1.0f);
}
