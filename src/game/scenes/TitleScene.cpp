#include "TitleScene.h"
#include <cmath>                    // std::sin, std::fmod
#include <algorithm>                // std::clamp
#include <string>                   // std::string
#include <vector>                   // std::vector
#include "main.h"                   // SCREEN_WIDTH / SCREEN_HEIGHT
#include "system/renderer.h"
#include "system/scenemanager.h"
#include "system/Inputmanager.h"    // DIK_UP などのキー定数
#include "game/common/Units.h"
#include "system/AudioEngine.h"

namespace
{
	// 羽のない背景（menu.png と同じ構図の menu4.png）。羽は別の画像で重ねる
	constexpr const char* BACKGROUND_PATH = "assets/texture/Title/menu4.png";
	constexpr const char* CHOICE_PATH     = "assets/texture/Title/choice.png";

	// 羽（menu.png と menu4.png の差から切り抜き。光った羽は menu3.png から同じ形で）
	constexpr const char* WING_LEFT_PATH       = "assets/texture/Title/wing_left.png";
	constexpr const char* WING_RIGHT_PATH      = "assets/texture/Title/wing_right.png";
	constexpr const char* WING_LEFT_GLOW_PATH  = "assets/texture/Title/wing_left_glow.png";
	constexpr const char* WING_RIGHT_GLOW_PATH = "assets/texture/Title/wing_right_glow.png";

	// 目を閉じた絵（menu2.png の目のまわりだけ切り抜き、ふちをぼかした）
	constexpr const char* EYES_CLOSED_PATH = "assets/texture/Title/menu_eyes_closed.png";

	// 仮の画像（見本の動画の 0.9 秒のコマ）。あとで同じ名前で差し替える
	constexpr const char* INTRO_PATH      = "assets/texture/Title/intro.png";

	// 猫のアップの上の文字（Noto Serif JP の仮画像。差し替えてよい）
	constexpr const char* INTRO_LOGO_PATH     = "assets/texture/Title/intro_logo.png";
	constexpr const char* INTRO_SUBTITLE_PATH = "assets/texture/Title/intro_subtitle.png";

	constexpr const char* SPLASH_PATH        = "assets/texture/Title/Title_cat.png";
	constexpr const char* PRESS_ANY_KEY_PATH = "assets/texture/Title/Press_Any_Key.png";

	// DirectInput が見分けるキーの数（DIK_ の番号は 0〜255）
	constexpr int KEYBOARD_KEY_COUNT = 256;

	// ボタンの番号。LABEL_PATHS の並びと必ず一致させる
	constexpr int START_BUTTON    = 0;
	constexpr int SETTINGS_BUTTON = 1;
	constexpr int CONTROLS_BUTTON = 2;
	constexpr int EXIT_BUTTON     = 3;

	const std::vector<std::string> LABEL_PATHS =
	{
		"assets/texture/Title/START.png",
		"assets/texture/Title/SETTINGS.png",
		"assets/texture/Title/CONTROLS.png",
		"assets/texture/Title/EXIT.png",
	};

	// 背景画像の大きさ（切り抜いた絵の場所はこの画像のピクセルで書き、描くときに縮める）
	constexpr float MENU_IMAGE_WIDTH_PX  = 1672.0f;
	constexpr float MENU_IMAGE_HEIGHT_PX = 941.0f;

	// 切り抜いた範囲（左上x・左上y・幅・高さ）。透明な所のメモリがもったいないので画面いっぱいにしない（6.3MB → 羽 0.35MB・0.73MB、目 0.08MB）
	// 羽は付け根（左 x=1000、右 x=1145）が画像の真ん中に来るよう余白を足してある（CSprite は真ん中を軸に縮めるので付け根が動かない）
	constexpr int WING_LEFT_LEFT_PX     = 855;
	constexpr int WING_LEFT_TOP_PX      = 253;
	constexpr int WING_LEFT_WIDTH_PX    = 290;
	constexpr int WING_LEFT_HEIGHT_PX   = 300;
	constexpr int WING_RIGHT_LEFT_PX    = 820;
	constexpr int WING_RIGHT_TOP_PX     = 318;
	constexpr int WING_RIGHT_WIDTH_PX   = 650;
	constexpr int WING_RIGHT_HEIGHT_PX  = 282;
	constexpr int EYES_CLOSED_LEFT_PX   = 986;
	constexpr int EYES_CLOSED_TOP_PX    = 318;
	constexpr int EYES_CLOSED_WIDTH_PX  = 162;
	constexpr int EYES_CLOSED_HEIGHT_PX = 128;

	// はばたき＝羽の横幅を 0.75〜1.0 倍で行き来（回すと頭に重なる・0.75 より縮めるとほっぺにかかる）
	constexpr float WING_FLAP_CYCLE_SEC       = 1.0f;
	constexpr float WING_FLAP_SCALE_CENTER    = 0.875f;
	constexpr float WING_FLAP_SCALE_AMPLITUDE = 0.125f;

	// 羽の光＝光った羽の濃さを 0〜1 で行き来（はばたきよりゆっくり）
	constexpr float WINGS_GLOW_CYCLE_SEC       = 3.0f;
	constexpr float WINGS_GLOW_ALPHA_CENTER    = 0.5f;
	constexpr float WINGS_GLOW_ALPHA_AMPLITUDE = 0.5f;

	// まばたき（間隔ごとに最後の一瞬だけ閉じる。人は約0.1〜0.15秒）
	constexpr float EYES_BLINK_INTERVAL_SEC = 4.0f;
	constexpr float EYES_CLOSED_SEC         = 0.15f;

	// 画面全体の光の粒（森と水辺で生まれて、昇りながら揺れる）
	constexpr FloatingLights::Settings AMBIENT_LIGHTS =
	{
		.count                = 90,
		.spawnCenterX         = 640.0f,
		.spawnCenterY         = 470.0f,
		.spawnRadiusX         = 760.0f,
		.spawnRadiusY         = 280.0f,
		.minRiseSpeedPxPerSec = 12.0f,
		.maxRiseSpeedPxPerSec = 35.0f,
		.minSwayAmplitudePx   = 8.0f,
		.maxSwayAmplitudePx   = 30.0f,
		.minSwayCycleSec      = 3.0f,
		.maxSwayCycleSec      = 6.0f,
		.minSizePx            = 6.0f,
		.maxSizePx            = 20.0f,
		.minPeakAlpha         = 0.35f,
		.maxPeakAlpha         = 0.9f,
		.minLifeSec           = 5.0f,
		.maxLifeSec           = 10.0f,
	};

	// 羽のまわりの光（小さく・多く・すぐ消える。楕円は羽の光の切り抜き範囲から）
	constexpr FloatingLights::Settings WING_SPARKLES =
	{
		.count                = 160,
		.spawnCenterX         = 888.0f,
		.spawnCenterY         = 321.0f,
		.spawnRadiusX         = 291.0f,
		.spawnRadiusY         = 153.0f,
		.minRiseSpeedPxPerSec = 3.0f,
		.maxRiseSpeedPxPerSec = 12.0f,
		.minSwayAmplitudePx   = 2.0f,
		.maxSwayAmplitudePx   = 6.0f,
		.minSwayCycleSec      = 1.5f,
		.maxSwayCycleSec      = 3.0f,
		.minSizePx            = 2.0f,
		.maxSizePx            = 6.0f,
		.minPeakAlpha         = 0.6f,
		.maxPeakAlpha         = 1.0f,
		.minLifeSec           = 0.6f,
		.maxLifeSec           = 1.8f,
	};

	// 最初の絵（Title_cat.png）の羽のまわり（猫が小さいので粒も小さく・少なく・狭く）
	constexpr FloatingLights::Settings SPLASH_WING_SPARKLES =
	{
		.count                = 70,
		.spawnCenterX         = 1110.0f,
		.spawnCenterY         = 515.0f,
		.spawnRadiusX         = 70.0f,
		.spawnRadiusY         = 55.0f,
		.minRiseSpeedPxPerSec = 2.0f,
		.maxRiseSpeedPxPerSec = 8.0f,
		.minSwayAmplitudePx   = 1.0f,
		.maxSwayAmplitudePx   = 4.0f,
		.minSwayCycleSec      = 1.5f,
		.maxSwayCycleSec      = 3.0f,
		.minSizePx            = 1.5f,
		.maxSizePx            = 4.0f,
		.minPeakAlpha         = 0.6f,
		.maxPeakAlpha         = 1.0f,
		.minLifeSec           = 0.6f,
		.maxLifeSec           = 1.8f,
	};

	// 背景に描かれた枠を測って、画面の大きさに縮めた値
	constexpr float BUTTON_CENTER_X_PX       = 352.0f;
	constexpr float FIRST_BUTTON_CENTER_Y_PX = 413.0f;
	constexpr float BUTTON_SPACING_Y_PX      = 67.5f;

	// 金色の部分が背景の暗い枠に重なる大きさ
	constexpr int CHOICE_WIDTH_PX  = 360;
	constexpr int CHOICE_HEIGHT_PX = 166;

	// 一番長い CONTROLS が枠に収まる大きさ（4枚とも同じ）
	constexpr int LABEL_WIDTH_PX  = 234;
	constexpr int LABEL_HEIGHT_PX = 78;

	// Press Any Key（画像と同じ 5:1。ロゴの下の湖の上に置く）
	constexpr int   PRESS_ANY_KEY_WIDTH_PX    = 480;
	constexpr int   PRESS_ANY_KEY_HEIGHT_PX   = 96;
	constexpr float PRESS_ANY_KEY_CENTER_Y_PX = 630.0f;

	// 猫のアップの上の文字（画像の半分の大きさで、猫の足元に置く）
	constexpr int   INTRO_LOGO_WIDTH_PX        = 700;
	constexpr int   INTRO_LOGO_HEIGHT_PX       = 150;
	constexpr float INTRO_LOGO_CENTER_Y_PX     = 540.0f;
	constexpr int   INTRO_SUBTITLE_WIDTH_PX    = 700;
	constexpr int   INTRO_SUBTITLE_HEIGHT_PX   = 100;
	constexpr float INTRO_SUBTITLE_CENTER_Y_PX = 635.0f;

	// Press Any Key の点滅（濃さ 0.5〜1.0。光る枠より速く「押して」と呼びかける）
	constexpr float BLINK_CYCLE_SEC       = 1.5f;
	constexpr float BLINK_ALPHA_CENTER    = 0.75f;
	constexpr float BLINK_ALPHA_AMPLITUDE = 0.25f;

	// 光る枠が1回ふくらんで戻る時間（猫の浮遊と同じ）
	constexpr float GLOW_CYCLE_SEC = 2.0f;

	// 濃さ 0.77〜1.03（1.0 を超えたぶんは頭打ちで、濃い所で少し止まって見える）
	constexpr float GLOW_ALPHA_CENTER    = 0.9f;
	constexpr float GLOW_ALPHA_AMPLITUDE = 0.13f;

	// 大きさ 1.00〜1.04（小さいと暗い枠がはみ出し、大きいと隣にかぶる）
	constexpr float GLOW_SCALE_CENTER    = 1.02f;
	constexpr float GLOW_SCALE_AMPLITUDE = 0.02f;

	// キーを押してから：① 最初の絵が消える → ② 猫のアップだけ → ③ 猫のアップが消える

	// ① 場面が大きく変わるので③より長め
	constexpr float SPLASH_FADE_SEC = 0.6f;

	// ② この間に文字が出て消える
	constexpr float INTRO_HOLD_SEC = 2.6f;

	// ③ 見本は約0.2秒だが、目で追えないので長め
	constexpr float CROSSFADE_SEC = 0.4f;

	// 猫のアップは 1.12倍 → 等倍へ引いていく（1.0 より小さいと端にすき間ができる）
	constexpr float INTRO_ZOOM_START_SCALE = 1.12f;
	constexpr float INTRO_ZOOM_SEC         = SPLASH_FADE_SEC + INTRO_HOLD_SEC;

	// 文字が出る秒（「Shadow Fairy」→ 線と「黒の妖精の物語」→ ③の前に両方消える）
	constexpr float INTRO_LOGO_FADE_IN_START_SEC     = 0.9f;
	constexpr float INTRO_SUBTITLE_FADE_IN_START_SEC = 1.5f;
	constexpr float INTRO_TEXT_FADE_IN_SEC           = 0.6f;
	constexpr float INTRO_TEXT_FADE_OUT_START_SEC    = 2.7f;
	constexpr float INTRO_TEXT_FADE_OUT_SEC          = 0.4f;

	// 番号から縦の位置を出す（枠と文字の両方で使う）
	float ButtonCenterY(int button)
	{
		return FIRST_BUTTON_CENTER_Y_PX + button * BUTTON_SPACING_Y_PX;
	}

	// startSec から durationSec かけての進み具合（0〜1 に止める）
	float Progress(float seconds, float startSec, float durationSec)
	{
		return std::clamp((seconds - startSec) / durationSec, 0.0f, 1.0f);
	}

	// 濃さを 1 → 0 にする
	float FadeOutAlpha(float seconds, float startSec, float durationSec)
	{
		return 1.0f - Progress(seconds, startSec, durationSec);
	}

	// 濃さを 0 → 1 にする
	float FadeInAlpha(float seconds, float startSec, float durationSec)
	{
		return Progress(seconds, startSec, durationSec);
	}

	// 切り抜いた絵を背景と同じ縮め方で元の場所に重ねる（widthRatio は横幅の倍率、はばたき用）
	void DrawMenuPatch(CSprite& patch, int leftPx, int topPx, int widthPx, int heightPx, float widthRatio = 1.0f)
	{
		const float scaleX = SCREEN_WIDTH  / MENU_IMAGE_WIDTH_PX;
		const float scaleY = SCREEN_HEIGHT / MENU_IMAGE_HEIGHT_PX;

		const Vector3 scale(scaleX * widthRatio, scaleY, 1.0f);
		const Vector3 rotation(0.0f, 0.0f, 0.0f);
		const Vector3 center((leftPx + widthPx / 2.0f) * scaleX, (topPx + heightPx / 2.0f) * scaleY, 0.0f);
		patch.Draw(scale, rotation, center);
	}

	// 画像の濃さを変える（色を掛けるので RGB は 1 のまま）
	void SetSpriteAlpha(CSprite& sprite, float alpha)
	{
		MATERIAL material{};
		material.Diffuse       = Color(1.0f, 1.0f, 1.0f, alpha);
		material.TextureEnable = TRUE;
		sprite.ModifyMtrl(material);
	}

	// どのキーでもいいので全部見る
	bool IsAnyKeyTriggered()
	{
		CInputManager& input = CInputManager::GetInstance();

		for (int key = 0; key < KEYBOARD_KEY_COUNT; ++key)
		{
			if (input.IsKeyTriggered(key))
			{
				return true;
			}
		}
		return false;
	}
}

TitleScene::TitleScene()
{
}

void TitleScene::init()
{
	background    = std::make_unique<CSprite>(SCREEN_WIDTH,         SCREEN_HEIGHT,         BACKGROUND_PATH);
	wingLeft      = std::make_unique<CSprite>(WING_LEFT_WIDTH_PX,   WING_LEFT_HEIGHT_PX,   WING_LEFT_PATH);
	wingRight     = std::make_unique<CSprite>(WING_RIGHT_WIDTH_PX,  WING_RIGHT_HEIGHT_PX,  WING_RIGHT_PATH);
	wingLeftGlow  = std::make_unique<CSprite>(WING_LEFT_WIDTH_PX,   WING_LEFT_HEIGHT_PX,   WING_LEFT_GLOW_PATH);
	wingRightGlow = std::make_unique<CSprite>(WING_RIGHT_WIDTH_PX,  WING_RIGHT_HEIGHT_PX,  WING_RIGHT_GLOW_PATH);
	eyesClosed    = std::make_unique<CSprite>(EYES_CLOSED_WIDTH_PX, EYES_CLOSED_HEIGHT_PX, EYES_CLOSED_PATH);
	choiceFrame   = std::make_unique<CSprite>(CHOICE_WIDTH_PX,      CHOICE_HEIGHT_PX,      CHOICE_PATH);

	ambientLights.Init(AMBIENT_LIGHTS);
	wingSparkles. Init(WING_SPARKLES);

	// 画面全体の粒は、ボタンの画面と同じ設定を使い回す
	splashLights.Init(AMBIENT_LIGHTS);
	splashWingSparkles.Init(SPLASH_WING_SPARKLES);

	for (int button = 0; button < BUTTON_COUNT; ++button)
	{
		labels[button] = std::make_unique<CSprite>
			(
				LABEL_WIDTH_PX,
				LABEL_HEIGHT_PX,
				LABEL_PATHS.at(button)
			);
	}

	intro         = std::make_unique<CSprite>(SCREEN_WIDTH, SCREEN_HEIGHT, INTRO_PATH);
	introLogo     = std::make_unique<CSprite>(INTRO_LOGO_WIDTH_PX, INTRO_LOGO_HEIGHT_PX, INTRO_LOGO_PATH);
	introSubtitle = std::make_unique<CSprite>(INTRO_SUBTITLE_WIDTH_PX, INTRO_SUBTITLE_HEIGHT_PX, INTRO_SUBTITLE_PATH);
	splash        = std::make_unique<CSprite>(SCREEN_WIDTH, SCREEN_HEIGHT, SPLASH_PATH);
	pressAnyKey   = std::make_unique<CSprite>(PRESS_ANY_KEY_WIDTH_PX, PRESS_ANY_KEY_HEIGHT_PX, PRESS_ANY_KEY_PATH);

	// タイトルの曲
	AudioEngine::PlayBgm(L"title.wav");
}

void TitleScene::update(uint64_t deltatime)
{
	const float deltaSeconds = deltatime / MICROSECONDS_PER_SEC;

	elapsedSeconds += deltaSeconds;

	// 見えた瞬間にもう漂っているよう、前から動かしておく
	ambientLights.Update(deltaSeconds);
	wingSparkles.Update(deltaSeconds);

	// 最初の絵が消えたら動かさない
	if (introSeconds < SPLASH_FADE_SEC)
	{
		splashLights.Update(deltaSeconds);
		splashWingSparkles.Update(deltaSeconds);
	}

	if (!hasPressedAnyKey)
	{
		WaitForAnyKey();
		return;
	}

	introSeconds += deltaSeconds;

	if (!IsIntroFinished())
	{
		return;
	}

	MoveSelection();
	Decide();
}

void TitleScene::draw(uint64_t /*deltatime*/)
{
	// 2D座標（左上が (0,0)）
	Renderer::SetWorldViewProjection2D();

	const Vector3 scale   (1.0f, 1.0f, 1.0f);
	const Vector3 rotation(0.0f, 0.0f, 0.0f);

	background->Draw(scale, rotation, Vector3(SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f, 0.0f));

	// 羽の切り抜きが目にかかるので、目は羽の後
	DrawWings();
	DrawEyesBlink();

	// 光の粒は猫より手前・ボタンより奥（文字が読みにくくならないように）
	lightsDrawTimer.Start();
	ambientLights.Draw();
	wingSparkles.Draw();
	lightsDrawTimer.Stop();

	// 枠は文字より先（後だと紫で文字が隠れる）
	DrawChoiceFrame();

	for (int button = 0; button < BUTTON_COUNT; ++button)
	{
		labels[button]->Draw(scale, rotation, Vector3(BUTTON_CENTER_X_PX, ButtonCenterY(button), 0.0f));
	}

	// 下から ボタンの画面 → 猫のアップ → その上の文字 → 最初の絵（上が薄くなると下が見える）
	DrawIntro();
	DrawIntroText();
	DrawSplash();

	lightsDrawTimer.EndFrame();
}

void TitleScene::dispose()
{
	// unique_ptr は CSprite だけ消すので、GPU の画像は Dispose で手放す
	background->Dispose();
	wingLeft->Dispose();
	wingRight->Dispose();
	wingLeftGlow->Dispose();
	wingRightGlow->Dispose();
	eyesClosed->Dispose();
	choiceFrame->Dispose();
	ambientLights.Dispose();
	wingSparkles.Dispose();
	splashLights.Dispose();
	splashWingSparkles.Dispose();

	for (auto& label : labels)
	{
		label->Dispose();
	}

	intro->Dispose();
	introLogo->Dispose();
	introSubtitle->Dispose();
	splash->Dispose();
	pressAnyKey->Dispose();
}

void TitleScene::WaitForAnyKey()
{
	if (IsAnyKeyTriggered())
	{
		hasPressedAnyKey = true;
	}
}

void TitleScene::MoveSelection()
{
	CInputManager& input = CInputManager::GetInstance();

	// 一番下で↓なら一番上へ（% BUTTON_COUNT）
	if (input.IsKeyTriggered(DIK_DOWN))
	{
		selectedButton = (selectedButton + 1) % BUTTON_COUNT;
	}

	// 先に BUTTON_COUNT を足してマイナスを防ぐ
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
		// ウィンドウの×と同じ終わり方
		PostQuitMessage(0);
		break;

	default:
		// 設定・操作説明は行き先がまだ無い
		break;
	}
}

void TitleScene::DrawWings()
{
	// どちらも光る枠と同じ「中心 + 振れ幅 × sin」
	const float flapRatio = WING_FLAP_SCALE_CENTER + WING_FLAP_SCALE_AMPLITUDE * std::sin((2.0f * PI / WING_FLAP_CYCLE_SEC) * elapsedSeconds);
	const float glowAlpha = WINGS_GLOW_ALPHA_CENTER + WINGS_GLOW_ALPHA_AMPLITUDE * std::sin((2.0f * PI / WINGS_GLOW_CYCLE_SEC) * elapsedSeconds);

	DrawMenuPatch(*wingLeft,  WING_LEFT_LEFT_PX,  WING_LEFT_TOP_PX,  WING_LEFT_WIDTH_PX,  WING_LEFT_HEIGHT_PX,  flapRatio);
	DrawMenuPatch(*wingRight, WING_RIGHT_LEFT_PX, WING_RIGHT_TOP_PX, WING_RIGHT_WIDTH_PX, WING_RIGHT_HEIGHT_PX, flapRatio);

	// 光った羽を同じ縮め方で重ねる（濃さ 0 = ふつう、1 = 光った羽）
	SetSpriteAlpha(*wingLeftGlow,  glowAlpha);
	SetSpriteAlpha(*wingRightGlow, glowAlpha);
	DrawMenuPatch(*wingLeftGlow,  WING_LEFT_LEFT_PX,  WING_LEFT_TOP_PX,  WING_LEFT_WIDTH_PX,  WING_LEFT_HEIGHT_PX,  flapRatio);
	DrawMenuPatch(*wingRightGlow, WING_RIGHT_LEFT_PX, WING_RIGHT_TOP_PX, WING_RIGHT_WIDTH_PX, WING_RIGHT_HEIGHT_PX, flapRatio);
}

void TitleScene::DrawEyesBlink()
{
	// 区切りの中の何秒目か（最後の EYES_CLOSED_SEC だけ閉じる）
	const float secondsInInterval = std::fmod(elapsedSeconds, EYES_BLINK_INTERVAL_SEC);
	if (secondsInInterval < EYES_BLINK_INTERVAL_SEC - EYES_CLOSED_SEC)
	{
		return;
	}

	DrawMenuPatch(*eyesClosed, EYES_CLOSED_LEFT_PX, EYES_CLOSED_TOP_PX, EYES_CLOSED_WIDTH_PX, EYES_CLOSED_HEIGHT_PX);
}

void TitleScene::DrawChoiceFrame()
{
	// GLOW_CYCLE_SEC で sin が1周（濃さと大きさに同じ値＝1つの呼吸に見える）
	const float wave = std::sin((2.0f * PI / GLOW_CYCLE_SEC) * elapsedSeconds);

	const float glowAlpha = GLOW_ALPHA_CENTER + GLOW_ALPHA_AMPLITUDE * wave;
	const float glowScale = GLOW_SCALE_CENTER + GLOW_SCALE_AMPLITUDE * wave;

	SetSpriteAlpha(*choiceFrame, glowAlpha);

	const Vector3 scale(glowScale, glowScale, 1.0f);
	const Vector3 rotation(0.0f, 0.0f, 0.0f);
	choiceFrame->Draw(scale, rotation, Vector3(BUTTON_CENTER_X_PX, ButtonCenterY(selectedButton), 0.0f));
}

void TitleScene::DrawIntro()
{
	// 消えきったら描かない
	if (IsIntroFinished())
	{
		return;
	}

	// ①②が終わったら消え始める（③）
	SetSpriteAlpha(*intro, FadeOutAlpha(introSeconds, SPLASH_FADE_SEC + INTRO_HOLD_SEC, CROSSFADE_SEC));

	// 残りの割合を2乗して、だんだんゆっくり止める（そのままだと最後にカクッと止まる）
	const float remaining = 1.0f - Progress(introSeconds, 0.0f, INTRO_ZOOM_SEC);
	const float zoom      = 1.0f + (INTRO_ZOOM_START_SCALE - 1.0f) * remaining * remaining;

	const Vector3 scale(zoom, zoom, 1.0f);
	const Vector3 rotation(0.0f, 0.0f, 0.0f);
	intro->Draw(scale, rotation, Vector3(SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f, 0.0f));
}

void TitleScene::DrawIntroText()
{
	// 猫のアップと一緒に描かなくなる
	if (IsIntroFinished())
	{
		return;
	}

	// 出てくる濃さ × 消えていく濃さ
	const float fadeOut       = FadeOutAlpha(introSeconds, INTRO_TEXT_FADE_OUT_START_SEC, INTRO_TEXT_FADE_OUT_SEC);
	const float logoAlpha     = FadeInAlpha(introSeconds, INTRO_LOGO_FADE_IN_START_SEC, INTRO_TEXT_FADE_IN_SEC) * fadeOut;
	const float subtitleAlpha = FadeInAlpha(introSeconds, INTRO_SUBTITLE_FADE_IN_START_SEC, INTRO_TEXT_FADE_IN_SEC) * fadeOut;

	SetSpriteAlpha(*introLogo, logoAlpha);
	SetSpriteAlpha(*introSubtitle, subtitleAlpha);

	const Vector3 scale(1.0f, 1.0f, 1.0f);
	const Vector3 rotation(0.0f, 0.0f, 0.0f);
	introLogo->Draw(scale, rotation, Vector3(SCREEN_WIDTH / 2.0f, INTRO_LOGO_CENTER_Y_PX, 0.0f));
	introSubtitle->Draw(scale, rotation, Vector3(SCREEN_WIDTH / 2.0f, INTRO_SUBTITLE_CENTER_Y_PX, 0.0f));
}

void TitleScene::DrawSplash()
{
	// キーを押すまで introSeconds は 0 なので、くっきりのまま
	const float alpha = FadeOutAlpha(introSeconds, 0.0f, SPLASH_FADE_SEC);

	// 消えきったら描かない
	if (alpha <= 0.0f)
	{
		return;
	}

	// 点滅（中心 + 振れ幅 × sin）
	const float blinkAlpha = BLINK_ALPHA_CENTER + BLINK_ALPHA_AMPLITUDE * std::sin((2.0f * PI / BLINK_CYCLE_SEC) * elapsedSeconds);

	SetSpriteAlpha(*splash, alpha);

	// 掛けると、点滅しながら絵と一緒に消える
	SetSpriteAlpha(*pressAnyKey, blinkAlpha * alpha);

	const Vector3 scale(1.0f, 1.0f, 1.0f);
	const Vector3 rotation(0.0f, 0.0f, 0.0f);
	splash->Draw(scale, rotation, Vector3(SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f, 0.0f));

	// 光の粒は絵の上・文字の下（絵の濃さを掛けて一緒に消す）
	lightsDrawTimer.Start();
	splashLights.Draw(alpha);
	splashWingSparkles.Draw(alpha);
	lightsDrawTimer.Stop();

	pressAnyKey->Draw(scale, rotation, Vector3(SCREEN_WIDTH / 2.0f, PRESS_ANY_KEY_CENTER_Y_PX, 0.0f));
}

bool TitleScene::IsIntroFinished() const
{
	return hasPressedAnyKey && introSeconds >= SPLASH_FADE_SEC + INTRO_HOLD_SEC + CROSSFADE_SEC;
}
