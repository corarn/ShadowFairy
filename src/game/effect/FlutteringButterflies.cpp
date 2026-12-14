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
	//============================================================================
	//! @name 蝶の画像と色
	//============================================================================
	//!@{

	constexpr const char* BUTTERFLY_PATH = "assets/texture/effect/butterfly.png";    //!< 蝶1匹の画像。光を画像に描き込んである

	//! 蝶の色。薄紫・桃色・その間。タイトルの絵の光る蝶の色に合わせた
	const std::vector<Color> BUTTERFLY_COLORS =
	{
		Color(0.85f, 0.75f, 1.00f, 1.0f),    // 薄紫
		Color(1.00f, 0.80f, 0.92f, 1.0f),    // 桃色
		Color(0.95f, 0.75f, 1.00f, 1.0f),    // 薄紫と桃色の間
	};
	const int BUTTERFLY_COLOR_COUNT = static_cast<int>(BUTTERFLY_COLORS.size());    //!< 色を選ぶ乱数の上限に使う

	//!@}
	//============================================================================
	//! @name 飛び方
	//============================================================================
	//!@{

	//! 出てから見えきるまでと、消え始めてから消えるまでの時間
	constexpr float FADE_SECONDS = 1.0f;

	//! 羽を一番閉じたときの横幅（元の何倍か）。0 にすると、羽を閉じた瞬間に線になり、消えて見える
	constexpr float MIN_FLAP_WIDTH_SCALE = 0.3f;

	//! 曲がるときに傾く一番の角度。大きいと、ふらついているように見える
	constexpr float MAX_TILT_RADIANS = 10.0f * RADIANS_PER_DEGREE;

	//! 円の外に出たとき、中心への向きとのずれを、1 秒で何割直すか
	//! 1 より大きいと、ほとんどその場でくるっと向きを変える
	constexpr float RETURN_TURN_RATE_PER_SECOND = 2.0f;

	//!@}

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

	//---- 蝶ごとに飛び方を変え、全部がそろって飛んで見えないようにする ----
	// 横の位置と高さを分けて持つ。高さだけ、Move で浮き沈みさせるため
	const Vector3 spawnPoint = RandomPointInCylinder(m_settings.m_spawnCenterX, m_settings.m_spawnCenterZ, m_settings.m_spawnRadius, m_settings.m_minSpawnHeight, m_settings.m_maxSpawnHeight);
	motion.m_x               = spawnPoint.x;                    // 広場の横の位置（メートル）
	motion.m_z               = spawnPoint.z;                    // 広場の奥行きの位置（メートル）
	motion.m_baseHeight      = spawnPoint.y;                    // 浮き沈みの中心の高さ（メートル）
	motion.m_headingRadians  = RandomRange(0.0f, 2.0f * PI);    // 最初に進む向き。全部の向きから同じ割合で選ぶ

	motion.m_speedPerSecond       = RandomRange(m_settings.m_minSpeedPerSecond, m_settings.m_maxSpeedPerSecond);                // 1秒に進む距離（メートル）
	motion.m_turnRadiansPerSecond = RandomRange(m_settings.m_minTurnRadiansPerSecond, m_settings.m_maxTurnRadiansPerSecond);    // 一番速く曲がるときに、1秒で変わる向き（ラジアン）
	motion.m_turnCycleSeconds     = RandomRange(m_settings.m_minTurnCycleSeconds, m_settings.m_maxTurnCycleSeconds);            // 右へ曲がって左へ曲がり、元に戻るまでの時間（秒）
	motion.m_flapCycleSeconds     = RandomRange(m_settings.m_minFlapCycleSeconds, m_settings.m_maxFlapCycleSeconds);            // 羽を閉じて開く1回の時間（秒）
	motion.m_bobAmplitude         = RandomRange(m_settings.m_minBobAmplitude, m_settings.m_maxBobAmplitude);                    // 浮き沈みの中心から一番離れる高さ（メートル）
	motion.m_bobCycleSeconds      = RandomRange(m_settings.m_minBobCycleSeconds, m_settings.m_maxBobCycleSeconds);              // 1回浮いて沈む時間（秒）
	motion.m_peakAlpha            = RandomRange(m_settings.m_minPeakAlpha, m_settings.m_maxPeakAlpha);                          // 現れきったときの濃さ（0〜1）

	particle.m_size        = RandomRange(m_settings.m_minSize, m_settings.m_maxSize);                           // 四角形の1辺（メートル）
	particle.m_lifeSeconds = RandomRange(m_settings.m_minLifeSeconds, m_settings.m_maxLifeSeconds);             // 現れてから消えるまでの時間（秒）
	particle.m_color       = BUTTERFLY_COLORS[RandomEngine::Tls().UniformInt(0, BUTTERFLY_COLOR_COUNT - 1)];    // 3色を同じ割合で選ぶ
}

//----------------------------------------------------------------------------
//! index 番目を1フレームぶん進め、羽ばたかせ、傾ける
//----------------------------------------------------------------------------
void FlutteringButterflies::Move(int index, float deltaTimeSeconds)
{
	Particle& particle = GetParticle(index);
	Motion&   motion   = m_motions[index];

	// 向き：曲がる速さを sin で右と左に入れ替え、S 字にふらふら飛ばす
	const float turnWave     = std::sin((2.0f * PI / motion.m_turnCycleSeconds) * particle.m_ageSeconds);    // -1〜1。符号が変わると、曲がる向きが逆になる
	motion.m_headingRadians += motion.m_turnRadiansPerSecond * turnWave * deltaTimeSeconds;
	SteerInsideArena(motion, deltaTimeSeconds);

	motion.m_x += std::cos(motion.m_headingRadians) * motion.m_speedPerSecond * deltaTimeSeconds;
	motion.m_z += std::sin(motion.m_headingRadians) * motion.m_speedPerSecond * deltaTimeSeconds;

	const float bob     = motion.m_bobAmplitude * std::sin((2.0f * PI / motion.m_bobCycleSeconds) * particle.m_ageSeconds);    // 浮き沈みの中心から上下にずれる高さ（メートル）
	particle.m_position = Vector3(motion.m_x, motion.m_baseHeight + bob, motion.m_z);

	// 羽ばたき：|sin| で 1 → 0 → 1 をくり返し、横幅を MIN_FLAP_WIDTH_SCALE〜1 の間で縮める
	// |sin| の山1つが、羽を閉じて開く1回
	const float flap      = std::abs(std::sin((PI / motion.m_flapCycleSeconds) * particle.m_ageSeconds));    // 1 で羽を開ききり、0 で閉じきる
	particle.m_widthScale = MIN_FLAP_WIDTH_SCALE + (1.0f - MIN_FLAP_WIDTH_SCALE) * flap;

	// 曲がっている向きに少し傾ける
	particle.m_rotationRadians = MAX_TILT_RADIANS * turnWave;

	// 濃さ：はじめの FADE_SECONDS で現れ、最後の FADE_SECONDS で消える。FallingPetals と同じ
	const float fadeIn  = particle.m_ageSeconds / FADE_SECONDS;                                      // 出てすぐは 0。1 を超えたら現れきっている
	const float fadeOut = (particle.m_lifeSeconds - particle.m_ageSeconds) / FADE_SECONDS;           // 残りの時間が FADE_SECONDS を切ると 1 より小さくなる
	particle.m_alpha    = motion.m_peakAlpha * std::clamp(std::min(fadeIn, fadeOut), 0.0f, 1.0f);    // 1 を超えた分は切り、一番の濃さを超えないようにする
}

//----------------------------------------------------------------------------
//! 飛べる円の外に出ていたら、円の中心へ向きを変える
//----------------------------------------------------------------------------
void FlutteringButterflies::SteerInsideArena(Motion& motion, float deltaTimeSeconds) const
{
	const float toCenterX = m_settings.m_spawnCenterX - motion.m_x;                               // 蝶から円の中心へ向かう横の差（メートル）
	const float toCenterZ = m_settings.m_spawnCenterZ - motion.m_z;                               // 蝶から円の中心へ向かう奥行きの差（メートル）
	const float distanceFromCenter = std::sqrt(toCenterX * toCenterX + toCenterZ * toCenterZ);    // 高さは見ない
	if (distanceFromCenter <= m_settings.m_spawnRadius)
	{
		return;
	}

	// 中心への向きとのずれを、atan2 で -π〜π に直してから、少しずつ近づける
	// 直さないと、1周ぶん（2π）ずれた角度へ、遠回りに向きを変えることがある
	const float towardCenterRadians = std::atan2(toCenterZ, toCenterX);                                // 円の中心への向き。m_headingRadians と同じく x 軸から測る
	const float rawDifference       = towardCenterRadians - motion.m_headingRadians;                   // -π〜π の外になることがある
	const float difference          = std::atan2(std::sin(rawDifference), std::cos(rawDifference));    // 同じ向きのまま -π〜π に直した差
	motion.m_headingRadians        += difference * std::min(1.0f, RETURN_TURN_RATE_PER_SECOND * deltaTimeSeconds);
}
