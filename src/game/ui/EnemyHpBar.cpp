#include "EnemyHpBar.h"
#include "system/renderer.h"
#include "game/actor/Enemy.h"
#include "game/camera/FollowCamera.h"

namespace
{
	constexpr const char* IMAGE_PATH = "assets/texture/UI/enemy_hpbar.png";

	constexpr int   BAR_WIDTH_PIXELS         = 60;
	constexpr int   BAR_HEIGHT_PIXELS        = 8;
	constexpr float OFFSET_ABOVE_HEAD_PIXELS = 12.0f;  // 頭のてっぺんから、バーの下の端まで

	// 敵の足元から頭のてっぺんまで（モデルの大きさ 1.0m。画面で見て調整する）
	constexpr float HEAD_HEIGHT = 1.0f;

	constexpr Color BACKGROUND_COLOR(0.0f, 0.0f, 0.0f, 0.6f);  // 少し透ける黒
	constexpr float GAUGE_ALPHA = 0.9f;
}

EnemyHpBar::EnemyHpBar(SceneBase* scene)
	: GameObject(scene)
{
}

void EnemyHpBar::Init()
{
	m_background = std::make_unique<CSprite>(BAR_WIDTH_PIXELS, BAR_HEIGHT_PIXELS, IMAGE_PATH);
	m_gauge      = std::make_unique<CSprite>(BAR_WIDTH_PIXELS, BAR_HEIGHT_PIXELS, IMAGE_PATH);

	// 背景の色は変わらないので、最初に1回だけ掛ける
	MATERIAL backgroundMaterial;
	backgroundMaterial.Diffuse = BACKGROUND_COLOR;
	backgroundMaterial.TextureEnable = TRUE;
	m_background->ModifyMtrl(backgroundMaterial);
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

		// ゲージの色はその場で割合から決める（満タン＝緑、0 に近いほど赤）
		const float hpRatio = enemy->GetHpRatio();
		MATERIAL gaugeMaterial;
		gaugeMaterial.Diffuse = Color(1.0f - hpRatio, hpRatio, 0.0f, GAUGE_ALPHA);
		gaugeMaterial.TextureEnable = TRUE;
		m_gauge->ModifyMtrl(gaugeMaterial);

		// CSprite は真ん中を中心に縮むので、縮めた幅の半分だけ右に置いて、左の端をそろえる
		const float gaugeWidthPixels = BAR_WIDTH_PIXELS * hpRatio;
		m_gauge->Draw(Vector3(hpRatio, 1.0f, 1.0f), rotation, Vector3(barLeftX + gaugeWidthPixels / 2.0f, barCenterY, 0.0f));
	}
}

void EnemyHpBar::Dispose()
{
	// unique_ptr は CSprite だけ消すので、GPU の画像は Dispose で手放す
	m_background->Dispose();
	m_gauge->Dispose();
}

void EnemyHpBar::SetEnemies(const std::vector<Enemy*>& enemies)
{
	m_enemies = &enemies;
}

void EnemyHpBar::SetCamera(const FollowCamera* camera)
{
	m_camera = camera;
}