#include "TitleScene.h"
#include "main.h"                   // SCREEN_WIDTH / SCREEN_HEIGHT
#include "system/renderer.h"
#include "system/scenemanager.h"
#include "system/Inputmanager.h"    // DIK_UP などのキー定数を使うため

namespace
{
	constexpr const char* BACKGROUND_PATH = "assets/texture/Title/menu.png";
	constexpr const char* CHOICE_PATH     = "assets/texture/Title/choice.png";

	// ボタンの番号。LABEL_PATHS の並びと必ず一致させる
	constexpr int START_BUTTON    = 0;
	constexpr int SETTINGS_BUTTON = 1;
	constexpr int CONTROLS_BUTTON = 2;
	constexpr int EXIT_BUTTON     = 3;

	constexpr const char* LABEL_PATHS[TitleScene::BUTTON_COUNT] =
	{
		"assets/texture/Title/START.png",
		"assets/texture/Title/SETTINGS.png",
		"assets/texture/Title/CONTROLS.png",
		"assets/texture/Title/EXIT.png",
	};

	// 背景画像(1672x941)に描かれた枠を測って、画面(1280x720)の大きさに縮めた値
	constexpr float BUTTON_CENTER_X_PX       = 352.0f;
	constexpr float FIRST_BUTTON_CENTER_Y_PX = 413.0f;
	constexpr float BUTTON_SPACING_Y_PX      = 67.5f;

	// 光る枠の金色の部分が、背景の暗い枠にちょうど重なる大きさ
	constexpr int CHOICE_WIDTH_PX  = 360;
	constexpr int CHOICE_HEIGHT_PX = 166;

	// 一番長い CONTROLS が枠の内側に収まる大きさ。4枚とも同じ大きさで描く
	constexpr int LABEL_WIDTH_PX  = 234;
	constexpr int LABEL_HEIGHT_PX = 78;

	// 番号から縦の位置を出す。枠と文字の両方で使うので1か所にまとめた
	float ButtonCenterY(int button)
	{
		return FIRST_BUTTON_CENTER_Y_PX + button * BUTTON_SPACING_Y_PX;
	}
}

TitleScene::TitleScene()
{
}

void TitleScene::init()
{
	background  = std::make_unique<CSprite>(SCREEN_WIDTH, SCREEN_HEIGHT, BACKGROUND_PATH);
	choiceFrame = std::make_unique<CSprite>(CHOICE_WIDTH_PX, CHOICE_HEIGHT_PX, CHOICE_PATH);

	for (int button = 0; button < BUTTON_COUNT; ++button)
	{
		labels[button] = std::make_unique<CSprite>(LABEL_WIDTH_PX, LABEL_HEIGHT_PX, LABEL_PATHS[button]);
	}
}

void TitleScene::update(uint64_t /*deltatime*/)
{
	MoveSelection();
	Decide();
}

void TitleScene::draw(uint64_t /*deltatime*/)
{
	// 2D用の座標にする。左上が(0,0)、右下が(1280,720)
	Renderer::SetWorldViewProjection2D();

	const Vector3 scale(1.0f, 1.0f, 1.0f);
	const Vector3 rotation(0.0f, 0.0f, 0.0f);

	background->Draw(scale, rotation, Vector3(SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f, 0.0f));

	// 光る枠は文字より先に描く。後に描くと、枠の中の紫で文字が隠れる
	choiceFrame->Draw(scale, rotation, Vector3(BUTTON_CENTER_X_PX, ButtonCenterY(selectedButton), 0.0f));

	for (int button = 0; button < BUTTON_COUNT; ++button)
	{
		labels[button]->Draw(scale, rotation, Vector3(BUTTON_CENTER_X_PX, ButtonCenterY(button), 0.0f));
	}
}

void TitleScene::dispose()
{
	// unique_ptr が消すのは CSprite そのものだけ。中の GPU の画像は Dispose で明示的に手放す
	background->Dispose();
	choiceFrame->Dispose();

	for (auto& label : labels)
	{
		label->Dispose();
	}
}

void TitleScene::MoveSelection()
{
	CInputManager& input = CInputManager::GetInstance();

	// 一番下で↓を押したら一番上に戻る。% BUTTON_COUNT で 4 が 0 になる
	if (input.IsKeyTriggered(DIK_DOWN))
	{
		selectedButton = (selectedButton + 1) % BUTTON_COUNT;
	}

	// ただ -1 すると 0 のときに -1 になってしまう。先に BUTTON_COUNT を足して、マイナスにならないようにしている
	if (input.IsKeyTriggered(DIK_UP))
	{
		selectedButton = (selectedButton + BUTTON_COUNT - 1) % BUTTON_COUNT;
	}
}

void TitleScene::Decide()
{
	if (!CInputManager::GetInstance().IsKeyTriggered(DIK_RETURN))
	{
		return;
	}

	switch (selectedButton)
	{
	case START_BUTTON:
		SceneManager::SetCurrentScene("PlayScene");
		break;

	case EXIT_BUTTON:
		// ウィンドウの×で閉じたときと同じ終わり方にする
		PostQuitMessage(0);
		break;

	default:
		// 設定・操作説明は行き先がまだ無いので、押しても何もしない
		break;
	}
}
