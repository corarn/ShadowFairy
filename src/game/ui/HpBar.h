#pragma once
#include <cstdint>
#include <memory>
#include "gameobject/gameobject.h"
#include "system/CSprite.h"

// HP の割合を、画面の上に枠つきのバーで出す。割合は持ち主が SetRatio で毎フレーム渡す（敵やボスにも使い回すため）
// ゲージの色は割合で 緑 → 黄 → 赤 に変わり、変わるときは少し時間をかけて移る
class HpBar : public GameObject
{
public:
	explicit HpBar(SceneBase* scene);

	void Init() override;
	void Update(uint64_t deltaTimeMicroseconds) override;
	void Draw(uint64_t deltaTimeMicroseconds) override;
	void Dispose() override;

	void SetRatio(float ratio);  // 0.0 〜 1.0

private:
	std::unique_ptr<CSprite> m_frame;
	std::unique_ptr<CSprite> m_gauge;  // 白い画像。色はマテリアルで掛ける

	float m_hpRatio = 1.0f;

	// ゲージの色の移り変わり
	Color    m_shownColor;                          // 今、画面に出している色
	Color    m_fromColor;                           // 移り始めた時の色
	Color    m_targetColor;                         // 移り先の色（割合で決まる）
	uint64_t m_colorChangeTimerMicroseconds = 0;  // 移り始めてからの時間

	Color ComputeTargetColor(float hpRatio) const;
};
