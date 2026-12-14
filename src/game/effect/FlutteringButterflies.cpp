//----------------------------------------------------------------------------
//! @file  FlutteringButterflies.cpp
//! @brief 広場をふらふら飛ぶ光る蝶 FlutteringButterflies の実装
//----------------------------------------------------------------------------
#include "FlutteringButterflies.h"

#include <algorithm>
#include <cmath>

#include "system/RandomEngine.h"
#include "game/common/Units.h"

namespace
{
	constexpr const char* BUTTERFLY_PATH = "assets/texture/effect/butterfly.png";

	//! 蝶の色。薄紫・桃色・その間。タイトルの絵の光る蝶の色に合わせた
	const std::vector<Color> BUTTERFLY_COLORS =
	{
		Color(0.85f, 0.75f, 1.00f, 1.0f),
		Color(1.00f, 0.80f, 0.92f, 1.0f),
		Color(0.95f, 0.75f, 1.00f, 1.0f),
	};
	const int BUTTERFLY_COLOR_COUNT = static_cast<int>(BUTTERFLY_COLORS.size());

	//! 出てから見えきるまでと、消え始めてから消えるまでの時間
	constexpr float FADE_SECONDS = 1.0f;

	//! 羽を一番閉じたときの横幅（元の何倍か）。0 にすると、羽を閉じた瞬間に線になり、消えて見える
	constexpr float MIN_FLAP_WIDTH_SCALE = 0.3f;

	//! 曲がるときに傾く一番の角度。大きいと、ふらついているように見える
	constexpr float MAX_TILT_RADIANS = 10.0f * RADIANS_PER_DEGREE;

	//! 円の外に出たとき、中心への向きとのずれを、1 秒で何割直すか
	//! 1 より大きいと、ほとんどその場でくるっと向きを変える
	constexpr float RETURN_TURN_RATE_PER_SECOND = 2.0f;

}    // namespace

//----------------------------------------------------------------------------
//! 蝶を作り、全部の蝶を出す
//----------------------------------------------------------------------------
void FlutteringButterflies::Init(const Settings& butterflySettings)
{
	m_settings = butterflySettings;

	// CreateParticles の中で Respawn と Move が呼ばれるため、自分の配列を先に用意する
	// 順番が逆だと、まだない番号に書き込んで止まる
	m_motions.resize(m_settings.m_count);
	CreateParticles(m_settings.m_count, BUTTERFLY_PATH, ParticleBlend::AlphaBlend);
}

//----------------------------------------------------------------------------
//! index 番目を、出たばかりの蝶にする
//----------------------------------------------------------------------------
void FlutteringButterflies::Respawn(int index)
{
	Particle& particle = GetParticle(index);
	Motion&   motion   = m_motions[index];

	const Vector3 spawnPoint = RandomPointInCylinder(m_settings.m_spawnCenterX, m_settings.m_spawnCenterZ, m_settings.m_spawnRadius, m_settings.m_minSpawnHeight, m_settings.m_maxSpawnHeight);
	motion.m_x               = spawnPoint.x;
	motion.m_z               = spawnPoint.z;
	motion.m_baseHeight      = spawnPoint.y;
	motion.m_headingRadians  = RandomRange(0.0f, 2.0f * PI);

	motion.m_speedPerSecond       = RandomRange(m_settings.m_minSpeedPerSecond, m_settings.m_maxSpeedPerSecond);
	motion.m_turnRadiansPerSecond = RandomRange(m_settings.m_minTurnRadiansPerSecond, m_settings.m_maxTurnRadiansPerSecond);
	motion.m_turnCycleSeconds     = RandomRange(m_settings.m_minTurnCycleSeconds, m_settings.m_maxTurnCycleSeconds);
	motion.m_flapCycleSeconds     = RandomRange(m_settings.m_minFlapCycleSeconds, m_settings.m_maxFlapCycleSeconds);
	motion.m_bobAmplitude         = RandomRange(m_settings.m_minBobAmplitude, m_settings.m_maxBobAmplitude);
	motion.m_bobCycleSeconds      = RandomRange(m_settings.m_minBobCycleSeconds, m_settings.m_maxBobCycleSeconds);
	motion.m_peakAlpha            = RandomRange(m_settings.m_minPeakAlpha, m_settings.m_maxPeakAlpha);

	particle.m_size        = RandomRange(m_settings.m_minSize, m_settings.m_maxSize);
	particle.m_lifeSeconds = RandomRange(m_settings.m_minLifeSeconds, m_settings.m_maxLifeSeconds);
	particle.m_color       = BUTTERFLY_COLORS[RandomEngine::Tls().UniformInt(0, BUTTERFLY_COLOR_COUNT - 1)];
}

//----------------------------------------------------------------------------
//! index 番目を1フレームぶん進め、羽ばたかせ、傾ける
//----------------------------------------------------------------------------
void FlutteringButterflies::Move(int index, float deltaTimeSeconds)
{
	Particle& particle = GetParticle(index);
	Motion&   motion   = m_motions[index];

	// 向き：曲がる速さを sin で右と左に入れ替え、S 字にふらふら飛ばす
	const float turnWave     = std::sin((2.0f * PI / motion.m_turnCycleSeconds) * particle.m_ageSeconds);
	motion.m_headingRadians += motion.m_turnRadiansPerSecond * turnWave * deltaTimeSeconds;
	SteerInsideArena(motion, deltaTimeSeconds);

	motion.m_x += std::cos(motion.m_headingRadians) * motion.m_speedPerSecond * deltaTimeSeconds;
	motion.m_z += std::sin(motion.m_headingRadians) * motion.m_speedPerSecond * deltaTimeSeconds;

	const float bob     = motion.m_bobAmplitude * std::sin((2.0f * PI / motion.m_bobCycleSeconds) * particle.m_ageSeconds);
	particle.m_position = Vector3(motion.m_x, motion.m_baseHeight + bob, motion.m_z);

	// 羽ばたき：|sin| で 1 → 0 → 1 をくり返し、横幅を MIN_FLAP_WIDTH_SCALE〜1 の間で縮める
	// |sin| の山1つが、羽を閉じて開く1回
	const float flap      = std::abs(std::sin((PI / motion.m_flapCycleSeconds) * particle.m_ageSeconds));
	particle.m_widthScale = MIN_FLAP_WIDTH_SCALE + (1.0f - MIN_FLAP_WIDTH_SCALE) * flap;

	// 曲がっている向きに少し傾ける
	particle.m_rotationRadians = MAX_TILT_RADIANS * turnWave;

	// 濃さ：はじめの FADE_SECONDS で現れ、最後の FADE_SECONDS で消える。FallingPetals と同じ
	const float fadeIn  = particle.m_ageSeconds / FADE_SECONDS;
	const float fadeOut = (particle.m_lifeSeconds - particle.m_ageSeconds) / FADE_SECONDS;
	particle.m_alpha    = motion.m_peakAlpha * std::clamp(std::min(fadeIn, fadeOut), 0.0f, 1.0f);
}

//----------------------------------------------------------------------------
//! 飛べる円の外に出ていたら、円の中心へ向きを変える
//----------------------------------------------------------------------------
void FlutteringButterflies::SteerInsideArena(Motion& motion, float deltaTimeSeconds) const
{
	const float toCenterX = m_settings.m_spawnCenterX - motion.m_x;
	const float toCenterZ = m_settings.m_spawnCenterZ - motion.m_z;
	const float distanceFromCenter = std::sqrt(toCenterX * toCenterX + toCenterZ * toCenterZ);
	if (distanceFromCenter <= m_settings.m_spawnRadius)
	{
		return;
	}

	// 中心への向きとのずれを、atan2 で -π〜π に直してから、少しずつ近づける
	// 直さないと、1周ぶん（2π）ずれた角度へ、遠回りに向きを変えることがある
	const float towardCenterRadians = std::atan2(toCenterZ, toCenterX);
	const float rawDifference       = towardCenterRadians - motion.m_headingRadians;
	const float difference          = std::atan2(std::sin(rawDifference), std::cos(rawDifference));
	motion.m_headingRadians        += difference * std::min(1.0f, RETURN_TURN_RATE_PER_SECOND * deltaTimeSeconds);
}
