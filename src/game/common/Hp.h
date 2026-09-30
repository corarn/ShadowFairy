#pragma once

// HP の数字だけを管理する。猫も敵もこれを「持つ」
// 持ち主が誰かは知らない。だから「死んだ」ではなく「空っぽ」と言う
// 守ること：0 ≦ hp ≦ maxHp、1 ≦ maxHp
class Hp
{
public:
	// 0 以下が来たら 1 にする。GetRatio で 0 で割らないため
	explicit Hp(int requestedMaxHp);

	void Damage(int amount);
	bool IsEmpty() const;

	// HP バーの長さに使う。0.0 〜 1.0
	float GetRatio() const;

	// 満タンに戻す。PlayScene::init から呼ぶ（static は起動時に1回しか初期化されないから）
	void Refill();

private:
	static constexpr int MIN_MAX_HP = 1;

	int hp = 0;
	int maxHp = MIN_MAX_HP;
};
