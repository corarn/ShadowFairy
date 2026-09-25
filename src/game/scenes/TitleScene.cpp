#include "TitleScene.h"
#include "main.h"                   // SCREEN_WIDTH / SCREEN_HEIGHT
#include "system/renderer.h"
#include "system/scenemanager.h"
#include "system/Inputmanager.h"    // DIK_UP などのキー定数を使うため
#include "game/common/Units.h"
#include <cmath>                    // sinf を使うため
#include <algorithm>                // std::clamp を使うため

namespace
{
	constexpr const char* BACKGROUND_PATH = "assets/texture/Title/menu.png";
	constexpr const char* CHOICE_PATH     = "assets/texture/Title/choice.png";

	// 見本の動画の 0.9 秒のコマを切り出した仮の画像。あとでアストラで作った絵に同じ名前で差し替える。
	// 3.1 秒のコマは、消えかけの文字がうっすら残っていたので使わない
	constexpr const char* INTRO_PATH      = "assets/texture/Title/intro.png";

	// 猫のアップの上に出す文字。Noto Serif JP で作った仮の画像（透明）。これもあとで差し替えてよい
	constexpr const char* INTRO_LOGO_PATH     = "assets/texture/Title/intro_logo.png";
	constexpr const char* INTRO_SUBTITLE_PATH = "assets/texture/Title/intro_subtitle.png";

	constexpr const char* SPLASH_PATH        = "assets/texture/Title/Title_cat.png";
	constexpr const char* PRESS_ANY_KEY_PATH = "assets/texture/Title/Press_Any_Key.png";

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

	// 画像の濃さを変える。シェーダーが画像の色にこの色を掛けるので、RGB は 1 のままにして色を変えない
	void SetSpriteAlpha(CSprite& sprite, float alpha)
	{
		MATERIAL material{};
		material.Diffuse       = Color(1.0f, 1.0f, 1.0f, alpha);
		material.TextureEnable = TRUE;
		sprite.ModifyMtrl(material);
	}

	// 「Press Any Key」なので、キーボードのどのキーでもいい。256個を全部見る
	bool IsAnyKeyTriggered()
	{
		CInputManager& input = CInputManager::GetInstance();

		for (int key = 0; key < 256; ++key)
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
	choiceFrame = std::make_unique<CSprite>(CHOICE_WIDTH_PX, CHOICE_HEIGHT_PX, CHOICE_PATH);

	for (int button = 0; button < BUTTON_COUNT; ++button)
	{
		labels[button] = std::make_unique<CSprite>(LABEL_WIDTH_PX, LABEL_HEIGHT_PX, LABEL_PATHS[button]);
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
	// 2D用の座標にする。左上が(0,0)、右下が(1280,720)
	Renderer::SetWorldViewProjection2D();

	const Vector3 scale(1.0f, 1.0f, 1.0f);
	const Vector3 rotation(0.0f, 0.0f, 0.0f);

	background->Draw(scale, rotation, Vector3(SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f, 0.0f));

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

void TitleScene::DrawChoiceFrame()
{
	// 2秒で sin が1周(2π)するように角度を作る。猫の Hover と同じ式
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
	pressAnyKey->Draw(scale, rotation, Vector3(SCREEN_WIDTH / 2.0f, PRESS_ANY_KEY_CENTER_Y_PX, 0.0f));
}

bool TitleScene::IsIntroFinished() const
{
	return hasPressedAnyKey && introSeconds >= SPLASH_FADE_SEC + INTRO_HOLD_SEC + CROSSFADE_SEC;
}
