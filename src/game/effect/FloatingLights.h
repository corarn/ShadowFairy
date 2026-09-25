#pragma once
#include <array>
#include <memory>
#include "system/CSprite.h"

// 画面に小さな光の粒を漂わせる。ゆっくり昇りながら左右に揺れ、ふわっと現れて消える。
// 消えたら別の場所で生まれ直すので、粒の数は増えも減りもしない
class FloatingLights
{
public:
	void Init();
	void Update(float deltaSeconds);
	void Draw();
	void Dispose();

	// 下の lights の大きさに使うので、private の変数より先に書いておく必要がある
	static constexpr int LIGHT_COUNT = 40;

private:
	// 光の粒1つぶん。生まれるときに、動き方を1つずつ乱数で決める
	struct Light
	{
		// 揺れの中心の横位置と、今の縦位置（画面のピクセル）
		float centerX = 0.0f;
		float y       = 0.0f;

		float riseSpeedPxPerSec = 0.0f;
		float swayAmplitudePx   = 0.0f;
		float swayCycleSec      = 0.0f;
		float sizePx            = 0.0f;

		// 一番明るいときの濃さ。生まれてから消えるまでの真ん中で、この濃さになる
		float peakAlpha = 0.0f;

		float ageSec  = 0.0f;
		float lifeSec = 0.0f;

		Color color;
	};

	// 光の点の画像は1枚だけ読み込み、全部の粒で使い回す
	std::unique_ptr<CSprite> sprite;

	std::array<Light, LIGHT_COUNT> lights;

	// 動き方を乱数で決め直して、生まれたばかりの状態にする
	void Respawn(Light& light);
};
