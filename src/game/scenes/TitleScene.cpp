#include "TitleScene.h"
#include "main.h"                   // SCREEN_WIDTH / SCREEN_HEIGHT
#include "system/renderer.h"
#include "system/scenemanager.h"
#include "system/Inputmanager.h"    // DIK_UP などのキー定数を使うため
#include "game/common/Units.h"
#include <cmath>                    // sinf を使うため
#include <algorithm>                // std::clamp を使うため
#include <string>                   // ボタンの画像の場所を std::string で持つため
#include <vector>                   // ボタンの画像の場所を並べて持つため

namespace
{
	// 羽のない版（アストラに menu.png と同じ構図で作ってもらった menu4.png）。羽は別の画像にして上に重ねる
	constexpr const char* BACKGROUND_PATH = "assets/texture/Title/menu4.png";
	constexpr const char* CHOICE_PATH     = "assets/texture/Title/choice.png";

	// 羽。menu.png と menu4.png（羽のない版）の違いから羽の形を出して、左右に分けて切り抜いた。
	// 光った羽は、menu3.png（羽が光った版）から同じ形で切り抜いた
	constexpr const char* WING_LEFT_PATH       = "assets/texture/Title/wing_left.png";
	constexpr const char* WING_RIGHT_PATH      = "assets/texture/Title/wing_right.png";
	constexpr const char* WING_LEFT_GLOW_PATH  = "assets/texture/Title/wing_left_glow.png";
	constexpr const char* WING_RIGHT_GLOW_PATH = "assets/texture/Title/wing_right_glow.png";

	// menu2.png（目を閉じた版）から、目のまわりで menu4.png と違うところだけを切り抜いて、ふちをぼかした透明な画像
	constexpr const char* EYES_CLOSED_PATH = "assets/texture/Title/menu_eyes_closed.png";

	// 見本の動画の 0.9 秒のコマを切り出した仮の画像。あとでアストラで作った絵に同じ名前で差し替える。
	// 3.1 秒のコマは、消えかけの文字がうっすら残っていたので使わない
	constexpr const char* INTRO_PATH      = "assets/texture/Title/intro.png";

	// 猫のアップの上に出す文字。Noto Serif JP で作った仮の画像（透明）。これもあとで差し替えてよい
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

	// 背景画像(menu.png)の大きさ。切り抜いた絵の場所は、この画像の中のピクセルで書いておき、描くときに画面の大きさへ縮める
	constexpr float MENU_IMAGE_WIDTH_PX  = 1672.0f;
	constexpr float MENU_IMAGE_HEIGHT_PX = 941.0f;

	// 切り抜いた範囲（背景画像の中の 左上x・左上y・幅・高さ）。画面いっぱいの画像にしないのは、
	// 透明な部分までメモリを使うのがもったいないから（画面いっぱいだと1枚約6.3MB、左の羽は約0.35MB、右の羽は約0.73MB、目は約0.08MB）
	//
	// 羽は、付け根（左は x=1000、右は x=1145）が画像のちょうど真ん中に来るように、反対側に透明な余白を足してある。
	// CSprite は画像の真ん中を軸に縮めるので、こうしておけば付け根が動かない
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

	// はばたき。羽の横幅を 0.75〜1.0 倍で行き来させる（中心 ± 振れ幅）。
	// 正面から見た羽は、前後にはばたくと横幅が狭くなったり広くなったりして見える。
	// 回転させないのは、羽が猫の頭や体の上に重なってしまうから。0.75 より縮めると、羽が猫のほっぺにかかる
	constexpr float WING_FLAP_CYCLE_SEC       = 1.0f;
	constexpr float WING_FLAP_SCALE_CENTER    = 0.875f;
	constexpr float WING_FLAP_SCALE_AMPLITUDE = 0.125f;

	// 羽の光。光った羽の濃さを 0〜1 で行き来させる（中心 ± 振れ幅）。はばたきよりゆっくりにして、落ち着いた光にした
	constexpr float WINGS_GLOW_CYCLE_SEC       = 3.0f;
	constexpr float WINGS_GLOW_ALPHA_CENTER    = 0.5f;
	constexpr float WINGS_GLOW_ALPHA_AMPLITUDE = 0.5f;

	// まばたき。この間隔ごとに、最後の一瞬だけ目を閉じる。人のまばたきは約0.1〜0.15秒
	constexpr float EYES_BLINK_INTERVAL_SEC = 4.0f;
	constexpr float EYES_CLOSED_SEC         = 0.15f;

	// 画面全体にゆっくり漂う光の粒。森と水辺のあたりで生まれて、昇りながら揺れる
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

	// 羽のまわりで細かくまたたく光。見本の動画に合わせて、小さく・多く・すぐ消える。
	// 生まれる楕円は、羽の光の切り抜き範囲(背景画像の 792〜1540, 210〜760)を画面の大きさに直して決めた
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

	// 一番最初の絵（Title_cat.png）の猫の羽のまわり。絵の中の猫は小さいので、粒も小さく・少なく・狭い範囲にした。
	// 生まれる楕円は、画面の大きさに縮めた絵で羽の位置(1065〜1160, 465〜565)を測って決めた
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

	// Press Any Key の文字。画像(1200x240)と同じ 5:1 のまま縮めた。
	// 置く高さは、ロゴの下の湖の上。元の 3:2 の絵で置かれていた場所に合わせた
	constexpr int   PRESS_ANY_KEY_WIDTH_PX    = 480;
	constexpr int   PRESS_ANY_KEY_HEIGHT_PX   = 96;
	constexpr float PRESS_ANY_KEY_CENTER_Y_PX = 630.0f;

	// 猫のアップの上の文字。画像(1400x300 と 1400x200)を半分に縮めて、見本の動画と同じく猫の足元あたりに置く
	constexpr int   INTRO_LOGO_WIDTH_PX        = 700;
	constexpr int   INTRO_LOGO_HEIGHT_PX       = 150;
	constexpr float INTRO_LOGO_CENTER_Y_PX     = 540.0f;
	constexpr int   INTRO_SUBTITLE_WIDTH_PX    = 700;
	constexpr int   INTRO_SUBTITLE_HEIGHT_PX   = 100;
	constexpr float INTRO_SUBTITLE_CENTER_Y_PX = 635.0f;

	// Press Any Key の点滅。濃さは 0.5〜1.0 を行き来する（中心 ± 振れ幅）。
	// 光る枠より少し速くして、「押して」と呼びかけている感じにした
	constexpr float BLINK_CYCLE_SEC       = 1.5f;
	constexpr float BLINK_ALPHA_CENTER    = 0.75f;
	constexpr float BLINK_ALPHA_AMPLITUDE = 0.25f;

	// 光る枠が1回ふくらんで戻るまでの時間。猫の浮遊と同じ速さ
	constexpr float GLOW_CYCLE_SEC = 2.0f;

	// 濃さは 0.77〜1.03 を行き来する（中心 ± 振れ幅）。
	// 1.0 を超えたぶんは頭打ちになり、濃いところで少し止まって見える。見た目で決めた
	constexpr float GLOW_ALPHA_CENTER    = 0.9f;
	constexpr float GLOW_ALPHA_AMPLITUDE = 0.13f;

	// 大きさは 1.00〜1.04 を行き来する。
	// 1.0 より小さいと下の暗い枠がはみ出し、1.04 より大きいと隣の枠にかぶる
	constexpr float GLOW_SCALE_CENTER    = 1.02f;
	constexpr float GLOW_SCALE_AMPLITUDE = 0.02f;

	// ---キーが押されてからの流れ。① 最初の絵が消える → ② 猫のアップだけ → ③ 猫のアップが消える---

	// ① 最初の絵が薄くなって、下の猫のアップが見えてくるまでの時間。場面が大きく変わるので③より長め
	constexpr float SPLASH_FADE_SEC = 0.6f;

	// ② 猫のアップだけを見せる時間。見本の動画と同じく、この間に文字が出て消える
	constexpr float INTRO_HOLD_SEC = 2.6f;

	// ③ 猫のアップが薄くなって消えきるまでの時間。見本の動画は約0.2秒だが、それだと目で追えないので長めにした
	constexpr float CROSSFADE_SEC = 0.4f;

	// 猫のアップは、少し寄った所(1.12倍)から、見えている間(①+②)かけて等倍まで引いていく。
	// 1.0 より小さくすると画面の端に黒いすき間ができるので、1.0 で止める
	constexpr float INTRO_ZOOM_START_SCALE = 1.12f;
	constexpr float INTRO_ZOOM_SEC         = SPLASH_FADE_SEC + INTRO_HOLD_SEC;

	// 文字が出るタイミング（キーを押してからの秒）。見本の動画に合わせて、
	// 「Shadow Fairy」→ 少し遅れて線と「黒の妖精の物語」→ ③の前に両方消える
	constexpr float INTRO_LOGO_FADE_IN_START_SEC     = 0.9f;
	constexpr float INTRO_SUBTITLE_FADE_IN_START_SEC = 1.5f;
	constexpr float INTRO_TEXT_FADE_IN_SEC           = 0.6f;
	constexpr float INTRO_TEXT_FADE_OUT_START_SEC    = 2.7f;
	constexpr float INTRO_TEXT_FADE_OUT_SEC          = 0.4f;

	// 番号から縦の位置を出す。枠と文字の両方で使うので1か所にまとめた
	float ButtonCenterY(int button)
	{
		return FIRST_BUTTON_CENTER_Y_PX + button * BUTTON_SPACING_Y_PX;
	}

	// startSec から durationSec かけて進む「進み具合」。始まった瞬間が 0、終わった瞬間が 1。
	// 始まる前はマイナス、終わった後は 1 を超えるので、0〜1 の中に止める
	float Progress(float seconds, float startSec, float durationSec)
	{
		return std::clamp((seconds - startSec) / durationSec, 0.0f, 1.0f);
	}

	// startSec から durationSec かけて、濃さを 1(くっきり) → 0(見えない) にする
	float FadeOutAlpha(float seconds, float startSec, float durationSec)
	{
		return 1.0f - Progress(seconds, startSec, durationSec);
	}

	// startSec から durationSec かけて、濃さを 0(見えない) → 1(くっきり) にする
	float FadeInAlpha(float seconds, float startSec, float durationSec)
	{
		return Progress(seconds, startSec, durationSec);
	}

	// 背景画像から切り抜いた絵を、背景と同じ縮め方で、元の場所にぴったり重ねる。
	// 画像は切り抜いたときのピクセルの大きさで作ってあるので、縮めるのは拡大率で行う。
	// widthRatio は、画像の真ん中を軸にした横幅の倍率（羽のはばたきに使う）
	void DrawMenuPatch(CSprite& patch, int leftPx, int topPx, int widthPx, int heightPx, float widthRatio = 1.0f)
	{
		const float scaleX = SCREEN_WIDTH  / MENU_IMAGE_WIDTH_PX;
		const float scaleY = SCREEN_HEIGHT / MENU_IMAGE_HEIGHT_PX;

		const Vector3 scale(scaleX * widthRatio, scaleY, 1.0f);
		const Vector3 rotation(0.0f, 0.0f, 0.0f);
		const Vector3 center((leftPx + widthPx / 2.0f) * scaleX, (topPx + heightPx / 2.0f) * scaleY, 0.0f);
		patch.Draw(scale, rotation, center);
	}

	// 画像の濃さを変える。シェーダーが画像の色にこの色を掛けるので、RGB は 1 のままにして色を変えない
	void SetSpriteAlpha(CSprite& sprite, float alpha)
	{
		MATERIAL material{};
		material.Diffuse       = Color(1.0f, 1.0f, 1.0f, alpha);
		material.TextureEnable = TRUE;
		sprite.ModifyMtrl(material);
	}

	// 「Press Any Key」なので、キーボードのどのキーでもいい。全部のキーを見る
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
	background  = std::make_unique<CSprite>(SCREEN_WIDTH, SCREEN_HEIGHT, BACKGROUND_PATH);
	wingLeft      = std::make_unique<CSprite>(WING_LEFT_WIDTH_PX, WING_LEFT_HEIGHT_PX, WING_LEFT_PATH);
	wingRight     = std::make_unique<CSprite>(WING_RIGHT_WIDTH_PX, WING_RIGHT_HEIGHT_PX, WING_RIGHT_PATH);
	wingLeftGlow  = std::make_unique<CSprite>(WING_LEFT_WIDTH_PX, WING_LEFT_HEIGHT_PX, WING_LEFT_GLOW_PATH);
	wingRightGlow = std::make_unique<CSprite>(WING_RIGHT_WIDTH_PX, WING_RIGHT_HEIGHT_PX, WING_RIGHT_GLOW_PATH);
	eyesClosed  = std::make_unique<CSprite>(EYES_CLOSED_WIDTH_PX, EYES_CLOSED_HEIGHT_PX, EYES_CLOSED_PATH);
	choiceFrame = std::make_unique<CSprite>(CHOICE_WIDTH_PX, CHOICE_HEIGHT_PX, CHOICE_PATH);

	ambientLights.Init(AMBIENT_LIGHTS);
	wingSparkles.Init(WING_SPARKLES);

	// 画面全体に漂う粒は、ボタンの画面と同じ出し方でよいので、同じ設定を使い回す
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
}

void TitleScene::update(uint64_t deltatime)
{
	const float deltaSeconds = deltatime / MICROSECONDS_PER_SEC;

	elapsedSeconds += deltaSeconds;

	// 光の粒は、ボタンの画面が見える前から動かしておく。見えた瞬間にもう漂っているように
	ambientLights.Update(deltaSeconds);
	wingSparkles.Update(deltaSeconds);

	// 最初の絵が消えきった後は見えないので、動かさない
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
	// 2D用の座標にする。左上が(0,0)、右下が(画面の幅, 画面の高さ)
	Renderer::SetWorldViewProjection2D();

	const Vector3 scale(1.0f, 1.0f, 1.0f);
	const Vector3 rotation(0.0f, 0.0f, 0.0f);

	background->Draw(scale, rotation, Vector3(SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f, 0.0f));

	// 羽の切り抜きは目のまわりにもかかっているので、目は羽の後に描く
	DrawWings();
	DrawEyesBlink();

	// 光の粒は猫より手前、ボタンより奥。ボタンの文字が光で読みにくくならないように
	lightsDrawTimer.Start();
	ambientLights.Draw();
	wingSparkles.Draw();
	lightsDrawTimer.Stop();

	// 光る枠は文字より先に描く。後に描くと、枠の中の紫で文字が隠れる
	DrawChoiceFrame();

	for (int button = 0; button < BUTTON_COUNT; ++button)
	{
		labels[button]->Draw(scale, rotation, Vector3(BUTTON_CENTER_X_PX, ButtonCenterY(button), 0.0f));
	}

	// 後に描いたものほど上に重なる。上の絵が薄くなるにつれて、下の絵が見えてくる
	// 下から ボタンの画面 → 猫のアップ → 猫のアップの上の文字 → 最初の絵
	DrawIntro();
	DrawIntroText();
	DrawSplash();

	lightsDrawTimer.EndFrame();
}

void TitleScene::dispose()
{
	// unique_ptr が消すのは CSprite そのものだけ。中の GPU の画像は Dispose で明示的に手放す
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

	// 一番下で↓を押したら一番上に戻る。% BUTTON_COUNT で、一番下の次が 0（一番上）になる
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

void TitleScene::DrawWings()
{
	// どちらも光る枠と同じ「中心 + 振れ幅 × sin」
	const float flapRatio = WING_FLAP_SCALE_CENTER + WING_FLAP_SCALE_AMPLITUDE * sinf((2.0f * PI / WING_FLAP_CYCLE_SEC) * elapsedSeconds);
	const float glowAlpha = WINGS_GLOW_ALPHA_CENTER + WINGS_GLOW_ALPHA_AMPLITUDE * sinf((2.0f * PI / WINGS_GLOW_CYCLE_SEC) * elapsedSeconds);

	DrawMenuPatch(*wingLeft,  WING_LEFT_LEFT_PX,  WING_LEFT_TOP_PX,  WING_LEFT_WIDTH_PX,  WING_LEFT_HEIGHT_PX,  flapRatio);
	DrawMenuPatch(*wingRight, WING_RIGHT_LEFT_PX, WING_RIGHT_TOP_PX, WING_RIGHT_WIDTH_PX, WING_RIGHT_HEIGHT_PX, flapRatio);

	// 光った羽は、ふつうの羽と同じ大きさ・同じ縮め方で上に重ねる。濃さ 0 ならふつうの羽のまま、1 なら光った羽
	SetSpriteAlpha(*wingLeftGlow,  glowAlpha);
	SetSpriteAlpha(*wingRightGlow, glowAlpha);
	DrawMenuPatch(*wingLeftGlow,  WING_LEFT_LEFT_PX,  WING_LEFT_TOP_PX,  WING_LEFT_WIDTH_PX,  WING_LEFT_HEIGHT_PX,  flapRatio);
	DrawMenuPatch(*wingRightGlow, WING_RIGHT_LEFT_PX, WING_RIGHT_TOP_PX, WING_RIGHT_WIDTH_PX, WING_RIGHT_HEIGHT_PX, flapRatio);
}

void TitleScene::DrawEyesBlink()
{
	// EYES_BLINK_INTERVAL_SEC ごとに区切ったとき、その区切りの中の何秒目か。最後の EYES_CLOSED_SEC だけ目を閉じる
	const float secondsInInterval = fmodf(elapsedSeconds, EYES_BLINK_INTERVAL_SEC);
	if (secondsInInterval < EYES_BLINK_INTERVAL_SEC - EYES_CLOSED_SEC)
	{
		return;
	}

	DrawMenuPatch(*eyesClosed, EYES_CLOSED_LEFT_PX, EYES_CLOSED_TOP_PX, EYES_CLOSED_WIDTH_PX, EYES_CLOSED_HEIGHT_PX);
}

void TitleScene::DrawChoiceFrame()
{
	// GLOW_CYCLE_SEC で sin が1周(2π)するように角度を作る。猫の Hover と同じ式
	// 濃さと大きさに同じ値を使うので、ふくらむときに一緒に濃くなり、1つの呼吸に見える
	const float wave = sinf((2.0f * PI / GLOW_CYCLE_SEC) * elapsedSeconds);

	const float glowAlpha = GLOW_ALPHA_CENTER + GLOW_ALPHA_AMPLITUDE * wave;
	const float glowScale = GLOW_SCALE_CENTER + GLOW_SCALE_AMPLITUDE * wave;

	SetSpriteAlpha(*choiceFrame, glowAlpha);

	const Vector3 scale(glowScale, glowScale, 1.0f);
	const Vector3 rotation(0.0f, 0.0f, 0.0f);
	choiceFrame->Draw(scale, rotation, Vector3(BUTTON_CENTER_X_PX, ButtonCenterY(selectedButton), 0.0f));
}

void TitleScene::DrawIntro()
{
	// 消えきった後は描いても見えないので、描かない
	if (IsIntroFinished())
	{
		return;
	}

	// 最初の絵が消えて(①)、猫のアップだけの時間(②)が終わったら、消え始める(③)
	SetSpriteAlpha(*intro, FadeOutAlpha(introSeconds, SPLASH_FADE_SEC + INTRO_HOLD_SEC, CROSSFADE_SEC));

	// 寄った所から引いていく。最初は速く、だんだんゆっくり止まるように、残りの割合を2乗して縮める
	// （そのまま割合を使うと、同じ速さで動いて最後にカクッと止まる）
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

	// 出てくる濃さ × 消えていく濃さ。どちらかが 0 なら見えない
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
	// キーが押されるまでは introSeconds が 0 のままなので、くっきり(1)のまま。押されたら消え始める(①)
	const float alpha = FadeOutAlpha(introSeconds, 0.0f, SPLASH_FADE_SEC);

	// 消えきった後は描いても見えないので、描かない
	if (alpha <= 0.0f)
	{
		return;
	}

	// Press Any Key は点滅させる。光る枠と同じ「中心 + 振れ幅 × sin」
	const float blinkAlpha = BLINK_ALPHA_CENTER + BLINK_ALPHA_AMPLITUDE * sinf((2.0f * PI / BLINK_CYCLE_SEC) * elapsedSeconds);

	SetSpriteAlpha(*splash, alpha);

	// 掛け算にすると、点滅しながら、最初の絵と一緒に消えていく
	SetSpriteAlpha(*pressAnyKey, blinkAlpha * alpha);

	const Vector3 scale(1.0f, 1.0f, 1.0f);
	const Vector3 rotation(0.0f, 0.0f, 0.0f);
	splash->Draw(scale, rotation, Vector3(SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f, 0.0f));

	// 光の粒は絵の上、Press Any Key の下。最初の絵の濃さを掛けて、絵と一緒に消えるようにする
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
