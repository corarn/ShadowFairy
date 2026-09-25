#pragma once
#include <array>
#include <memory>
#include "system/IScene.h"
#include "system/SceneClassFactory.h"
// gameobject は使わないが、SceneBase が消えるときに中身の定義が要る
#include "gameobject/gameobject.h"
#include "system/CSprite.h"

// ゲームを開いて最初の画面。↑↓でボタンを選び、Enterで決める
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
	std::unique_ptr<CSprite> background;

	// 選ばれているボタンにだけ重ねる。1枚を動かして使い回す
	std::unique_ptr<CSprite> choiceFrame;

	// ボタンの文字。上から スタート・設定・操作説明・終了 の順
	std::array<std::unique_ptr<CSprite>, BUTTON_COUNT> labels;

	// 今選んでいるボタン。0が一番上
	int selectedButton = 0;

	// 最初に見せる猫のアップ。タイトル画面の上に重ねておき、薄くして消す
	std::unique_ptr<CSprite> intro;

	// 始まってからの経過秒。光る枠の sin と、猫のアップを消すタイミングのもと
	float elapsedSeconds = 0.0f;

	// ↑↓で selectedButton を動かす。update から呼ぶ
	void MoveSelection();

	// Enterで選んでいるボタンを実行する。update から呼ぶ
	void Decide();

	// 選んでいるボタンに光る枠を重ねる。時間で濃さと大きさを変えて、息をしているように見せる。draw から呼ぶ
	void DrawChoiceFrame();

	// 猫のアップをタイトル画面の上に重ね、時間で薄くして消す。draw から呼ぶ
	void DrawIntro();

	// 猫のアップが消えきったか。消えるまではボタンが見えないので、選ばせない
	bool IsIntroFinished() const;
};

REGISTER_CLASS(TitleScene)
