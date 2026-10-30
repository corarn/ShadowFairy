#pragma once
#include <array>
#include <memory>
#include "system/IScene.h"
#include "system/SceneClassFactory.h"
#include "gameobject/gameobject.h"  // 使わないが、SceneBase が消えるときに中身が要る
#include "system/CSprite.h"
#include "game/effect/FloatingLights.h"
#include "game/common/AverageTimer.h"

class TitleScene : public SceneBase
{
public:
	// コピー禁止
	TitleScene(const TitleScene&) = delete;
	TitleScene& operator = (const TitleScene&) = delete;

	explicit TitleScene();

	void Init() override;
	void Update(uint64_t deltaTimeMicroseconds) override;
	void Draw(uint64_t deltaTimeMicroseconds) override;
	void Dispose() override;

	static constexpr int BUTTON_COUNT = 4;  // m_labels の大きさに使うので先に書く

private:
	std::unique_ptr<CSprite> m_background;  // 羽のない猫。羽は別の画像で重ねる

	// 左右の羽と光った版（光った版の濃さを変えて光らせる）
	std::unique_ptr<CSprite> m_wingLeft;
	std::unique_ptr<CSprite> m_wingRight;
	std::unique_ptr<CSprite> m_wingLeftGlow;
	std::unique_ptr<CSprite> m_wingRightGlow;

	std::unique_ptr<CSprite> m_eyesClosed;  // 一瞬だけ重ねてまばたき

	// 光の粒（画面全体・羽のまわり）
	FloatingLights m_ambientLights;
	FloatingLights m_wingSparkles;

	// 最初の絵の上の光の粒（猫の場所がちがうので別に持つ）
	FloatingLights m_splashLights;
	FloatingLights m_splashWingSparkles;

	AverageTimer m_lightsDrawTimer
	{
		"FloatingLights draw (410 lights)", 120  // インスタンシングの前後を比べる（120フレームごと）
	};

	std::unique_ptr<CSprite> m_choiceFrame;  // 選んでいるボタンに重ねる（1枚を使い回す）

	std::array<std::unique_ptr<CSprite>, BUTTON_COUNT> m_labels;  // 上から スタート・設定・操作説明・終了

	int m_selectedButton = 0;  // 0 が一番上

	std::unique_ptr<CSprite> m_intro;  // 猫のアップ

	// 猫のアップの上の文字（出る時間をずらすので2枚）
	std::unique_ptr<CSprite> m_introLogo;
	std::unique_ptr<CSprite> m_introSubtitle;

	// 最初の絵と Press Any Key
	std::unique_ptr<CSprite> m_splash;
	std::unique_ptr<CSprite> m_pressAnyKey;

	float m_elapsedSeconds       = 0.0f;   // 光る枠の sin に使う
	bool  m_hasPressedAnyKey     = false;  // もう押したか
	float m_introSeconds         = 0.0f;   // キーを押してからの秒。切り替えのタイミングは全部これ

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
