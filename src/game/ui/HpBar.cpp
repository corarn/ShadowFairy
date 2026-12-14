//----------------------------------------------------------------------------
//! @file  HpBar.cpp
//! @brief 画面の上に HP のバーを出すクラス HpBar の実装
//----------------------------------------------------------------------------
#include "HpBar.h"

#include <algorithm>

#include "main.h"
#include "system/renderer.h"
#include "game/common/Units.h"

namespace
{
	//============================================================================
	//! @name バーの画像
	//============================================================================
	//!@{

	constexpr const char* FRAME_PATH          = "assets/texture/UI/hpbar_frame.png";    //!< 枠の画像
	constexpr int         FRAME_WIDTH_PIXELS  = 404;                                    //!< 画像ファイルの幅と同じ
	constexpr int         FRAME_HEIGHT_PIXELS = 64;                                     //!< 画像ファイルの高さと同じ
	constexpr const char* GAUGE_PATH          = "assets/texture/UI/hpbar_gauge.png";    //!< ゲージの画像。色はマテリアルで付ける
	constexpr int         GAUGE_WIDTH_PIXELS  = 332;                                    //!< 画像ファイルの幅と同じ
	constexpr int         GAUGE_HEIGHT_PIXELS = 18;                                     //!< 画像ファイルの高さと同じ

	//!@}
	//============================================================================
	//! @name バーの位置
	//============================================================================
	//!@{

	//! 枠とゲージの真ん中の y。画面の上の真ん中に置き、左上のデバッグの表示と重ならないようにする
	constexpr float BAR_CENTER_Y_PIXELS          = 48.0f;
	constexpr float GAUGE_OFFSET_IN_FRAME_PIXELS = 36.0f;    //!< 枠の左の端から、ゲージの左の端まで

	//!@}
	//============================================================================
	//! @name ゲージの色
	//============================================================================
	//!@{

	constexpr float WARNING_RATIO = 0.5f;    //!< HP の残りの割合がこれ以下で、注意の色（黄）にする
	constexpr float DANGER_RATIO  = 0.2f;    //!< HP の残りの割合がこれ以下で、危ない色（赤）にする

	//! 色が移り変わるのにかける時間。0.5 秒は画面で見て決めた値
	constexpr uint64_t COLOR_CHANGE_DURATION_MICROSECONDS = 500 * MICROSECONDS_PER_MILLISECOND;

	constexpr Color HEALTHY_COLOR(0.27f, 0.86f, 0.35f, 1.0f);    //!< 緑
	constexpr Color WARNING_COLOR(0.94f, 0.82f, 0.24f, 1.0f);    //!< 黄
	constexpr Color DANGER_COLOR (0.90f, 0.24f, 0.24f, 1.0f);    //!< 赤。敵の HP バーと同じ色

	//!@}

}    // namespace

//----------------------------------------------------------------------------
//! 所有者のシーンを指定した生成
//----------------------------------------------------------------------------
HpBar::HpBar(SceneBase* scene)
	: GameObject(scene)
{
}

//----------------------------------------------------------------------------
//! 枠とゲージの画像を作り、満タンの色で始める
//----------------------------------------------------------------------------
void HpBar::Init()
{
	m_frame = std::make_unique<CSprite>(FRAME_WIDTH_PIXELS, FRAME_HEIGHT_PIXELS, FRAME_PATH);
	m_gauge = std::make_unique<CSprite>(GAUGE_WIDTH_PIXELS, GAUGE_HEIGHT_PIXELS, GAUGE_PATH);

	// 始めは満タンの色のまま、色を移さない
	m_shownColor                   = HEALTHY_COLOR;
	m_fromColor                    = HEALTHY_COLOR;
	m_targetColor                  = HEALTHY_COLOR;
	m_colorChangeTimerMicroseconds = COLOR_CHANGE_DURATION_MICROSECONDS;    // 移り終わった状態
}

//----------------------------------------------------------------------------
//! ゲージの色を、HP の割合に対応する色へ少しずつ移す
//----------------------------------------------------------------------------
void HpBar::Update(uint64_t deltaTimeMicroseconds)
{
	// 移り先が変わった瞬間に、今の色から移り始める。移っている途中なら、途中の色から移る
	const Color newTargetColor  = ComputeTargetColor(m_hpRatio);
	const bool  isTargetChanged = (newTargetColor != m_targetColor);
	if (isTargetChanged == true)
	{
		m_fromColor                    = m_shownColor;
		m_targetColor                  = newTargetColor;
		m_colorChangeTimerMicroseconds = 0;
	}

	m_colorChangeTimerMicroseconds = std::min(m_colorChangeTimerMicroseconds + deltaTimeMicroseconds, COLOR_CHANGE_DURATION_MICROSECONDS);

	// 0.0〜1.0。1.0 で移り終わる
	const float changeProgress = static_cast<float>(m_colorChangeTimerMicroseconds) / static_cast<float>(COLOR_CHANGE_DURATION_MICROSECONDS);
	m_shownColor = Color::Lerp(m_fromColor, m_targetColor, changeProgress);
}

//----------------------------------------------------------------------------
//! 枠とゲージを描く
//----------------------------------------------------------------------------
void HpBar::Draw(uint64_t /*deltaTimeMicroseconds*/)
{
	// 左上が (0, 0) の、画面のピクセルの座標で描く。奥行きは 0（一番手前）になるため、3D の物に隠れない
	Renderer::SetWorldViewProjection2D();

	const Vector3 rotation(0.0f, 0.0f, 0.0f);

	const float frameCenterX = SCREEN_WIDTH / 2.0f;    // 画面の横の真ん中
	m_frame->Draw(Vector3(1.0f, 1.0f, 1.0f), rotation, Vector3(frameCenterX, BAR_CENTER_Y_PIXELS, 0.0f));

	// シェーダーで「画像の色 × Diffuse」を描くため、ゲージの色はマテリアルの Diffuse で付ける
	MATERIAL gaugeMaterial;
	gaugeMaterial.Diffuse       = m_shownColor;    // HP の割合で、緑・黄・赤の間を移る色
	gaugeMaterial.TextureEnable = TRUE;            // FALSE だと、画像を使わずに Diffuse の色だけで塗る
	m_gauge->ModifyMtrl(gaugeMaterial);

	// CSprite は真ん中を中心に縮むため、縮めた幅の半分だけ右に置き、左の端をそろえる
	const float gaugeLeftX       = frameCenterX - FRAME_WIDTH_PIXELS / 2.0f + GAUGE_OFFSET_IN_FRAME_PIXELS;
	const float gaugeWidthPixels = GAUGE_WIDTH_PIXELS * m_hpRatio;
	m_gauge->Draw(Vector3(m_hpRatio, 1.0f, 1.0f), rotation, Vector3(gaugeLeftX + gaugeWidthPixels / 2.0f, BAR_CENTER_Y_PIXELS, 0.0f));
}

//----------------------------------------------------------------------------
//! 枠とゲージの画像の後片付け
//----------------------------------------------------------------------------
void HpBar::Dispose()
{
	// unique_ptr で消えるのは CSprite だけなので、GPU に置いた画像は Dispose で手放す
	m_frame->Dispose();
	m_gauge->Dispose();
}

//----------------------------------------------------------------------------
//! ゲージの長さの割合を指定する
//----------------------------------------------------------------------------
void HpBar::SetRatio(float ratio)
{
	m_hpRatio = ratio;
}

//----------------------------------------------------------------------------
//! HP の割合に合わせたゲージの色
//----------------------------------------------------------------------------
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
