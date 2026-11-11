#include "ClearScene.h"
#include "main.h"                   // SCREEN_WIDTH
#include "system/renderer.h"
#include "system/scenemanager.h"
#include "game/common/InputLayer.h"

namespace
{
	// 大きさは画像ファイルと同じ
	constexpr const char* CLEAR_TEXT_PATH            = "assets/texture/Result/CLEAR.png";
	constexpr int         CLEAR_TEXT_WIDTH_PIXELS    = 1024;
	constexpr int         CLEAR_TEXT_HEIGHT_PIXELS   = 256;
	constexpr float       CLEAR_TEXT_CENTER_Y_PIXELS = 300.0f;

	// 位置はタイトルの Press Any Key と同じ
	constexpr const char* PRESS_SPACE_PATH            = "assets/texture/Result/Press_Space.png";
	constexpr int         PRESS_SPACE_WIDTH_PIXELS    = 480;
	constexpr int         PRESS_SPACE_HEIGHT_PIXELS   = 96;
	constexpr float       PRESS_SPACE_CENTER_Y_PIXELS = 630.0f;
}

ClearScene::ClearScene()
{
}

void ClearScene::Init()
{
	m_clearText  = std::make_unique<CSprite>(CLEAR_TEXT_WIDTH_PIXELS,  CLEAR_TEXT_HEIGHT_PIXELS,  CLEAR_TEXT_PATH);
	m_pressSpace = std::make_unique<CSprite>(PRESS_SPACE_WIDTH_PIXELS, PRESS_SPACE_HEIGHT_PIXELS, PRESS_SPACE_PATH);
}

void ClearScene::Update(uint64_t /*deltaTimeMicroseconds*/)
{
	if (InputLayer::GetInstance().IsDecideTriggered())
	{
		SceneManager::SetCurrentScene("TitleScene");
	}
}

void ClearScene::Draw(uint64_t /*deltaTimeMicroseconds*/)
{
	// 2D座標（左上が (0,0)）
	Renderer::SetWorldViewProjection2D();

	const Vector3 scale(1.0f, 1.0f, 1.0f);
	const Vector3 rotation(0.0f, 0.0f, 0.0f);

	m_clearText->Draw(scale, rotation, Vector3(SCREEN_WIDTH / 2.0f, CLEAR_TEXT_CENTER_Y_PIXELS, 0.0f));
	m_pressSpace->Draw(scale, rotation, Vector3(SCREEN_WIDTH / 2.0f, PRESS_SPACE_CENTER_Y_PIXELS, 0.0f));
}

void ClearScene::Dispose()
{
	// unique_ptr は CSprite だけ消すので、GPU の画像は Dispose で手放す
	m_clearText->Dispose();
	m_pressSpace->Dispose();
}