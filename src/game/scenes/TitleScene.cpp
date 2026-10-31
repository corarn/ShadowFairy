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
#include "game/common/KeyInput.h"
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
	constexpr const char* INTRO_PATH = "assets/texture/Title/intro.png";

	// 猫のアップの上の文字
	constexpr const char* INTRO_LOGO_PATH     = "assets/texture/Title/intro_logo.png";
	constexpr const char* INTRO_SUBTITLE_PATH = "assets/texture/Title/intro_subtitle.png";

	constexpr const char* SPLASH_PATH        = "assets/texture/Title/Title_cat.png";
	constexpr const char* PRESS_ANY_KEY_PATH = "assets/texture/Title/Press_Any_Key.png";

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
	constexpr float MENU_IMAGE_WIDTH_PIXELS  = 1672.0f;
	constexpr float MENU_IMAGE_HEIGHT_PIXELS = 941.0f;

	// 切り抜いた範囲（左上x・左上y・幅・高さ）。透明な所のメモリがもったいないので画面いっぱいにしない（6.3MB → 羽 0.35MB・0.73MB、目 0.08MB）
	// 羽は付け根（左 x=1000、右 x=1145）が画像の真ん中に来るよう余白を足してある（CSprite は真ん中を軸に縮めるので付け根が動かない）
	constexpr int WING_LEFT_LEFT_PIXELS     = 855;
	constexpr int WING_LEFT_TOP_PIXELS      = 253;
	constexpr int WING_LEFT_WIDTH_PIXELS    = 290;
	constexpr int WING_LEFT_HEIGHT_PIXELS   = 300;
	constexpr int WING_RIGHT_LEFT_PIXELS    = 820;
	constexpr int WING_RIGHT_TOP_PIXELS     = 318;
	constexpr int WING_RIGHT_WIDTH_PIXELS   = 650;
	constexpr int WING_RIGHT_HEIGHT_PIXELS  = 282;
	constexpr int EYES_CLOSED_LEFT_PIXELS   = 986;
	constexpr int EYES_CLOSED_TOP_PIXELS    = 318;
	constexpr int EYES_CLOSED_WIDTH_PIXELS  = 162;
	constexpr int EYES_CLOSED_HEIGHT_PIXELS = 128;

	// はばたき＝羽の横幅を 0.75〜1.0 倍で行き来（回すと頭に重なる・0.75 より縮めるとほっぺにかかる）
	constexpr float WING_FLAP_CYCLE_SECONDS   = 1.0f;
	constexpr float WING_FLAP_SCALE_CENTER    = 0.875f;
	constexpr float WING_FLAP_SCALE_AMPLITUDE = 0.125f;

	// 羽の光＝光った羽の濃さを 0〜1 で行き来（はばたきよりゆっくり）
	constexpr float WINGS_GLOW_CYCLE_SECONDS   = 3.0f;
	constexpr float WINGS_GLOW_ALPHA_CENTER    = 0.5f;
	constexpr float WINGS_GLOW_ALPHA_AMPLITUDE = 0.5f;

	// まばたき（間隔ごとに最後の一瞬だけ閉じる。人は約0.1〜0.15秒）
	constexpr float EYES_BLINK_INTERVAL_SECONDS = 4.0f;
	constexpr float EYES_CLOSED_SECONDS         = 0.15f;

	// 画面全体の光の粒
	constexpr FloatingLights::Settings AMBIENT_LIGHTS =
	{
		.m_count                       = 90,
		.m_spawnCenterX                = 640.0f,
		.m_spawnCenterY                = 470.0f,
		.m_spawnRadiusX                = 760.0f,
		.m_spawnRadiusY                = 280.0f,
		.m_minRiseSpeedPixelsPerSecond = 12.0f,
		.m_maxRiseSpeedPixelsPerSecond = 35.0f,
		.m_minSwayAmplitudePixels      = 8.0f,
		.m_maxSwayAmplitudePixels      = 30.0f,
		.m_minSwayCycleSeconds         = 3.0f,
		.m_maxSwayCycleSeconds         = 6.0f,
		.m_minSizePixels               = 6.0f,
		.m_maxSizePixels               = 20.0f,
		.m_minPeakAlpha                = 0.35f,
		.m_maxPeakAlpha                = 0.9f,
		.m_minLifeSeconds              = 5.0f,
		.m_maxLifeSeconds              = 10.0f,
	};

	// 羽のまわりの光（小さく・多く・すぐ消える。楕円は羽の光の切り抜き範囲から）
	constexpr FloatingLights::Settings WING_SPARKLES =
	{
		.m_count                       = 160,
		.m_spawnCenterX                = 888.0f,
		.m_spawnCenterY                = 321.0f,
		.m_spawnRadiusX                = 291.0f,
		.m_spawnRadiusY                = 153.0f,
		.m_minRiseSpeedPixelsPerSecond = 3.0f,
		.m_maxRiseSpeedPixelsPerSecond = 12.0f,
		.m_minSwayAmplitudePixels      = 2.0f,
		.m_maxSwayAmplitudePixels      = 6.0f,
		.m_minSwayCycleSeconds         = 1.5f,
		.m_maxSwayCycleSeconds         = 3.0f,
		.m_minSizePixels               = 2.0f,
		.m_maxSizePixels               = 6.0f,
		.m_minPeakAlpha                = 0.6f,
		.m_maxPeakAlpha                = 1.0f,
		.m_minLifeSeconds              = 0.6f,
		.m_maxLifeSeconds              = 1.8f,
	};

	// 最初の絵（Title_cat.png）の羽のまわり（猫が小さいので粒も小さく・少なく・狭く）
	constexpr FloatingLights::Settings SPLASH_WING_SPARKLES =
	{
		.m_count                       = 70,
		.m_spawnCenterX                = 1110.0f,
		.m_spawnCenterY                = 515.0f,
		.m_spawnRadiusX                = 70.0f,
		.m_spawnRadiusY                = 55.0f,
		.m_minRiseSpeedPixelsPerSecond = 2.0f,
		.m_maxRiseSpeedPixelsPerSecond = 8.0f,
		.m_minSwayAmplitudePixels      = 1.0f,
		.m_maxSwayAmplitudePixels      = 4.0f,
		.m_minSwayCycleSeconds         = 1.5f,
		.m_maxSwayCycleSeconds         = 3.0f,
		.m_minSizePixels               = 1.5f,
		.m_maxSizePixels               = 4.0f,
		.m_minPeakAlpha                = 0.6f,
		.m_maxPeakAlpha                = 1.0f,
		.m_minLifeSeconds              = 0.6f,
		.m_maxLifeSeconds              = 1.8f,
	};

	// 背景に描かれた枠を測って、画面の大きさに縮めた値
	constexpr float BUTTON_CENTER_X_PIXELS       = 352.0f;
	constexpr float FIRST_BUTTON_CENTER_Y_PIXELS = 413.0f;
	constexpr float BUTTON_SPACING_Y_PIXELS      = 67.5f;

	// 金色の部分が背景の暗い枠に重なる大きさ
	constexpr int CHOICE_WIDTH_PIXELS  = 360;
	constexpr int CHOICE_HEIGHT_PIXELS = 166;

	// 一番長い CONTROLS が枠に収まる大きさ（4枚とも同じ）
	constexpr int LABEL_WIDTH_PIXELS  = 234;
	constexpr int LABEL_HEIGHT_PIXELS = 78;

	// Press Any Key（画像と同じ 5:1。ロゴの下の湖の上に置く）
	constexpr int   PRESS_ANY_KEY_WIDTH_PIXELS    = 480;
	constexpr int   PRESS_ANY_KEY_HEIGHT_PIXELS   = 96;
	constexpr float PRESS_ANY_KEY_CENTER_Y_PIXELS = 630.0f;

	// 猫のアップの上の文字（画像の半分の大きさで、猫の足元に置く）
	constexpr int   INTRO_LOGO_WIDTH_PIXELS        = 700;
	constexpr int   INTRO_LOGO_HEIGHT_PIXELS       = 150;
	constexpr float INTRO_LOGO_CENTER_Y_PIXELS     = 540.0f;
	constexpr int   INTRO_SUBTITLE_WIDTH_PIXELS    = 700;
	constexpr int   INTRO_SUBTITLE_HEIGHT_PIXELS   = 100;
	constexpr float INTRO_SUBTITLE_CENTER_Y_PIXELS = 635.0f;

	// Press Any Key の点滅（濃さ 0.5〜1.0。光る枠より速く「押して」と呼びかける）
	constexpr float BLINK_CYCLE_SECONDS   = 1.5f;
	constexpr float BLINK_ALPHA_CENTER    = 0.75f;
	constexpr float BLINK_ALPHA_AMPLITUDE = 0.25f;

	// 光る枠が1回ふくらんで戻る時間（猫の浮遊と同じ）
	constexpr float GLOW_CYCLE_SECONDS = 2.0f;

	// 濃さ 0.77〜1.03（1.0 を超えたぶんは頭打ちで、濃い所で少し止まって見える）
	constexpr float GLOW_ALPHA_CENTER    = 0.9f;
	constexpr float GLOW_ALPHA_AMPLITUDE = 0.13f;

	// 大きさ 1.00〜1.04（小さいと暗い枠がはみ出し、大きいと隣にかぶる）
	constexpr float GLOW_SCALE_CENTER    = 1.02f;
	constexpr float GLOW_SCALE_AMPLITUDE = 0.02f;

	// キーを押してから：① 最初の絵が消える → ② 猫のアップだけ → ③ 猫のアップが消える

	// ① 場面が大きく変わるので③より長め
	constexpr float SPLASH_FADE_SECONDS = 0.6f;

	// ② この間に文字が出て消える
	constexpr float INTRO_HOLD_SECONDS = 2.6f;

	// ③ 見本は約0.2秒だが、目で追えないので長め
	constexpr float CROSSFADE_SECONDS = 0.4f;

	// 猫のアップは 1.12倍 → 等倍へ引いていく（1.0 より小さいと端にすき間ができる）
	constexpr float INTRO_ZOOM_START_SCALE = 1.12f;
	constexpr float INTRO_ZOOM_SECONDS     = SPLASH_FADE_SECONDS + INTRO_HOLD_SECONDS;

	// 文字が出る秒（「Shadow Fairy」→ 線と「黒の妖精の物語」→ ③の前に両方消える）
	constexpr float INTRO_LOGO_FADE_IN_START_SECONDS     = 0.9f;
	constexpr float INTRO_SUBTITLE_FADE_IN_START_SECONDS = 1.5f;
	constexpr float INTRO_TEXT_FADE_IN_SECONDS           = 0.6f;
	constexpr float INTRO_TEXT_FADE_OUT_START_SECONDS    = 2.7f;
	constexpr float INTRO_TEXT_FADE_OUT_SECONDS          = 0.4f;

	// 番号から縦の位置を出す（枠と文字の両方で使う）
	float ButtonCenterY(int button)
	{
		return FIRST_BUTTON_CENTER_Y_PIXELS + button * BUTTON_SPACING_Y_PIXELS;
	}

	// startSeconds から durationSeconds かけての進み具合（0〜1 に止める）
	float Progress(float elapsedSeconds, float startSeconds, float durationSeconds)
	{
		return std::clamp((elapsedSeconds - startSeconds) / durationSeconds, 0.0f, 1.0f);
	}

	// 濃さを 1 → 0 にする
	float FadeOutAlpha(float elapsedSeconds, float startSeconds, float durationSeconds)
	{
		return 1.0f - Progress(elapsedSeconds, startSeconds, durationSeconds);
	}

	// 濃さを 0 → 1 にする
	float FadeInAlpha(float elapsedSeconds, float startSeconds, float durationSeconds)
	{
		return Progress(elapsedSeconds, startSeconds, durationSeconds);
	}

	// 切り抜いた絵を背景と同じ縮め方で元の場所に重ねる（widthRatio は横幅の倍率、はばたき用）
	void DrawMenuPatch(CSprite& patch, int leftPixels, int topPixels, int widthPixels, int heightPixels, float widthRatio = 1.0f)
	{
		const float scaleX = SCREEN_WIDTH  / MENU_IMAGE_WIDTH_PIXELS;
		const float scaleY = SCREEN_HEIGHT / MENU_IMAGE_HEIGHT_PIXELS;

		const Vector3 scale(scaleX * widthRatio, scaleY, 1.0f);
		const Vector3 rotation(0.0f, 0.0f, 0.0f);
		const Vector3 center((leftPixels + widthPixels / 2.0f) * scaleX, (topPixels + heightPixels / 2.0f) * scaleY, 0.0f);
		patch.Draw(scale, rotation, center);
	}

	// 画像の濃さを変える（色を掛けるので RGB は 1 のまま）
	void SetSpriteAlpha(CSprite& sprite, float alpha)
	{
		MATERIAL material{};
		material.Diffuse = Color(1.0f, 1.0f, 1.0f, alpha);
		material.TextureEnable = TRUE;
		sprite.ModifyMtrl(material);
	}
}

TitleScene::TitleScene()
{
}

void TitleScene::Init()
{
	m_background    = std::make_unique<CSprite>(SCREEN_WIDTH,             SCREEN_HEIGHT,             BACKGROUND_PATH);
	m_wingLeft      = std::make_unique<CSprite>(WING_LEFT_WIDTH_PIXELS,   WING_LEFT_HEIGHT_PIXELS,   WING_LEFT_PATH);
	m_wingRight     = std::make_unique<CSprite>(WING_RIGHT_WIDTH_PIXELS,  WING_RIGHT_HEIGHT_PIXELS,  WING_RIGHT_PATH);
	m_wingLeftGlow  = std::make_unique<CSprite>(WING_LEFT_WIDTH_PIXELS,   WING_LEFT_HEIGHT_PIXELS,   WING_LEFT_GLOW_PATH);
	m_wingRightGlow = std::make_unique<CSprite>(WING_RIGHT_WIDTH_PIXELS,  WING_RIGHT_HEIGHT_PIXELS,  WING_RIGHT_GLOW_PATH);
	m_eyesClosed    = std::make_unique<CSprite>(EYES_CLOSED_WIDTH_PIXELS, EYES_CLOSED_HEIGHT_PIXELS, EYES_CLOSED_PATH);
	m_choiceFrame   = std::make_unique<CSprite>(CHOICE_WIDTH_PIXELS,      CHOICE_HEIGHT_PIXELS,      CHOICE_PATH);

	m_ambientLights.Init(AMBIENT_LIGHTS);
	m_wingSparkles.Init(WING_SPARKLES);

	// 画面全体の粒は、ボタンの画面と同じ設定を使い回す
	m_splashLights.Init(AMBIENT_LIGHTS);
	m_splashWingSparkles.Init(SPLASH_WING_SPARKLES);

	for (int button = 0; button < BUTTON_COUNT; ++button)
	{
		m_labels[button] = std::make_unique<CSprite>
			(
				LABEL_WIDTH_PIXELS,
				LABEL_HEIGHT_PIXELS,
				LABEL_PATHS.at(button)
			);
	}
	
	m_intro         = std::make_unique<CSprite>(SCREEN_WIDTH,                SCREEN_HEIGHT,                INTRO_PATH);
	m_introLogo     = std::make_unique<CSprite>(INTRO_LOGO_WIDTH_PIXELS,     INTRO_LOGO_HEIGHT_PIXELS,     INTRO_LOGO_PATH);
	m_introSubtitle = std::make_unique<CSprite>(INTRO_SUBTITLE_WIDTH_PIXELS, INTRO_SUBTITLE_HEIGHT_PIXELS, INTRO_SUBTITLE_PATH);
	m_splash        = std::make_unique<CSprite>(SCREEN_WIDTH,                SCREEN_HEIGHT,                SPLASH_PATH);
	m_pressAnyKey   = std::make_unique<CSprite>(PRESS_ANY_KEY_WIDTH_PIXELS,  PRESS_ANY_KEY_HEIGHT_PIXELS,  PRESS_ANY_KEY_PATH);

	// タイトルの曲
	AudioEngine::PlayBgm(L"title.wav");
}

void TitleScene::Update(uint64_t deltaTimeMicroseconds)
{
	const float deltaTimeSeconds = deltaTimeMicroseconds / MICROSECONDS_PER_SECOND;

	m_elapsedSeconds += deltaTimeSeconds;

	// 見えた瞬間にもう漂っているよう、前から動かしておく
	m_ambientLights.Update(deltaTimeSeconds);
	m_wingSparkles.Update(deltaTimeSeconds);

	// 最初の絵が消えたら動かさない
	if (m_introSeconds < SPLASH_FADE_SECONDS)
	{
		m_splashLights.Update(deltaTimeSeconds);
		m_splashWingSparkles.Update(deltaTimeSeconds);
	}

	if (!m_hasPressedAnyKey)
	{
		WaitForAnyKey();
		return;
	}

	m_introSeconds += deltaTimeSeconds;

	if (!IsIntroFinished())
	{
		return;
	}

	MoveSelection();
	Decide();
}

void TitleScene::Draw(uint64_t /*deltaTimeMicroseconds*/)
{
	// 2D座標（左上が (0,0)）
	Renderer::SetWorldViewProjection2D();

	const Vector3 scale(1.0f, 1.0f, 1.0f);
	const Vector3 rotation(0.0f, 0.0f, 0.0f);

	m_background->Draw(scale, rotation, Vector3(SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f, 0.0f));

	// 羽の切り抜きが目にかかるので、目は羽の後
	DrawWings();
	DrawEyesBlink();

	// 光の粒は猫より手前・ボタンより奥（文字が読みにくくならないように）
	m_lightsDrawTimer.Start();
	m_ambientLights.Draw();
	m_wingSparkles.Draw();
	m_lightsDrawTimer.Stop();

	// 枠は文字より先（後だと紫で文字が隠れる）
	DrawChoiceFrame();

	for (int button = 0; button < BUTTON_COUNT; ++button)
	{
		m_labels[button]->Draw(scale, rotation, Vector3(BUTTON_CENTER_X_PIXELS, ButtonCenterY(button), 0.0f));
	}

	// 下から ボタンの画面 → 猫のアップ → その上の文字 → 最初の絵（上が薄くなると下が見える）
	DrawIntro();
	DrawIntroText();
	DrawSplash();

	m_lightsDrawTimer.EndFrame();
}

void TitleScene::Dispose()
{
	// unique_ptr は CSprite だけ消すので、GPU の画像は Dispose で手放す
	m_background->Dispose();
	m_wingLeft->Dispose();
	m_wingRight->Dispose();
	m_wingLeftGlow->Dispose();
	m_wingRightGlow->Dispose();
	m_eyesClosed->Dispose();
	m_choiceFrame->Dispose();
	m_ambientLights.Dispose();
	m_wingSparkles.Dispose();
	m_splashLights.Dispose();
	m_splashWingSparkles.Dispose();

	for (auto& label : m_labels)
	{
		label->Dispose();
	}

	m_intro->Dispose();
	m_introLogo->Dispose();
	m_introSubtitle->Dispose();
	m_splash->Dispose();
	m_pressAnyKey->Dispose();
}

void TitleScene::WaitForAnyKey()
{
	if (IsAnyKeyTriggered())
	{
		m_hasPressedAnyKey = true;
	}
}

void TitleScene::MoveSelection()
{
	CInputManager& input = CInputManager::GetInstance();

	// 一番下で↓なら一番上へ（% BUTTON_COUNT）
	if (input.IsKeyTriggered(DIK_DOWN))
	{
		m_selectedButton = (m_selectedButton + 1) % BUTTON_COUNT;
	}

	// 先に BUTTON_COUNT を足してマイナスを防ぐ
	if (input.IsKeyTriggered(DIK_UP))
	{
		m_selectedButton = (m_selectedButton + BUTTON_COUNT - 1) % BUTTON_COUNT;
	}
}

void TitleScene::Decide()
{
	if (!IsDecideKeyTriggered())
	{
		return;
	}

	switch (m_selectedButton)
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
	const float flapRatio = WING_FLAP_SCALE_CENTER  + WING_FLAP_SCALE_AMPLITUDE  * std::sin((2.0f * PI / WING_FLAP_CYCLE_SECONDS)  * m_elapsedSeconds);
	const float glowAlpha = WINGS_GLOW_ALPHA_CENTER + WINGS_GLOW_ALPHA_AMPLITUDE * std::sin((2.0f * PI / WINGS_GLOW_CYCLE_SECONDS) * m_elapsedSeconds);

	DrawMenuPatch(*m_wingLeft,  WING_LEFT_LEFT_PIXELS,  WING_LEFT_TOP_PIXELS,  WING_LEFT_WIDTH_PIXELS,  WING_LEFT_HEIGHT_PIXELS,  flapRatio);
	DrawMenuPatch(*m_wingRight, WING_RIGHT_LEFT_PIXELS, WING_RIGHT_TOP_PIXELS, WING_RIGHT_WIDTH_PIXELS, WING_RIGHT_HEIGHT_PIXELS, flapRatio);

	// 光った羽を同じ縮め方で重ねる（濃さ 0 = ふつう、1 = 光った羽）
	SetSpriteAlpha(*m_wingLeftGlow,  glowAlpha);
	SetSpriteAlpha(*m_wingRightGlow, glowAlpha);
	DrawMenuPatch (*m_wingLeftGlow,  WING_LEFT_LEFT_PIXELS,  WING_LEFT_TOP_PIXELS,  WING_LEFT_WIDTH_PIXELS,  WING_LEFT_HEIGHT_PIXELS,  flapRatio);
	DrawMenuPatch (*m_wingRightGlow, WING_RIGHT_LEFT_PIXELS, WING_RIGHT_TOP_PIXELS, WING_RIGHT_WIDTH_PIXELS, WING_RIGHT_HEIGHT_PIXELS, flapRatio);
}

void TitleScene::DrawEyesBlink()
{
	// 区切りの中の何秒目か（最後の EYES_CLOSED_SECONDS だけ閉じる）
	const float elapsedInIntervalSeconds = std::fmod(m_elapsedSeconds, EYES_BLINK_INTERVAL_SECONDS);
	if (elapsedInIntervalSeconds < EYES_BLINK_INTERVAL_SECONDS - EYES_CLOSED_SECONDS)
	{
		return;
	}

	DrawMenuPatch
	(
		*m_eyesClosed,
		EYES_CLOSED_LEFT_PIXELS,
		EYES_CLOSED_TOP_PIXELS,
		EYES_CLOSED_WIDTH_PIXELS,
		EYES_CLOSED_HEIGHT_PIXELS
	);
}

void TitleScene::DrawChoiceFrame()
{
	// GLOW_CYCLE_SECONDS で sin が1周（濃さと大きさに同じ値＝1つの呼吸に見える）
	const float wave = std::sin((2.0f * PI / GLOW_CYCLE_SECONDS) * m_elapsedSeconds);

	const float glowAlpha = GLOW_ALPHA_CENTER + GLOW_ALPHA_AMPLITUDE * wave;
	const float glowScale = GLOW_SCALE_CENTER + GLOW_SCALE_AMPLITUDE * wave;

	SetSpriteAlpha(*m_choiceFrame, glowAlpha);

	const Vector3 scale(glowScale, glowScale, 1.0f);
	const Vector3 rotation(0.0f, 0.0f, 0.0f);
	m_choiceFrame->Draw(scale, rotation, Vector3(BUTTON_CENTER_X_PIXELS, ButtonCenterY(m_selectedButton), 0.0f));
}

void TitleScene::DrawIntro()
{
	// 消えきったら描かない
	if (IsIntroFinished())
	{
		return;
	}

	// ①②が終わったら消え始める（③）
	SetSpriteAlpha(*m_intro,FadeOutAlpha(m_introSeconds, SPLASH_FADE_SECONDS + INTRO_HOLD_SECONDS, CROSSFADE_SECONDS));

	// 残りの割合を2乗して、だんだんゆっくり止める（そのままだと最後にカクッと止まる）
	const float remaining = 1.0f - Progress(m_introSeconds, 0.0f, INTRO_ZOOM_SECONDS);
	const float zoom      = 1.0f + (INTRO_ZOOM_START_SCALE - 1.0f) * remaining * remaining;

	const Vector3 scale(zoom, zoom, 1.0f);
	const Vector3 rotation(0.0f, 0.0f, 0.0f);
	m_intro->Draw(scale, rotation, Vector3(SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f, 0.0f));
}

void TitleScene::DrawIntroText()
{
	// 猫のアップと一緒に描かなくなる
	if (IsIntroFinished())
	{
		return;
	}

	// 出てくる濃さ × 消えていく濃さ
	const float fadeOut       = FadeOutAlpha(m_introSeconds, INTRO_TEXT_FADE_OUT_START_SECONDS,    INTRO_TEXT_FADE_OUT_SECONDS);
	const float logoAlpha     = FadeInAlpha (m_introSeconds, INTRO_LOGO_FADE_IN_START_SECONDS,     INTRO_TEXT_FADE_IN_SECONDS) * fadeOut;
	const float subtitleAlpha = FadeInAlpha (m_introSeconds, INTRO_SUBTITLE_FADE_IN_START_SECONDS, INTRO_TEXT_FADE_IN_SECONDS) * fadeOut;

	SetSpriteAlpha(*m_introLogo, logoAlpha);
	SetSpriteAlpha(*m_introSubtitle, subtitleAlpha);

	const Vector3 scale(1.0f, 1.0f, 1.0f);
	const Vector3 rotation(0.0f, 0.0f, 0.0f);
	m_introLogo->Draw(scale, rotation, Vector3(SCREEN_WIDTH / 2.0f, INTRO_LOGO_CENTER_Y_PIXELS,     0.0f));
	m_introSubtitle->Draw(scale, rotation, Vector3(SCREEN_WIDTH / 2.0f, INTRO_SUBTITLE_CENTER_Y_PIXELS, 0.0f));
}

void TitleScene::DrawSplash()
{
	// キーを押すまで m_introSeconds は 0 なので、くっきりのまま
	const float alpha = FadeOutAlpha(m_introSeconds, 0.0f, SPLASH_FADE_SECONDS);

	// 消えきったら描かない
	if (alpha <= 0.0f)
	{
		return;
	}

	// 点滅（中心 + 振れ幅 × sin）
	const float blinkAlpha = BLINK_ALPHA_CENTER + BLINK_ALPHA_AMPLITUDE * std::sin((2.0f * PI / BLINK_CYCLE_SECONDS) * m_elapsedSeconds);

	SetSpriteAlpha(*m_splash, alpha);

	// 掛けると、点滅しながら絵と一緒に消える
	SetSpriteAlpha(*m_pressAnyKey, blinkAlpha * alpha);

	const Vector3 scale(1.0f, 1.0f, 1.0f);
	const Vector3 rotation(0.0f, 0.0f, 0.0f);
	m_splash->Draw(scale, rotation, Vector3(SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f, 0.0f));

	// 光の粒は絵の上・文字の下（絵の濃さを掛けて一緒に消す）
	m_lightsDrawTimer.Start();
	m_splashLights.Draw(alpha);
	m_splashWingSparkles.Draw(alpha);
	m_lightsDrawTimer.Stop();

	m_pressAnyKey->Draw(scale, rotation, Vector3(SCREEN_WIDTH / 2.0f, PRESS_ANY_KEY_CENTER_Y_PIXELS, 0.0f));
}

bool TitleScene::IsIntroFinished() const
{
	return m_hasPressedAnyKey && m_introSeconds >= SPLASH_FADE_SECONDS + INTRO_HOLD_SECONDS + CROSSFADE_SECONDS;
}
