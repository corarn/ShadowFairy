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

	// ↑↓で selectedButton を動かす。update から呼ぶ
	void MoveSelection();

	// Enterで選んでいるボタンを実行する。update から呼ぶ
	void Decide();
};

REGISTER_CLASS(TitleScene)
