#include	<iostream>
#include	<cstdint>
#include	"application.h"
#include	"system/renderer.h"
#include    "system/DebugUI.h"
#include    "system/CDirectInput.h"
#include	"system/scenemanager.h"
#include	"fpscontrol.h"
#include	"system/inputmanager.h"
#include	"system/AudioEngine.h"
#include	"game/common/InputLayer.h"  

void gameinit() 
{
	// レンダラの初期化    
	Renderer::Init();

	// サウンドの初期化
	AudioEngine::Init();

	// DirectInputの初期化
	CDirectInput::GetInstance().Init(Application::GetHInstance(), 
		Application::GetWindow(),
		Application::GetWidth(),
		Application::GetHeight());

	// コントローラーの初期化（キーボードは上の CDirectInput）
	InputLayer::GetInstance().Init(Application::GetHInstance(), Application::GetWindow());

	// デバッグUIの初期化
	DebugUI::Init(Renderer::GetDevice(), Renderer::GetDeviceContext());

	// シーンマネージャの初期化
	SceneManager::Init();

	//　シーン選択
	SceneManager::SetCurrentScene("TitleScene");

}

void gameupdate(uint64_t deltatime)
{

	CInputManager::GetInstance().Update();

	InputLayer::GetInstance().Update();

		// シーンマネージャの更新
	SceneManager::Update(deltatime);

	// サウンドの更新（毎フレーム必須）
	AudioEngine::Update();
}

void gamedraw(uint64_t deltatime) 
{
	// レンダリング前処理
	Renderer::Begin();

	// シーンマネージャの描画
	SceneManager::Draw(deltatime);

	// デバッグUIの描画
	DebugUI::Render();

	// レンダリング後処理
	Renderer::End();
}

void gamedispose() 
{
	// コントローラーの終了処理
	InputLayer::GetInstance().Dispose();

	// デバッグUIの終了処理
	DebugUI::DisposeUI();

	// シーンマネージャの終了処理
	SceneManager::Dispose();

	// サウンドの終了処理（シーンが使い終わってから）
	AudioEngine::Dispose();

	// レンダラの終了処理
	Renderer::Dispose();

}

void gameloop()
{
	// 60FPSで動かす
	static FPS fpsrate(65);

	// 前フレームからの経過時間を取得
	uint64_t delta_time = fpsrate.BeginFrame();

//	std::cout << delta_time << std::endl;

	// 更新処理
	gameupdate(delta_time);

	// 描画処理
	gamedraw(delta_time);

	// 60FPSになるように待機
	fpsrate.EndFrame();
}