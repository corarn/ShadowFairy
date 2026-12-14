//----------------------------------------------------------------------------
//! @file  TitleScene.cpp
//! @brief タイトルの画面 TitleScene の実装
//----------------------------------------------------------------------------
#include "TitleScene.h"
#include <cmath>
#include <algorithm>
#include <string>
#include <vector>
#include "main.h"
#include "system/renderer.h"
#include "system/scenemanager.h"
#include "game/common/Units.h"
#include "game/common/InputLayer.h"
#include "system/AudioEngine.h"

namespace
{
	//============================================================================
	//! @name 画像のパス
	//============================================================================
	//!@{

	//! 羽のない背景（menu.png と同じ構図の menu4.png）。羽は別の画像で重ねる
	constexpr const char* BACKGROUND_PATH = "assets/texture/Title/menu4.png";
	constexpr const char* CHOICE_PATH     = "assets/texture/Title/choice.png";    //!< 選んでいるボタンに重ねる、光る枠

	//! 左の羽。menu.png と menu4.png の差から切り抜いた
	constexpr const char* WING_LEFT_PATH       = "assets/texture/Title/wing_left.png";
	constexpr const char* WING_RIGHT_PATH      = "assets/texture/Title/wing_right.png";         //!< 右の羽。左の羽と同じ切り抜き方
	constexpr const char* WING_LEFT_GLOW_PATH  = "assets/texture/Title/wing_left_glow.png";     //!< 光った左の羽。menu3.png から同じ形で切り抜いた
	constexpr const char* WING_RIGHT_GLOW_PATH = "assets/texture/Title/wing_right_glow.png";    //!< 光った右の羽。menu3.png から同じ形で切り抜いた

	//! 目を閉じた絵。menu2.png の目のまわりだけを切り抜き、ふちをぼかした
	constexpr const char* EYES_CLOSED_PATH = "assets/texture/Title/menu_eyes_closed.png";

	//! 猫のアップ。今は仮の画像（見本の動画で 0.9 秒目のコマ）で、後で同じ名前の画像に差し替える
	constexpr const char* INTRO_PATH = "assets/texture/Title/intro.png";

	constexpr const char* INTRO_LOGO_PATH     = "assets/texture/Title/intro_logo.png";        //!< 猫のアップに重ねる「Shadow Fairy」
	constexpr const char* INTRO_SUBTITLE_PATH = "assets/texture/Title/intro_subtitle.png";    //!< 猫のアップに重ねる、線と「黒の妖精の物語」

	constexpr const char* SPLASH_PATH        = "assets/texture/Title/Title_cat.png";        //!< 最初の絵。キーを押すまで出す
	constexpr const char* PRESS_ANY_KEY_PATH = "assets/texture/Title/Press_Any_Key.png";    //!< 最初の絵の上で点滅させる文字

	//!@}
	//============================================================================
	//! @name ボタン
	//============================================================================
	//!@{

	//! 一番上のボタンの番号。LABEL_PATHS の並びと必ず一致させる
	constexpr int START_BUTTON    = 0;
	constexpr int SETTINGS_BUTTON = 1;    //!< 行き先の画面がまだないため、押しても何もしない
	constexpr int CONTROLS_BUTTON = 2;    //!< 行き先の画面がまだないため、押しても何もしない
	constexpr int EXIT_BUTTON     = 3;    //!< 一番下のボタンの番号

	//! ボタンの文字の画像。上のボタンから順に並べる
	const std::vector<std::string> LABEL_PATHS =
	{
		"assets/texture/Title/START.png",
		"assets/texture/Title/SETTINGS.png",
		"assets/texture/Title/CONTROLS.png",
		"assets/texture/Title/EXIT.png",
	};

	//!@}
	//============================================================================
	//! @name 背景から切り抜いた絵の場所
	//============================================================================
	//!@{

	//! 背景の画像の幅。切り抜いた絵の場所は、この画像のピクセルで書く
	//! 描くときに、画面の大きさに縮める
	constexpr float MENU_IMAGE_WIDTH_PIXELS  = 1672.0f;
	constexpr float MENU_IMAGE_HEIGHT_PIXELS = 941.0f;    //!< 背景の画像の高さ

	//! 左の羽を切り抜いた範囲で、左上の x。範囲は、左上の x と y、幅、高さで書く
	//! 透明な所のメモリを使わないよう、画面いっぱいにしない
	//! 画面いっぱいでは 6.3MB。切り抜くと、羽は 0.35MB と 0.73MB、目は 0.08MB
	//! 羽の画像には、付け根（左は x=1000、右は x=1145）が画像の真ん中に来るよう、余白を足してある
	//! CSprite は真ん中を軸に縮めるため、羽ばたいても付け根が動かない
	constexpr int WING_LEFT_LEFT_PIXELS     = 855;
	constexpr int WING_LEFT_TOP_PIXELS      = 253;    //!< 左の羽で、左上の y
	constexpr int WING_LEFT_WIDTH_PIXELS    = 290;    //!< 左の羽の幅。付け根 x=1000 が真ん中に来る
	constexpr int WING_LEFT_HEIGHT_PIXELS   = 300;    //!< 左の羽の高さ
	constexpr int WING_RIGHT_LEFT_PIXELS    = 820;    //!< 右の羽で、左上の x
	constexpr int WING_RIGHT_TOP_PIXELS     = 318;    //!< 右の羽で、左上の y
	constexpr int WING_RIGHT_WIDTH_PIXELS   = 650;    //!< 右の羽の幅。付け根 x=1145 が真ん中に来る
	constexpr int WING_RIGHT_HEIGHT_PIXELS  = 282;    //!< 右の羽の高さ
	constexpr int EYES_CLOSED_LEFT_PIXELS   = 986;    //!< 閉じた目で、左上の x
	constexpr int EYES_CLOSED_TOP_PIXELS    = 318;    //!< 閉じた目で、左上の y
	constexpr int EYES_CLOSED_WIDTH_PIXELS  = 162;    //!< 閉じた目の幅
	constexpr int EYES_CLOSED_HEIGHT_PIXELS = 128;    //!< 閉じた目の高さ

	//!@}
	//============================================================================
	//! @name 羽ばたき・羽の光・まばたき
	//============================================================================
	//!@{

	//! 羽が1回閉じて開く時間（秒）。羽ばたきでは、羽の横幅を 0.75〜1.0 倍の間で行き来させる
	//! 羽を回すと頭に重なり、0.75 倍より縮めるとほっぺにかかるため、横幅だけを変える
	constexpr float WING_FLAP_CYCLE_SECONDS   = 1.0f;
	constexpr float WING_FLAP_SCALE_CENTER    = 0.875f;    //!< 0.75 と 1.0 の真ん中
	constexpr float WING_FLAP_SCALE_AMPLITUDE = 0.125f;    //!< 真ん中から 0.75 と 1.0 までの幅

	//! 光った羽が1回光って消える時間（秒）。羽ばたきより、ゆっくりにする
	constexpr float WINGS_GLOW_CYCLE_SECONDS   = 3.0f;
	constexpr float WINGS_GLOW_ALPHA_CENTER    = 0.5f;    //!< 光った羽の濃さを、0〜1 の間で行き来させる
	constexpr float WINGS_GLOW_ALPHA_AMPLITUDE = 0.5f;    //!< 真ん中から 0 と 1 までの幅

	//! まばたきの間隔（秒）。間隔ごとに、最後の一瞬だけ目を閉じる
	constexpr float EYES_BLINK_INTERVAL_SECONDS = 4.0f;
	constexpr float EYES_CLOSED_SECONDS         = 0.15f;    //!< 目を閉じている時間（秒）。人のまばたきは約 0.1〜0.15 秒

	//!@}
	//============================================================================
	//! @name 光の粒
	//============================================================================
	//!@{

	//! ボタンの画面全体の光の粒
	constexpr FloatingLights::Settings AMBIENT_LIGHTS =
	{
		.m_count                       = 90,
		.m_spawnCenterX                = 640.0f,    // 画面の横の真ん中（幅 1280 の半分）
		.m_spawnCenterY                = 470.0f,    // 画面の縦の真ん中（360）より下
		.m_spawnRadiusX                = 760.0f,    // 幅の半分（640）より広くし、左右の端まで出す
		.m_spawnRadiusY                = 280.0f,    // 縦は 190〜750 ピクセルの間に出す
		.m_minRiseSpeedPixelsPerSecond = 12.0f,     // 寿命のあいだに 60〜350 ピクセル上る
		.m_maxRiseSpeedPixelsPerSecond = 35.0f,
		.m_minSwayAmplitudePixels      = 8.0f,    // 揺れの幅（ピクセル）
		.m_maxSwayAmplitudePixels      = 30.0f,
		.m_minSwayCycleSeconds         = 3.0f,    // 寿命のあいだに、約1〜3往復する
		.m_maxSwayCycleSeconds         = 6.0f,
		.m_minSizePixels               = 6.0f,    // 四角形の1辺（ピクセル）
		.m_maxSizePixels               = 20.0f,
		.m_minPeakAlpha                = 0.35f,    // 寿命の真ん中での濃さ
		.m_maxPeakAlpha                = 0.9f,
		.m_minLifeSeconds              = 5.0f,    // 現れてから消えるまで（秒）
		.m_maxLifeSeconds              = 10.0f,
	};

	//! 羽のまわりの光の粒。小さく、多く、すぐ消える。楕円は、光った羽を切り抜いた範囲に合わせた
	constexpr FloatingLights::Settings WING_SPARKLES =
	{
		.m_count                       = 160,       // 画面全体の光の粒（90 個）より多い
		.m_spawnCenterX                = 888.0f,    // 光った羽の真ん中あたり（画面のピクセル）
		.m_spawnCenterY                = 321.0f,
		.m_spawnRadiusX                = 291.0f,
		.m_spawnRadiusY                = 153.0f,
		.m_minRiseSpeedPixelsPerSecond = 3.0f,    // 寿命が短いため、2〜22 ピクセルしか上らない
		.m_maxRiseSpeedPixelsPerSecond = 12.0f,
		.m_minSwayAmplitudePixels      = 2.0f,    // 揺れの幅（ピクセル）
		.m_maxSwayAmplitudePixels      = 6.0f,
		.m_minSwayCycleSeconds         = 1.5f,    // 左右に1往復する時間（秒）
		.m_maxSwayCycleSeconds         = 3.0f,
		.m_minSizePixels               = 2.0f,    // 画面全体の光の粒（6〜20）より小さい
		.m_maxSizePixels               = 6.0f,
		.m_minPeakAlpha                = 0.6f,    // 画面全体の光の粒（0.35〜0.9）より濃い
		.m_maxPeakAlpha                = 1.0f,
		.m_minLifeSeconds              = 0.6f,    // すぐ消えて、すぐ別の所に出る
		.m_maxLifeSeconds              = 1.8f,
	};

	//! 最初の絵（Title_cat.png）で羽のまわりに出す光の粒。猫が小さいため、粒も小さく、少なく、狭くする
	constexpr FloatingLights::Settings SPLASH_WING_SPARKLES =
	{
		.m_count                       = 70,         // ボタンの画面で羽のまわりに出す粒（160 個）の半分より少ない
		.m_spawnCenterX                = 1110.0f,    // 最初の絵で、猫の羽があるあたり（画面のピクセル）
		.m_spawnCenterY                = 515.0f,
		.m_spawnRadiusX                = 70.0f,    // ボタンの画面で羽のまわりに出す範囲（291 × 153）より狭い
		.m_spawnRadiusY                = 55.0f,
		.m_minRiseSpeedPixelsPerSecond = 2.0f,    // 1秒に上るピクセル数
		.m_maxRiseSpeedPixelsPerSecond = 8.0f,
		.m_minSwayAmplitudePixels      = 1.0f,    // 揺れの幅（ピクセル）
		.m_maxSwayAmplitudePixels      = 4.0f,
		.m_minSwayCycleSeconds         = 1.5f,    // 左右に1往復する時間（秒）
		.m_maxSwayCycleSeconds         = 3.0f,
		.m_minSizePixels               = 1.5f,    // ボタンの画面で羽のまわりに出す粒（2〜6）より小さい
		.m_maxSizePixels               = 4.0f,
		.m_minPeakAlpha                = 0.6f,    // ボタンの画面で羽のまわりに出す粒と同じ
		.m_maxPeakAlpha                = 1.0f,
		.m_minLifeSeconds              = 0.6f,    // ボタンの画面で羽のまわりに出す粒と同じ
		.m_maxLifeSeconds              = 1.8f,
	};

	//!@}
	//============================================================================
	//! @name ボタンと文字の配置
	//============================================================================
	//!@{

	//! ボタンの真ん中の x。背景に描かれた枠の位置を測り、画面の大きさに縮めた値
	constexpr float BUTTON_CENTER_X_PIXELS       = 352.0f;
	constexpr float FIRST_BUTTON_CENTER_Y_PIXELS = 413.0f;    //!< 一番上のボタンで、真ん中の y。測り方は x と同じ
	constexpr float BUTTON_SPACING_Y_PIXELS      = 67.5f;     //!< 上下に隣り合うボタンの間隔。測り方は x と同じ

	//! 光る枠の幅。枠の金色の部分が、背景の暗い枠に重なる大きさ
	constexpr int CHOICE_WIDTH_PIXELS  = 360;
	constexpr int CHOICE_HEIGHT_PIXELS = 166;    //!< 光る枠の高さ。決め方は幅と同じ

	//! ボタンの文字の幅。一番長い CONTROLS が枠に収まる大きさで、4枚とも同じにする
	constexpr int LABEL_WIDTH_PIXELS  = 234;
	constexpr int LABEL_HEIGHT_PIXELS = 78;    //!< ボタンの文字の高さ。4枚とも同じ

	//! 「Press Any Key」の幅。縦横の比は画像と同じ 5:1
	constexpr int   PRESS_ANY_KEY_WIDTH_PIXELS    = 480;
	constexpr int   PRESS_ANY_KEY_HEIGHT_PIXELS   = 96;        //!< 「Press Any Key」の高さ。幅の 1/5
	constexpr float PRESS_ANY_KEY_CENTER_Y_PIXELS = 630.0f;    //!< ロゴより下で、湖に重なる所に置く

	//! 「Shadow Fairy」の幅。画像の半分の大きさにする
	constexpr int   INTRO_LOGO_WIDTH_PIXELS        = 700;
	constexpr int   INTRO_LOGO_HEIGHT_PIXELS       = 150;       //!< 「Shadow Fairy」の高さ。画像の半分
	constexpr float INTRO_LOGO_CENTER_Y_PIXELS     = 540.0f;    //!< 猫の足元に置く
	constexpr int   INTRO_SUBTITLE_WIDTH_PIXELS    = 700;       //!< 線と「黒の妖精の物語」を描いた画像。幅は画像の半分
	constexpr int   INTRO_SUBTITLE_HEIGHT_PIXELS   = 100;       //!< 高さも画像の半分
	constexpr float INTRO_SUBTITLE_CENTER_Y_PIXELS = 635.0f;    //!< 「Shadow Fairy」の下に置く

	//!@}
	//============================================================================
	//! @name 点滅と光る枠
	//============================================================================
	//!@{

	//! 「Press Any Key」が1回点滅する時間（秒）。光る枠より速くして、押すように促す
	constexpr float BLINK_CYCLE_SECONDS   = 1.5f;
	constexpr float BLINK_ALPHA_CENTER    = 0.75f;    //!< 濃さを 0.5〜1.0 の間で行き来させる
	constexpr float BLINK_ALPHA_AMPLITUDE = 0.25f;    //!< 真ん中から 0.5 と 1.0 までの幅

	//! 光る枠が1回ふくらんで戻る時間。猫が浮く動きと同じ
	constexpr float GLOW_CYCLE_SECONDS = 2.0f;

	//! 光る枠の濃さは 0.77〜1.03。1.0 を超えたぶんは 1.0 で止まるため、濃い所で少し止まって見える
	constexpr float GLOW_ALPHA_CENTER    = 0.9f;
	constexpr float GLOW_ALPHA_AMPLITUDE = 0.13f;    //!< 真ん中から 0.77 と 1.03 までの幅

	//! 光る枠の大きさは 1.00〜1.04 倍。小さいと暗い枠がはみ出し、大きいと隣のボタンにかぶる
	constexpr float GLOW_SCALE_CENTER    = 1.02f;
	constexpr float GLOW_SCALE_AMPLITUDE = 0.02f;    //!< 真ん中から 1.00 と 1.04 までの幅

	//!@}
	//============================================================================
	//! @name キーを押してからの演出
	//============================================================================
	//!@{

	//! ① 最初の絵が消える時間（秒）。場面が大きく変わるため、③ より長めにする
	//! キーを押してから、① 最初の絵が消える、② 猫のアップだけになる、③ 猫のアップが消える、の順に進む
	constexpr float SPLASH_FADE_SECONDS = 0.6f;

	//! ② 猫のアップだけを出す時間（秒）。この間に、文字が出て消える
	constexpr float INTRO_HOLD_SECONDS = 2.6f;

	//! ③ 猫のアップが消える時間（秒）。見本は約 0.2 秒だが、目で追えないため、長めにする
	constexpr float CROSSFADE_SECONDS = 0.4f;

	//! 猫のアップを出し始めるときの大きさ。ここから等倍へ引いていく。1.0 倍より小さいと、画面の端にすき間ができる
	constexpr float INTRO_ZOOM_START_SCALE = 1.12f;
	constexpr float INTRO_ZOOM_SECONDS     = SPLASH_FADE_SECONDS + INTRO_HOLD_SECONDS;    //!< ① と ② のあいだ引き続け、③ の前に等倍になる

	//! 「Shadow Fairy」が出始める秒。線と「黒の妖精の物語」は、その後に出る
	//! ③ の前に、2つとも消える
	constexpr float INTRO_LOGO_FADE_IN_START_SECONDS     = 0.9f;
	constexpr float INTRO_SUBTITLE_FADE_IN_START_SECONDS = 1.5f;    //!< 線と「黒の妖精の物語」が出始める秒
	constexpr float INTRO_TEXT_FADE_IN_SECONDS           = 0.6f;    //!< 文字が現れきるまでの時間（秒）。2つとも同じ
	constexpr float INTRO_TEXT_FADE_OUT_START_SECONDS    = 2.7f;    //!< 2つの文字が消え始める秒
	constexpr float INTRO_TEXT_FADE_OUT_SECONDS          = 0.4f;    //!< 文字が消えきるまでの時間（秒）

	//!@}

	//----------------------------------------------------------------------------
	//! ボタンの番号から、縦の位置を出す。枠と文字の両方で使う
	//! @param  [in] button ボタンの番号。0 が一番上
	//! @return ボタンの中心の Y（ピクセル）
	//----------------------------------------------------------------------------
	float ButtonCenterY(int button)
	{
		return FIRST_BUTTON_CENTER_Y_PIXELS + button * BUTTON_SPACING_Y_PIXELS;
	}

	//----------------------------------------------------------------------------
	//! startSeconds から durationSeconds かけての進み具合
	//! @param  [in] elapsedSeconds  今の秒
	//! @param  [in] startSeconds    進み始める秒
	//! @param  [in] durationSeconds 進み終わるまでの秒
	//! @return 0〜1。始まる前は 0、終わった後は 1 で止める
	//----------------------------------------------------------------------------
	float Progress(float elapsedSeconds, float startSeconds, float durationSeconds)
	{
		return std::clamp((elapsedSeconds - startSeconds) / durationSeconds, 0.0f, 1.0f);
	}

	//----------------------------------------------------------------------------
	//! 濃さを 1 から 0 にする
	//! @param  [in] elapsedSeconds  今の秒
	//! @param  [in] startSeconds    消え始める秒
	//! @param  [in] durationSeconds 消えきるまでの秒
	//! @return 1〜0 の濃さ
	//----------------------------------------------------------------------------
	float FadeOutAlpha(float elapsedSeconds, float startSeconds, float durationSeconds)
	{
		return 1.0f - Progress(elapsedSeconds, startSeconds, durationSeconds);
	}

	//----------------------------------------------------------------------------
	//! 濃さを 0 から 1 にする
	//! @param  [in] elapsedSeconds  今の秒
	//! @param  [in] startSeconds    現れ始める秒
	//! @param  [in] durationSeconds 現れきるまでの秒
	//! @return 0〜1 の濃さ
	//----------------------------------------------------------------------------
	float FadeInAlpha(float elapsedSeconds, float startSeconds, float durationSeconds)
	{
		return Progress(elapsedSeconds, startSeconds, durationSeconds);
	}

	//----------------------------------------------------------------------------
	//! 切り抜いた絵を、背景と同じ縮め方で、背景の元の場所に重ねて描く
	//! @param [in,out] patch        切り抜いた絵
	//! @param [in]     leftPixels   背景の画像での、左上の x
	//! @param [in]     topPixels    背景の画像での、左上の y
	//! @param [in]     widthPixels  背景の画像での幅
	//! @param [in]     heightPixels 背景の画像での高さ
	//! @param [in]     widthRatio   横幅の倍率。羽ばたきに使う
	//----------------------------------------------------------------------------
	void DrawMenuPatch(CSprite& patch, int leftPixels, int topPixels, int widthPixels, int heightPixels, float widthRatio = 1.0f)
	{
		const float scaleX = SCREEN_WIDTH  / MENU_IMAGE_WIDTH_PIXELS;     // 背景の画像を画面へ縮める、横の倍率（約 0.77）
		const float scaleY = SCREEN_HEIGHT / MENU_IMAGE_HEIGHT_PIXELS;    // 縦の縮め方。横とほぼ同じ

		const Vector3 scale(scaleX * widthRatio, scaleY, 1.0f);
		const Vector3 rotation(0.0f, 0.0f, 0.0f);
		const Vector3 center((leftPixels + widthPixels / 2.0f) * scaleX, (topPixels + heightPixels / 2.0f) * scaleY, 0.0f);
		patch.Draw(scale, rotation, center);
	}

	//----------------------------------------------------------------------------
	//! 画像の濃さを変える
	//! @param [in,out] sprite 濃さを変える画像
	//! @param [in]     alpha  濃さ（0〜1）
	//! @detail 画像の色に Diffuse を掛けて描くため、RGB は 1 のままにします。
	//----------------------------------------------------------------------------
	void SetSpriteAlpha(CSprite& sprite, float alpha)
	{
		MATERIAL material{};
		material.Diffuse = Color(1.0f, 1.0f, 1.0f, alpha);    // 色は画像のまま、濃さだけ変える
		material.TextureEnable = TRUE;                        // FALSE だと、画像を使わずに Diffuse の色だけで塗る
		sprite.ModifyMtrl(material);
	}

}    // namespace

//----------------------------------------------------------------------------
//! 画像は Init で作るため、ここでは何もしない
//----------------------------------------------------------------------------
TitleScene::TitleScene()
{
}

//----------------------------------------------------------------------------
//! 画像と光の粒を作り、タイトルの曲を流す
//----------------------------------------------------------------------------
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

	// 最初の絵でも、画面全体の粒にはボタンの画面と同じ設定を使う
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

	AudioEngine::PlayBgm(L"title.wav");
}

//----------------------------------------------------------------------------
//! 光の粒を動かし、キーを待ち、演出を進め、ボタンを選ばせる
//----------------------------------------------------------------------------
void TitleScene::Update(uint64_t deltaTimeMicroseconds)
{
	const float deltaTimeSeconds = deltaTimeMicroseconds / MICROSECONDS_PER_SECOND;    // 演出の時間は秒で持つため、マイクロ秒から直す

	m_elapsedSeconds += deltaTimeSeconds;

	// ボタンの画面が見えた瞬間に粒がもう漂っているよう、見える前から動かしておく
	m_ambientLights.Update(deltaTimeSeconds);
	m_wingSparkles.Update(deltaTimeSeconds);

	// 最初の絵の粒は、最初の絵が消えたら動かさない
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

//----------------------------------------------------------------------------
//! ボタンの画面・猫のアップ・最初の絵を、下から順に重ねて描く
//----------------------------------------------------------------------------
void TitleScene::Draw(uint64_t /*deltaTimeMicroseconds*/)
{
	// 左上が (0, 0) の、画面のピクセルの座標で描く
	Renderer::SetWorldViewProjection2D();

	const Vector3 scale(1.0f, 1.0f, 1.0f);
	const Vector3 rotation(0.0f, 0.0f, 0.0f);

	//---- ボタンの画面 ----
	m_background->Draw(scale, rotation, Vector3(SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f, 0.0f));

	// 羽の切り抜きが目にかかるため、目は羽の後に描く
	DrawWings();
	DrawEyesBlink();

	// 光の粒は、猫より手前、ボタンより奥に描く。ボタンの文字が読みにくくならないため
	m_lightsDrawTimer.Start();
	m_ambientLights.Draw();
	m_wingSparkles.Draw();
	m_lightsDrawTimer.Stop();

	// 枠は文字より先に描く。後に描くと、枠の紫で文字が隠れる
	DrawChoiceFrame();

	for (int button = 0; button < BUTTON_COUNT; ++button)
	{
		m_labels[button]->Draw(scale, rotation, Vector3(BUTTON_CENTER_X_PIXELS, ButtonCenterY(button), 0.0f));
	}

	//---- ボタンの画面の上に重ねる演出 ----
	// 下から、猫のアップ、その上の文字、最初の絵の順に重ねる。上の絵が薄くなると、下の絵が見える
	DrawIntro();
	DrawIntroText();
	DrawSplash();

	m_lightsDrawTimer.EndFrame();
}

//----------------------------------------------------------------------------
//! 画像と光の粒を手放す
//----------------------------------------------------------------------------
void TitleScene::Dispose()
{
	// unique_ptr で消えるのは CSprite だけなので、GPU に置いた画像は Dispose で手放す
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

//----------------------------------------------------------------------------
//! 最初の絵で、何かのキーが押されるのを待つ
//----------------------------------------------------------------------------
void TitleScene::WaitForAnyKey()
{
	if (InputLayer::GetInstance().IsAnyTriggered())
	{
		m_hasPressedAnyKey = true;
	}
}

//----------------------------------------------------------------------------
//! 上下の入力で、選ぶボタンを動かす。一番下の次は一番上に戻る
//----------------------------------------------------------------------------
void TitleScene::MoveSelection()
{
	InputLayer& input = InputLayer::GetInstance();

	// % BUTTON_COUNT で、一番下で下を押すと一番上に戻る
	if (input.IsMenuDownTriggered())
	{
		m_selectedButton = (m_selectedButton + 1) % BUTTON_COUNT;
	}

	// 1 を引く前に BUTTON_COUNT を足し、一番上で上を押したときにマイナスにならないようにする
	if (input.IsMenuUpTriggered())
	{
		m_selectedButton = (m_selectedButton + BUTTON_COUNT - 1) % BUTTON_COUNT;
	}
}

//----------------------------------------------------------------------------
//! 決定の入力で、選んでいるボタンの行き先へ進む
//----------------------------------------------------------------------------
void TitleScene::Decide()
{
	if (!InputLayer::GetInstance().IsDecideTriggered())
	{
		return;
	}

	switch (m_selectedButton)
	{
	case START_BUTTON:
		SceneManager::SetCurrentScene("PlayScene");
		break;

	case EXIT_BUTTON:
		// ウィンドウの×を押したときと同じ終わり方にする
		PostQuitMessage(0);
		break;

	default:
		// 設定と操作説明は、行き先の画面がまだない
		break;
	}
}

//----------------------------------------------------------------------------
//! 羽の横幅を縮めたり戻したりして羽ばたかせ、光った羽を重ねる
//----------------------------------------------------------------------------
void TitleScene::DrawWings()
{
	// 羽ばたきも羽の光も、光る枠と同じ「中心 + 振れ幅 × sin」で動かす
	const float flapRatio = WING_FLAP_SCALE_CENTER  + WING_FLAP_SCALE_AMPLITUDE  * std::sin((2.0f * PI / WING_FLAP_CYCLE_SECONDS)  * m_elapsedSeconds);    // 羽の横幅の倍率。0.75〜1.0
	const float glowAlpha = WINGS_GLOW_ALPHA_CENTER + WINGS_GLOW_ALPHA_AMPLITUDE * std::sin((2.0f * PI / WINGS_GLOW_CYCLE_SECONDS) * m_elapsedSeconds);    // 光った羽の濃さ。0〜1

	DrawMenuPatch(*m_wingLeft,  WING_LEFT_LEFT_PIXELS,  WING_LEFT_TOP_PIXELS,  WING_LEFT_WIDTH_PIXELS,  WING_LEFT_HEIGHT_PIXELS,  flapRatio);
	DrawMenuPatch(*m_wingRight, WING_RIGHT_LEFT_PIXELS, WING_RIGHT_TOP_PIXELS, WING_RIGHT_WIDTH_PIXELS, WING_RIGHT_HEIGHT_PIXELS, flapRatio);

	// 光った羽を、同じ縮め方で重ねる。濃さ 0 でふつうの羽、1 で光った羽に見える
	SetSpriteAlpha(*m_wingLeftGlow,  glowAlpha);
	SetSpriteAlpha(*m_wingRightGlow, glowAlpha);
	DrawMenuPatch (*m_wingLeftGlow,  WING_LEFT_LEFT_PIXELS,  WING_LEFT_TOP_PIXELS,  WING_LEFT_WIDTH_PIXELS,  WING_LEFT_HEIGHT_PIXELS,  flapRatio);
	DrawMenuPatch (*m_wingRightGlow, WING_RIGHT_LEFT_PIXELS, WING_RIGHT_TOP_PIXELS, WING_RIGHT_WIDTH_PIXELS, WING_RIGHT_HEIGHT_PIXELS, flapRatio);
}

//----------------------------------------------------------------------------
//! 決まった間隔の最後の一瞬だけ、目を閉じた絵を重ねる
//----------------------------------------------------------------------------
void TitleScene::DrawEyesBlink()
{
	// 間隔の中の何秒目か。最後の EYES_CLOSED_SECONDS の間だけ目を閉じる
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

//----------------------------------------------------------------------------
//! 選んでいるボタンに枠を重ねる。濃さと大きさを変え、息をしているように見せる
//----------------------------------------------------------------------------
void TitleScene::DrawChoiceFrame()
{
	// GLOW_CYCLE_SECONDS で sin が1周する。濃さと大きさに同じ値を使い、1つの呼吸に見せる
	const float wave = std::sin((2.0f * PI / GLOW_CYCLE_SECONDS) * m_elapsedSeconds);

	const float glowAlpha = GLOW_ALPHA_CENTER + GLOW_ALPHA_AMPLITUDE * wave;    // 0.77〜1.03
	const float glowScale = GLOW_SCALE_CENTER + GLOW_SCALE_AMPLITUDE * wave;    // 1.00〜1.04 倍

	SetSpriteAlpha(*m_choiceFrame, glowAlpha);

	const Vector3 scale(glowScale, glowScale, 1.0f);
	const Vector3 rotation(0.0f, 0.0f, 0.0f);
	m_choiceFrame->Draw(scale, rotation, Vector3(BUTTON_CENTER_X_PIXELS, ButtonCenterY(m_selectedButton), 0.0f));
}

//----------------------------------------------------------------------------
//! 猫のアップを、寄った所から引いて描き、最後は薄くして消す
//----------------------------------------------------------------------------
void TitleScene::DrawIntro()
{
	if (IsIntroFinished())
	{
		return;
	}

	// ① と ② が終わったら、消え始める（③）
	SetSpriteAlpha(*m_intro,FadeOutAlpha(m_introSeconds, SPLASH_FADE_SECONDS + INTRO_HOLD_SECONDS, CROSSFADE_SECONDS));

	// 残りの割合を2乗して、だんだんゆっくり止める。そのままだと、最後にカクッと止まる
	const float remaining = 1.0f - Progress(m_introSeconds, 0.0f, INTRO_ZOOM_SECONDS);         // 1 から 0 へ減る
	const float zoom      = 1.0f + (INTRO_ZOOM_START_SCALE - 1.0f) * remaining * remaining;    // 1.12 倍から等倍へ

	const Vector3 scale(zoom, zoom, 1.0f);
	const Vector3 rotation(0.0f, 0.0f, 0.0f);
	m_intro->Draw(scale, rotation, Vector3(SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f, 0.0f));
}

//----------------------------------------------------------------------------
//! 猫のアップの上に、文字を順に出して消す
//----------------------------------------------------------------------------
void TitleScene::DrawIntroText()
{
	// 猫のアップが消えきったら、文字も描かない
	if (IsIntroFinished())
	{
		return;
	}

	// 文字の濃さは、現れていく濃さ × 消えていく濃さ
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

//----------------------------------------------------------------------------
//! 最初の絵と「Press Any Key」を描く。キーを押したら薄くして消す
//----------------------------------------------------------------------------
void TitleScene::DrawSplash()
{
	// キーを押すまでは m_introSeconds が 0 なので、濃さは 1 のまま
	const float alpha = FadeOutAlpha(m_introSeconds, 0.0f, SPLASH_FADE_SECONDS);

	if (alpha <= 0.0f)
	{
		return;
	}

	// 点滅は「中心 + 振れ幅 × sin」
	const float blinkAlpha = BLINK_ALPHA_CENTER + BLINK_ALPHA_AMPLITUDE * std::sin((2.0f * PI / BLINK_CYCLE_SECONDS) * m_elapsedSeconds);    // 0.5〜1.0

	SetSpriteAlpha(*m_splash, alpha);

	// 点滅の濃さに絵の濃さを掛けると、点滅しながら絵と一緒に消える
	SetSpriteAlpha(*m_pressAnyKey, blinkAlpha * alpha);

	const Vector3 scale(1.0f, 1.0f, 1.0f);
	const Vector3 rotation(0.0f, 0.0f, 0.0f);
	m_splash->Draw(scale, rotation, Vector3(SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f, 0.0f));

	// 光の粒は、絵の上、文字の下に描く。絵の濃さを掛けて、絵と一緒に消す
	m_lightsDrawTimer.Start();
	m_splashLights.Draw(alpha);
	m_splashWingSparkles.Draw(alpha);
	m_lightsDrawTimer.Stop();

	m_pressAnyKey->Draw(scale, rotation, Vector3(SCREEN_WIDTH / 2.0f, PRESS_ANY_KEY_CENTER_Y_PIXELS, 0.0f));
}

//----------------------------------------------------------------------------
//! 猫のアップが消えきったかを判定する。消えきるまでは、ボタンを選ばせない
//----------------------------------------------------------------------------
bool TitleScene::IsIntroFinished() const
{
	return m_hasPressedAnyKey && m_introSeconds >= SPLASH_FADE_SECONDS + INTRO_HOLD_SECONDS + CROSSFADE_SECONDS;
}
