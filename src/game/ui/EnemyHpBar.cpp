#include "EnemyHpBar.h"
#include "system/renderer.h"
#include "game/actor/Enemy.h"
#include "game/camera/FollowCamera.h"

namespace
{
	constexpr const char* IMAGE_PATH = "assets/texture/UI/enemy_hpbar.png";

	// 大きさ（カストロさんの見本と同じ 64×10・内側に 2 ピクセルの縁）
	constexpr int   BAR_WIDTH_PIXELS         = 64;
	constexpr int   BAR_HEIGHT_PIXELS        = 10;
	constexpr int   BORDER_PIXELS            = 2;      // 黒い枠の太さ。ゲージはこの内側に描く
	constexpr int   GAUGE_WIDTH_PIXELS       = BAR_WIDTH_PIXELS  - BORDER_PIXELS * 2;
	constexpr int   GAUGE_HEIGHT_PIXELS      = BAR_HEIGHT_PIXELS - BORDER_PIXELS * 2;
	constexpr float OFFSET_ABOVE_HEAD_PIXELS = 12.0f;  // 頭のてっぺんから、バーの下の端まで

	// 敵の足元から頭のてっぺんまで（モデルの大きさ 1.0m。画面で見て調整する）
	constexpr float HEAD_HEIGHT = 1.0f;

	// 色（カストロさんの見本と同じ）
	constexpr Color BACKGROUND_COLOR(0.0f, 0.0f, 0.0f, 0.65f);  // 少し透ける黒
	constexpr Color GAUGE_COLOR(0.90f, 0.24f, 0.24f, 1.0f);     // 敵は赤（RGB 230, 60, 60）。プレイヤーの緑と見分けるため
	constexpr Color CHIP_COLOR(1.0f, 1.0f, 1.0f, 1.0f);         // 減ったぶんは白
}

EnemyHpBar::EnemyHpBar(SceneBase* scene)
	: GameObject(scene)
{
}

void EnemyHpBar::Init()
{
	m_background = std::make_unique<CSprite>(BAR_WIDTH_PIXELS, BAR_HEIGHT_PIXELS, IMAGE_PATH);
	m_gauge      = std::make_unique<CSprite>(GAUGE_WIDTH_PIXELS, GAUGE_HEIGHT_PIXELS, IMAGE_PATH);
	m_chip       = std::make_unique<CSprite>(GAUGE_WIDTH_PIXELS, GAUGE_HEIGHT_PIXELS, IMAGE_PATH);

	// 背景もゲージも色は変わらないので、最初に1回だけ掛ける
	MATERIAL backgroundMaterial;
	backgroundMaterial.Diffuse = BACKGROUND_COLOR;
	backgroundMaterial.TextureEnable = TRUE;
	m_background->ModifyMtrl(backgroundMaterial);

	MATERIAL gaugeMaterial;
	gaugeMaterial.Diffuse = GAUGE_COLOR;
	gaugeMaterial.TextureEnable = TRUE;
	m_gauge->ModifyMtrl(gaugeMaterial);

	MATERIAL chipMaterial;
	chipMaterial.Diffuse = CHIP_COLOR;
	chipMaterial.TextureEnable = TRUE;
	m_chip->ModifyMtrl(chipMaterial);
}

void EnemyHpBar::Update(uint64_t /*deltaTimeMicroseconds*/)
{
	// 毎フレーム覚えることはない（Draw で今いる敵を見に行く）
}

void EnemyHpBar::Draw(uint64_t /*deltaTimeMicroseconds*/)
{
	// 2D座標（左上が (0,0)）で描く
	Renderer::SetWorldViewProjection2D();

	const Vector3 rotation(0.0f, 0.0f, 0.0f);

	for (const Enemy* enemy : *m_enemies)
	{
		// 倒れて飛んでいる敵には出さない（倒した瞬間にバーが消えて「倒した」がはっきりする）
		if (enemy->IsDying())
		{
			continue;
		}

		// 頭のてっぺんを画面の位置に直す
		const Vector3 headTop = enemy->GetSRT().pos + Vector3(0.0f, HEAD_HEIGHT, 0.0f);
		const Vector3 headTopScreen = m_camera->ComputeScreenPosition(headTop);

		const float barCenterY = headTopScreen.y - OFFSET_ABOVE_HEAD_PIXELS - BAR_HEIGHT_PIXELS / 2.0f;
		const float barLeftX   = headTopScreen.x - BAR_WIDTH_PIXELS / 2.0f;

		// 背景はいつも全部の幅
		m_background->Draw(Vector3(1.0f, 1.0f, 1.0f), rotation, Vector3(headTopScreen.x, barCenterY, 0.0f));

		// ゲージは黒い枠の内側に描く。白 → 赤の順に描いて、赤が縮んだぶんだけ白が見える
		const HpBarMotion& motion = enemy->GetHpBarMotion();
		const float gaugeLeftX    = barLeftX + BORDER_PIXELS;

		// CSprite は真ん中を中心に縮むので、縮めた幅の半分だけ右に置いて、左の端をそろえる
		const float chipWidthPixels = GAUGE_WIDTH_PIXELS * motion.GetChipRatio();
		m_chip->Draw(Vector3(motion.GetChipRatio(), 1.0f, 1.0f), rotation, Vector3(gaugeLeftX + chipWidthPixels / 2.0f, barCenterY, 0.0f));

		const float shownWidthPixels = GAUGE_WIDTH_PIXELS * motion.GetShownRatio();
		m_gauge->Draw(Vector3(motion.GetShownRatio(), 1.0f, 1.0f), rotation, Vector3(gaugeLeftX + shownWidthPixels / 2.0f, barCenterY, 0.0f));
	}
}

void EnemyHpBar::Dispose()
{
	// unique_ptr は CSprite だけ消すので、GPU の画像は Dispose で手放す
	m_background->Dispose();
	m_gauge->Dispose();
	m_chip->Dispose();
}

void EnemyHpBar::SetEnemies(const std::vector<Enemy*>& enemies)
{
	m_enemies = &enemies;
}

void EnemyHpBar::SetCamera(const FollowCamera* camera)
{
	m_camera = camera;
}