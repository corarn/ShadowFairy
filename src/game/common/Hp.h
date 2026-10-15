#pragma once

// HP の数字だけを持つ。持ち主は知らないので「死んだ」ではなく「空っぽ」と言う
// 守ること：0 ≦ hp ≦ maxHp、1 ≦ maxHp
class Hp
{
public:
	explicit Hp(int requestedMaxHp);  // 0 以下なら 1 にする（GetRatio の 0 除算を防ぐ）

	void Damage(int amount);
	bool IsEmpty() const;

	float GetRatio() const;  // 0.0 〜 1.0（HP バーの長さ）

	void Refill();  // PlayScene::init で呼ぶ（static は起動時にしか初期化されない）

private:
	int m_hp    = 0;
	int m_maxHp = MIN_MAX_HP;

	static constexpr int MIN_MAX_HP = 1;
};
