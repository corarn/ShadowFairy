#pragma once
#include <array>
#include <memory>
#include "system/IScene.h"
#include "system/SceneClassFactory.h"
#include "gameobject/gameobject.h"  // 使わないが、SceneBase が消えるときに中身が要る
#include "system/CSprite.h"
#include "game/effect/FloatingLights.h"
#include "game/common/AverageTimer.h"

// 最初の画面：Press Any Key → 猫のアップ → ボタンの画面（上の絵を薄くして切り替える）
class TitleScene : public SceneBase
{
public:
	// コピー禁止
	TitleScene(const TitleScene&) = delete;
	TitleScene& operator = (const TitleScene&) = delete;

	explicit TitleScene();

	void init() override;
	void update(uint64_t deltatime) override;
	void draw(uint64_t deltatime) override;
	void dispose() override;

	static constexpr int BUTTON_COUNT = 4;  // labels の大きさに使うので先に書く

private:
	std::unique_ptr<CSprite> background;  // 羽のない猫。羽は別の画像で重ねる

	// 左右の羽と光った版（光った版の濃さを変えて光らせる）
	std::unique_ptr<CSprite> wingLeft;
	std::unique_ptr<CSprite> wingRight;
	std::unique_ptr<CSprite> wingLeftGlow;
	std::unique_ptr<CSprite> wingRightGlow;

	std::unique_ptr<CSprite> eyesClosed;  // 一瞬だけ重ねてまばたき

	// 光の粒（画面全体・羽のまわり）
	FloatingLights ambientLights;
	FloatingLights wingSparkles;

	// 最初の絵の上の光の粒（猫の場所がちがうので別に持つ）
	FloatingLights splashLights;
	FloatingLights splashWingSparkles;

	AverageTimer lightsDrawTimer{ "FloatingLights draw (410 lights)", 120 };  // インスタンシングの前後を比べる（120フレームごと）

	std::unique_ptr<CSprite> choiceFrame;  // 選んでいるボタンに重ねる（1枚を使い回す）

	std::array<std::unique_ptr<CSprite>, BUTTON_COUNT> labels;  // 上から スタート・設定・操作説明・終了

	int selectedButton = 0;  // 0 が一番上

	std::unique_ptr<CSprite> intro;  // 猫のアップ

	// 猫のアップの上の文字（出る時間をずらすので2枚）
	std::unique_ptr<CSprite> introLogo;
	std::unique_ptr<CSprite> introSubtitle;

	// 最初の絵と Press Any Key
	std::unique_ptr<CSprite> splash;
	std::unique_ptr<CSprite> pressAnyKey;

	float elapsedSeconds = 0.0f;   // 光る枠の sin に使う
	bool hasPressedAnyKey = false;
	float introSeconds = 0.0f;     // キーを押してからの秒。切り替えのタイミングは全部これ

	// update から呼ぶ
	void WaitForAnyKey();
	void MoveSelection();
	void Decide();

	// draw から呼ぶ
	void DrawWings();        // 横に縮めたり戻したりしてはばたかせる
	void DrawEyesBlink();
	void DrawChoiceFrame();  // 濃さと大きさを変えて息をしているように見せる
	void DrawIntro();        // 寄った所から引いて、最後は薄くして消す
	void DrawIntroText();
	void DrawSplash();

	bool IsIntroFinished() const;  // 消えきるまではボタンを選ばせない
};

REGISTER_CLASS(TitleScene)
