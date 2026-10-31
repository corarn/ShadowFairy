#include "HpBar.h"
#include <algorithm>
#include "main.h"                   // SCREEN_WIDTH
#include "system/renderer.h"
#include "game/common/Units.h"

namespace
{
	// 大きさは画像ファイルと同じ
	constexpr const char* FRAME_PATH          = "assets/texture/UI/hpbar_frame.png";
	constexpr int         FRAME_WIDTH_PIXELS  = 404;
	constexpr int         FRAME_HEIGHT_PIXELS = 64;
	constexpr const char* GAUGE_PATH          = "assets/texture/UI/hpbar_gauge.png";
	constexpr int         GAUGE_WIDTH_PIXELS  = 332;
	constexpr int         GAUGE_HEIGHT_PIXELS = 18;

	// 置き場所（枠は画面の上のまん中。左上のデバッグ表示と重ならない）
	constexpr float BAR_CENTER_Y_PIXELS          = 48.0f;  // 枠とゲージで同じ
	constexpr float GAUGE_OFFSET_IN_FRAME_PIXELS = 36.0f;  // 枠の左の端から、ゲージの左の端まで

	// 色が変わる境目（残りの割合）
	constexpr float WARNING_RATIO = 0.5f;  // これ以下で注意の色
	constexpr float DANGER_RATIO  = 0.2f;  // これ以下で危ない色

	// 色が移り変わるのにかける時間（0.5秒。画面で見て調整する）
	constexpr uint64_t COLOR_CHANGE_DURATION_MICROSECONDS = 500 * MICROSECONDS_PER_MILLISECOND;

	// ゲージの色
	constexpr Color HEALTHY_COLOR(0.27f, 0.86f, 0.35f, 1.0f);  // 緑
	constexpr Color WARNING_COLOR(0.94f, 0.82f, 0.24f, 1.0f);  // 黄
	constexpr Color DANGER_COLOR (0.90f, 0.24f, 0.24f, 1.0f);  // 赤
}

HpBar::HpBar(SceneBase* scene)
	: GameObject(scene)
{
}

void HpBar::Init()
{
	m_frame = std::make_unique<CSprite>(FRAME_WIDTH_PIXELS, FRAME_HEIGHT_PIXELS, FRAME_PATH);
	m_gauge = std::make_unique<CSprite>(GAUGE_WIDTH_PIXELS, GAUGE_HEIGHT_PIXELS, GAUGE_PATH);

	// 満タンの色から始める（最初は移り変わらない）
	m_shownColor                   = HEALTHY_COLOR;
	m_fromColor                    = HEALTHY_COLOR;
	m_targetColor                  = HEALTHY_COLOR;
	m_colorChangeTimerMicroseconds = COLOR_CHANGE_DURATION_MICROSECONDS;
}

void HpBar::Update(uint64_t deltaTimeMicroseconds)
{
	// 移り先が変わった瞬間に、今の色から移り始める（移っている途中でも、途中の色から）
	const Color newTargetColor  = ComputeTargetColor(m_hpRatio);
	const bool  isTargetChanged = (newTargetColor != m_targetColor);
	if (isTargetChanged == true)
	{
		m_fromColor                    = m_shownColor;
		m_targetColor                  = newTargetColor;
		m_colorChangeTimerMicroseconds = 0;
	}

	m_colorChangeTimerMicroseconds = std::min(m_colorChangeTimerMicroseconds + deltaTimeMicroseconds, COLOR_CHANGE_DURATION_MICROSECONDS);

	const float changeProgress = static_cast<float>(m_colorChangeTimerMicroseconds) / static_cast<float>(COLOR_CHANGE_DURATION_MICROSECONDS);  // 0.0 〜 1.0
	m_shownColor = Color::Lerp(m_fromColor, m_targetColor, changeProgress);
}

void HpBar::Draw(uint64_t /*deltaTimeMicroseconds*/)
{
	// 2D座標（左上が (0,0)）。奥行きは 0（一番手前）になるので、3D に隠れない
	Renderer::SetWorldViewProjection2D();

	const Vector3 rotation(0.0f, 0.0f, 0.0f);

	const float frameCenterX = SCREEN_WIDTH / 2.0f;
	m_frame->Draw(Vector3(1.0f, 1.0f, 1.0f), rotation, Vector3(frameCenterX, BAR_CENTER_Y_PIXELS, 0.0f));

	// ゲージの色はマテリアルで掛ける（シェーダーが 画像の色 × Diffuse で描く）
	MATERIAL gaugeMaterial;
	gaugeMaterial.Diffuse       = m_shownColor;
	gaugeMaterial.TextureEnable = TRUE;
	m_gauge->ModifyMtrl(gaugeMaterial);

	// CSprite は真ん中を中心に縮むので、縮めた幅の半分だけ右に置いて、左の端をそろえる
	const float gaugeLeftX       = frameCenterX - FRAME_WIDTH_PIXELS / 2.0f + GAUGE_OFFSET_IN_FRAME_PIXELS;
	const float gaugeWidthPixels = GAUGE_WIDTH_PIXELS * m_hpRatio;
	m_gauge->Draw(Vector3(m_hpRatio, 1.0f, 1.0f), rotation, Vector3(gaugeLeftX + gaugeWidthPixels / 2.0f, BAR_CENTER_Y_PIXELS, 0.0f));
}

void HpBar::Dispose()
{
	// unique_ptr は CSprite だけ消すので、GPU の画像は Dispose で手放す
	m_frame->Dispose();
	m_gauge->Dispose();
}

void HpBar::SetRatio(float ratio)
{
	m_hpRatio = ratio;
}

Color HpBar::ComputeTargetColor(float hpRatio) const
{
	if (hpRatio <= DANGER_RATIO)
	{
		return DANGER_COLOR;
	}
	if (hpRatio <= WARNING_RATIO)
	{
		return WARNING_COLOR;
	}
	return HEALTHY_COLOR;
}
