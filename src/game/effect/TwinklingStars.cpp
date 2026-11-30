#include "TwinklingStars.h"
#include <cmath>                    // std::sin, std::pow
#include "system/RandomEngine.h"

namespace
{
	constexpr const char* SPARKLE_STAR_PATH = "assets/texture/effect/sparkle_star.png";

	// 星の色（白・薄紫）。タイトルの絵の星が白っぽいので、丸い光の点より白に寄せる
	const std::vector<Color> STAR_COLORS =
	{
		Color(1.00f, 1.00f, 1.00f, 1.0f),
		Color(0.90f, 0.82f, 1.00f, 1.0f),
	};
	const int STAR_COLOR_COUNT = static_cast<int>(STAR_COLORS.size());

	// またたき = sin の山を何乗するか。大きいほど真ん中だけ鋭く光る（1 だと丸い光の点と同じゆっくりした光り方）
	constexpr float TWINKLE_SHARPNESS = 3.0f;

	// 光っていないときの大きさ（一番光ったときの何倍か）。0 にすると点から急に広がって見える
	constexpr float DIM_SIZE_RATIO = 0.5f;
}

void TwinklingStars::Init(const Settings& starSettings)
{
	m_settings = starSettings;

	// 親が CreateParticles の中で Respawn と Move を呼ぶので、自分の列を先に用意する（逆だと無い番号を書いて落ちる）
	m_motions.resize(m_settings.m_count);
	CreateParticles(m_settings.m_count, SPARKLE_STAR_PATH, ParticleBlend::Additive);
}

void TwinklingStars::Respawn(int index)
{
	Particle& particle = GetParticle(index);
	Motion&   motion   = m_motions[index];

	// 星は動かないので、場所はここで決めたまま
	particle.m_position = RandomPointInCylinder(m_settings.m_spawnCenterX, m_settings.m_spawnCenterZ, m_settings.m_spawnRadius, m_settings.m_minSpawnHeight, m_settings.m_maxSpawnHeight);

	motion.m_peakSize  = RandomRange(m_settings.m_minSize, m_settings.m_maxSize);
	motion.m_peakAlpha = RandomRange(m_settings.m_minPeakAlpha, m_settings.m_maxPeakAlpha);

	particle.m_lifeSeconds = RandomRange(m_settings.m_minLifeSeconds, m_settings.m_maxLifeSeconds);
	particle.m_color       = STAR_COLORS[RandomEngine::Tls().UniformInt(0, STAR_COLOR_COUNT - 1)];
}

void TwinklingStars::Move(int index, float /*deltaTimeSeconds*/)
{
	Particle&     particle = GetParticle(index);
	const Motion& motion   = m_motions[index];

	// 例：一生の進み具合 0.25 → sin は 0.71、3乗で 0.35。0.5 → 1.0。真ん中だけ鋭く光る
	const float lifeProgress = particle.m_ageSeconds / particle.m_lifeSeconds;
	const float twinkle      = std::pow(std::sin(PI * lifeProgress), TWINKLE_SHARPNESS);

	particle.m_alpha = motion.m_peakAlpha * twinkle;
	particle.m_size  = motion.m_peakSize * (DIM_SIZE_RATIO + (1.0f - DIM_SIZE_RATIO) * twinkle);
}
