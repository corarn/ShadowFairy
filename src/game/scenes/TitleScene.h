#pragma once
#include <array>
#include <memory>
#include "system/IScene.h"
#include "system/SceneClassFactory.h"
// gameobject は使わないが、SceneBase が消えるときに中身の定義が要る
#include "gameobject/gameobject.h"
#include "system/CSprite.h"
#include "game/effect/FloatingLights.h"
#include "game/common/AverageTimer.h"

// ゲームを開いて最初の画面。
// Press Any Key の絵 → 猫のアップ → ボタンの画面 と、上の絵を薄くしながら切り替える。
// ボタンの画面では↑↓でボタンを選び、Enterで決める
class TitleScene : public SceneBase
{
public:
	// @brief コピー禁止
	TitleScene(const TitleScene&) = delete;
	TitleScene& operator = (const TitleScene&) = delete;

	explicit TitleScene();

	void init() override;
	void update(uint64_t deltatime) override;
	void draw(uint64_t deltatime) override;
	void dispose() override;

	// 下の labels の大きさに使うので、private の変数より先に書いておく必要がある
	static constexpr int BUTTON_COUNT = 4;

private:
	// 羽のない猫の背景。羽は別の画像にして上に重ね、はばたかせる
	std::unique_ptr<CSprite> background;

	// 左右の羽と、その光った版。背景と同じ構図の絵から、羽の形に切り抜いてある
	// 光った版を濃くしたり薄くしたりして、羽を光らせる
	std::unique_ptr<CSprite> wingLeft;
	std::unique_ptr<CSprite> wingRight;
	std::unique_ptr<CSprite> wingLeftGlow;
	std::unique_ptr<CSprite> wingRightGlow;

	// 目を閉じた絵。目のまわりだけ切り抜いてあり、一瞬だけ重ねてまばたきさせる
	std::unique_ptr<CSprite> eyesClosed;

	// 背景の上を漂う光の粒。画面全体にゆっくり漂う粒と、羽のまわりで細かくまたたく粒の2種類
	FloatingLights ambientLights;
	FloatingLights wingSparkles;

	// 一番最初の絵（Press Any Key）の上の光の粒。絵の猫の場所がちがうので、ボタンの画面とは別に持つ
	FloatingLights splashLights;
	FloatingLights splashWingSparkles;

	// 光の粒4つぶんの描画にかかる時間を測る。インスタンシングの前と後で比べるため。120フレーム（約2秒）ごとに平均を出す
	AverageTimer lightsDrawTimer{ "FloatingLights draw (410 lights)", 120 };

	// 選ばれているボタンにだけ重ねる。1枚を動かして使い回す
	std::unique_ptr<CSprite> choiceFrame;

	// ボタンの文字。上から スタート・設定・操作説明・終了 の順
	std::array<std::unique_ptr<CSprite>, BUTTON_COUNT> labels;

	// 今選んでいるボタン。0が一番上
	int selectedButton = 0;

	// 猫のアップ。ボタンの画面の上に重ねておき、薄くして消す
	std::unique_ptr<CSprite> intro;

	// 猫のアップの上に出す文字。「Shadow Fairy」と、線＋「黒の妖精の物語」。出る時間をずらすので2枚に分けた
	std::unique_ptr<CSprite> introLogo;
	std::unique_ptr<CSprite> introSubtitle;

	// 一番最初に見せる絵と、その上の「Press Any Key」の文字。猫のアップの上に重ねておき、キーを押したら薄くして消す
	std::unique_ptr<CSprite> splash;
	std::unique_ptr<CSprite> pressAnyKey;

	// 始まってからの経過秒。光る枠の sin に使う
	float elapsedSeconds = 0.0f;

	// Press Any Key でキーが押されたか。押されるまでは切り替えを始めない
	bool hasPressedAnyKey = false;

	// キーが押されてからの経過秒。切り替えのタイミングは全部これで決める
	float introSeconds = 0.0f;

	// 何かキーが押されるのを待つ。update から呼ぶ
	void WaitForAnyKey();

	// ↑↓で selectedButton を動かす。update から呼ぶ
	void MoveSelection();

	// Enterで選んでいるボタンを実行する。update から呼ぶ
	void Decide();

	// 左右の羽を、付け根を軸に横に縮めたり戻したりしてはばたかせる。光った羽も同じ動きで重ねる。draw から呼ぶ
	void DrawWings();

	// 背景の猫を、ときどき一瞬だけ目を閉じさせる。draw から呼ぶ
	void DrawEyesBlink();

	// 選んでいるボタンに光る枠を重ねる。時間で濃さと大きさを変えて、息をしているように見せる。draw から呼ぶ
	void DrawChoiceFrame();

	// 猫のアップをボタンの画面の上に重ね、少し寄った所から引いていく。最後は薄くして消す。draw から呼ぶ
	void DrawIntro();

	// 猫のアップの上に、タイトルの文字をふわっと出して、切り替わる前に消す。draw から呼ぶ
	void DrawIntroText();

	// 最初の絵と Press Any Key を一番上に重ね、キーが押されたら薄くして消す。draw から呼ぶ
	void DrawSplash();

	// 猫のアップまで消えきったか。消えるまではボタンが見えないので、選ばせない
	bool IsIntroFinished() const;
};

REGISTER_CLASS(TitleScene)
