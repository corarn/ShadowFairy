//----------------------------------------------------------------------------
//! @file  EnemyHpBar.cpp
//! @brief 敵の頭の上に HP のバーを出すクラス EnemyHpBar の実装
//----------------------------------------------------------------------------
#include "EnemyHpBar.h"

#include "system/renderer.h"
#include "game/actor/Enemy.h"
#include "game/camera/FollowCamera.h"

namespace
{
	//============================================================================
	//! @name バーの画像
	//============================================================================
	//!@{

	//! 白い画像。色はマテリアルで付けるため、背景・ゲージ・白い残りで同じ画像を使う
	constexpr const char* IMAGE_PATH = "assets/texture/UI/enemy_hpbar.png";

	//!@}
	//============================================================================
	//! @name バーの大きさ
	//============================================================================
	//!@{

	//! バーの幅。カストロさんの見本と同じ 64×10 ピクセルで、内側に 2 ピクセルの枠
	constexpr int   BAR_WIDTH_PIXELS         = 64;
	constexpr int   BAR_HEIGHT_PIXELS        = 10;                                       //!< バーの高さ
	constexpr int   BORDER_PIXELS            = 2;                                        //!< 黒い枠の太さ。ゲージはこの内側に描く
	constexpr int   GAUGE_WIDTH_PIXELS       = BAR_WIDTH_PIXELS  - BORDER_PIXELS * 2;    //!< 60 ピクセル
	constexpr int   GAUGE_HEIGHT_PIXELS      = BAR_HEIGHT_PIXELS - BORDER_PIXELS * 2;    //!< 6 ピクセル
	constexpr float OFFSET_ABOVE_HEAD_PIXELS = 12.0f;                                    //!< 頭のてっぺんから、バーの下の端まで

	//!@}
	//============================================================================
	//! @name バーの位置
	//============================================================================
	//!@{

	//! 敵の足元から頭のてっぺんまで（メートル）。モデルの大きさの 1.0 メートルに合わせ、画面で見て調整する
	constexpr float HEAD_HEIGHT = 1.0f;

	//!@}
	//============================================================================
	//! @name バーの色
	//============================================================================
	//!@{

	//! 背景の色。少し透ける黒。3つの色は、カストロさんの見本と同じ
	constexpr Color BACKGROUND_COLOR(0.0f, 0.0f, 0.0f, 0.65f);
	constexpr Color GAUGE_COLOR(0.90f, 0.24f, 0.24f, 1.0f);    //!< 赤（RGB 230, 60, 60）。プレイヤーの緑と見分けるため
	constexpr Color CHIP_COLOR(1.0f, 1.0f, 1.0f, 1.0f);        //!< 減ったぶんは白

	//!@}

}    // namespace

//----------------------------------------------------------------------------
//! 所有者のシーンを指定した生成
//----------------------------------------------------------------------------
EnemyHpBar::EnemyHpBar(SceneBase* scene)
	: GameObject(scene)
{
}

//----------------------------------------------------------------------------
//! バーの画像を作り、色を付ける
//----------------------------------------------------------------------------
void EnemyHpBar::Init()
{
	m_background = std::make_unique<CSprite>(BAR_WIDTH_PIXELS, BAR_HEIGHT_PIXELS, IMAGE_PATH);
	m_gauge      = std::make_unique<CSprite>(GAUGE_WIDTH_PIXELS, GAUGE_HEIGHT_PIXELS, IMAGE_PATH);
	m_chip       = std::make_unique<CSprite>(GAUGE_WIDTH_PIXELS, GAUGE_HEIGHT_PIXELS, IMAGE_PATH);

	// 3つとも色は変わらないため、最初に1回だけ色を付ける
	MATERIAL backgroundMaterial;
	backgroundMaterial.Diffuse = BACKGROUND_COLOR;    // 白い画像に掛けて、この色にする
	backgroundMaterial.TextureEnable = TRUE;          // FALSE だと、画像を使わずに Diffuse の色だけで塗る
	m_background->ModifyMtrl(backgroundMaterial);

	MATERIAL gaugeMaterial;
	gaugeMaterial.Diffuse = GAUGE_COLOR;    // 白い画像に掛けて、この色にする
	gaugeMaterial.TextureEnable = TRUE;     // 背景と同じく TRUE にする
	m_gauge->ModifyMtrl(gaugeMaterial);

	MATERIAL chipMaterial;
	chipMaterial.Diffuse = CHIP_COLOR;    // 白い画像に掛けて、白のままにする
	chipMaterial.TextureEnable = TRUE;    // 背景と同じく TRUE にする
	m_chip->ModifyMtrl(chipMaterial);
}

//----------------------------------------------------------------------------
//! 何もしない。今いる敵は Draw の中で読む
//----------------------------------------------------------------------------
void EnemyHpBar::Update(uint64_t /*deltaTimeMicroseconds*/)
{
}

//----------------------------------------------------------------------------
//! 今いる敵の頭の上に、バーを描く
//----------------------------------------------------------------------------
void EnemyHpBar::Draw(uint64_t /*deltaTimeMicroseconds*/)
{
	// 左上が (0, 0) の、画面のピクセルの座標で描く
	Renderer::SetWorldViewProjection2D();

	const Vector3 rotation(0.0f, 0.0f, 0.0f);

	for (const Enemy* enemy : *m_enemies)
	{
		// 倒れて飛んでいる敵には出さない。倒した瞬間にバーが消えると、倒したことがはっきりする
		if (enemy->IsDying())
		{
			continue;
		}

		const Vector3 headTop = enemy->GetSRT().pos + Vector3(0.0f, HEAD_HEIGHT, 0.0f);    // ステージでの位置（メートル）
		const Vector3 headTopScreen = m_camera->ComputeScreenPosition(headTop);            // 画面での位置（ピクセル）

		const float barCenterY = headTopScreen.y - OFFSET_ABOVE_HEAD_PIXELS - BAR_HEIGHT_PIXELS / 2.0f;
		const float barLeftX   = headTopScreen.x - BAR_WIDTH_PIXELS / 2.0f;

		// 背景は、HP に関係なくいつもバーの幅で描く
		m_background->Draw(Vector3(1.0f, 1.0f, 1.0f), rotation, Vector3(headTopScreen.x, barCenterY, 0.0f));

		// ゲージは黒い枠の内側に描く。白、赤の順に描き、赤が縮んだぶんだけ白が見える
		const HpBarMotion& motion = enemy->GetHpBarMotion();
		const float gaugeLeftX    = barLeftX + BORDER_PIXELS;

		// CSprite は真ん中を中心に縮むため、縮めた幅の半分だけ右に置き、左の端をそろえる
		const float chipWidthPixels = GAUGE_WIDTH_PIXELS * motion.GetChipRatio();
		m_chip->Draw(Vector3(motion.GetChipRatio(), 1.0f, 1.0f), rotation, Vector3(gaugeLeftX + chipWidthPixels / 2.0f, barCenterY, 0.0f));

		const float shownWidthPixels = GAUGE_WIDTH_PIXELS * motion.GetShownRatio();
		m_gauge->Draw(Vector3(motion.GetShownRatio(), 1.0f, 1.0f), rotation, Vector3(gaugeLeftX + shownWidthPixels / 2.0f, barCenterY, 0.0f));
	}
}

//----------------------------------------------------------------------------
//! バーの画像の後片付け
//----------------------------------------------------------------------------
void EnemyHpBar::Dispose()
{
	// unique_ptr で消えるのは CSprite だけなので、GPU に置いた画像は Dispose で手放す
	m_background->Dispose();
	m_gauge->Dispose();
	m_chip->Dispose();
}

//----------------------------------------------------------------------------
//! バーを出す敵の一覧を指定する。作った直後に1回呼ぶ
//----------------------------------------------------------------------------
void EnemyHpBar::SetEnemies(const std::vector<Enemy*>& enemies)
{
	m_enemies = &enemies;
}

//----------------------------------------------------------------------------
//! 画面の位置を計算するカメラを指定する。作った直後に1回呼ぶ
//----------------------------------------------------------------------------
void EnemyHpBar::SetCamera(const FollowCamera* camera)
{
	m_camera = camera;
}
