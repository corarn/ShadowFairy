//----------------------------------------------------------------------------
//! @file  GameOverScene.cpp
//! @brief ゲームオーバーの画面 GameOverScene の実装
//----------------------------------------------------------------------------
#include "GameOverScene.h"
#include "main.h"
#include "system/renderer.h"
#include "system/scenemanager.h"
#include "game/common/InputLayer.h"

namespace
{
	//============================================================================
	//! @name 文字の画像
	//============================================================================
	//!@{

	constexpr const char* GAME_OVER_TEXT_PATH            = "assets/texture/Result/GAME_OVER.png";    //!< 「GAME OVER」の文字の画像
	constexpr int         GAME_OVER_TEXT_WIDTH_PIXELS    = 1024;      //!< 画像ファイルの幅と同じ
	constexpr int         GAME_OVER_TEXT_HEIGHT_PIXELS   = 256;       //!< 画像ファイルの高さと同じ
	constexpr float       GAME_OVER_TEXT_CENTER_Y_PIXELS = 300.0f;    //!< 画面の縦の真ん中（360）より少し上

	constexpr const char* PRESS_SPACE_PATH            = "assets/texture/Result/Press_Space.png";    //!< タイトルに戻る操作を知らせる文字
	constexpr int         PRESS_SPACE_WIDTH_PIXELS    = 480;       //!< タイトルの「Press Any Key」と同じ幅
	constexpr int         PRESS_SPACE_HEIGHT_PIXELS   = 96;        //!< タイトルの「Press Any Key」と同じ高さ
	constexpr float       PRESS_SPACE_CENTER_Y_PIXELS = 630.0f;    //!< タイトルの画面の「Press Any Key」と同じ位置

	//!@}

}    // namespace

//----------------------------------------------------------------------------
//! 画像は Init で作るため、ここでは何もしない
//----------------------------------------------------------------------------
GameOverScene::GameOverScene()
{
}

//----------------------------------------------------------------------------
//! 文字の画像を作る
//----------------------------------------------------------------------------
void GameOverScene::Init()
{
	m_gameOverText = std::make_unique<CSprite>(GAME_OVER_TEXT_WIDTH_PIXELS, GAME_OVER_TEXT_HEIGHT_PIXELS, GAME_OVER_TEXT_PATH);
	m_pressSpace   = std::make_unique<CSprite>(PRESS_SPACE_WIDTH_PIXELS,    PRESS_SPACE_HEIGHT_PIXELS,    PRESS_SPACE_PATH);
}

//----------------------------------------------------------------------------
//! 決定のボタンが押されたら、タイトルの画面に切り替える
//----------------------------------------------------------------------------
void GameOverScene::Update(uint64_t /*deltaTimeMicroseconds*/)
{
	if (InputLayer::GetInstance().IsDecideTriggered())
	{
		SceneManager::SetCurrentScene("TitleScene");
	}
}

//----------------------------------------------------------------------------
//! 文字の画像を、画面の真ん中に描く
//----------------------------------------------------------------------------
void GameOverScene::Draw(uint64_t /*deltaTimeMicroseconds*/)
{
	// 左上が (0, 0) の、画面のピクセルの座標で描く
	Renderer::SetWorldViewProjection2D();

	const Vector3 scale(1.0f, 1.0f, 1.0f);
	const Vector3 rotation(0.0f, 0.0f, 0.0f);

	m_gameOverText->Draw(scale, rotation, Vector3(SCREEN_WIDTH / 2.0f, GAME_OVER_TEXT_CENTER_Y_PIXELS, 0.0f));
	m_pressSpace->Draw(scale, rotation, Vector3(SCREEN_WIDTH / 2.0f, PRESS_SPACE_CENTER_Y_PIXELS, 0.0f));
}

//----------------------------------------------------------------------------
//! 文字の画像を手放す
//----------------------------------------------------------------------------
void GameOverScene::Dispose()
{
	// unique_ptr で消えるのは CSprite だけなので、GPU に置いた画像は Dispose で手放す
	m_gameOverText->Dispose();
	m_pressSpace->Dispose();
}
