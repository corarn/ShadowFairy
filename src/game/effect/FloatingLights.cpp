#include "FloatingLights.h"
#include "main.h"                   // SCREEN_WIDTH / SCREEN_HEIGHT
#include "system/renderer.h"
#include "system/RandomEngine.h"
#include <cmath>                    // sinf を使うため

namespace
{
	constexpr const char* LIGHT_DOT_PATH = "assets/texture/effect/light_dot.png";

	// 光の点の画像の大きさ。粒の大きさは、これを拡大率で縮めて決める
	constexpr int LIGHT_DOT_SIZE_PX = 64;

	// 粒ごとの動き方の範囲。生まれるたびに、この中から乱数で選ぶ
	constexpr float MIN_RISE_SPEED_PX_PER_SEC = 12.0f;
	constexpr float MAX_RISE_SPEED_PX_PER_SEC = 35.0f;
	constexpr float MIN_SWAY_AMPLITUDE_PX     = 8.0f;
	constexpr float MAX_SWAY_AMPLITUDE_PX     = 30.0f;
	constexpr float MIN_SWAY_CYCLE_SEC        = 3.0f;
	constexpr float MAX_SWAY_CYCLE_SEC        = 6.0f;
	constexpr float MIN_SIZE_PX               = 6.0f;
	constexpr float MAX_SIZE_PX               = 20.0f;
	constexpr float MIN_PEAK_ALPHA            = 0.35f;
	constexpr float MAX_PEAK_ALPHA            = 0.9f;
	constexpr float MIN_LIFE_SEC              = 5.0f;
	constexpr float MAX_LIFE_SEC              = 10.0f;

	// 生まれる高さ。空の上のほうでは光らせず、森と水辺のあたり（画面の上から2割より下）で生まれる
	constexpr float SPAWN_TOP_RATIO = 0.2f;

	// 粒の色。背景に合わせて、薄紫・桃色・白の3色から選ぶ
	const Color LIGHT_COLORS[] =
	{
		Color(0.85f, 0.70f, 1.00f, 1.0f),
		Color(1.00f, 0.75f, 0.95f, 1.0f),
		Color(1.00f, 1.00f, 1.00f, 1.0f),
	};
	constexpr int LIGHT_COLOR_COUNT = sizeof(LIGHT_COLORS) / sizeof(LIGHT_COLORS[0]);

	// RandomEngine は double で返すので、float に直して使う
	float RandomRange(float min, float max)
	{
		return static_cast<float>(RandomEngine::tls().uniformReal(min, max));
	}
}

void FloatingLights::Init()
{
	sprite = std::make_unique<CSprite>(LIGHT_DOT_SIZE_PX, LIGHT_DOT_SIZE_PX, LIGHT_DOT_PATH);

	for (Light& light : lights)
	{
		Respawn(light);

		// 全部の粒が同じ瞬間に生まれると、そろって現れてそろって消えてしまう。
		// 最初だけ、年齢と高さをばらばらにしておく
		light.ageSec = RandomRange(0.0f, light.lifeSec);
		light.y      = RandomRange(SCREEN_HEIGHT * SPAWN_TOP_RATIO, static_cast<float>(SCREEN_HEIGHT));
	}
}

void FloatingLights::Update(float deltaSeconds)
{
	for (Light& light : lights)
	{
		light.ageSec += deltaSeconds;
		light.y      -= light.riseSpeedPxPerSec * deltaSeconds;

		if (light.ageSec >= light.lifeSec)
		{
			Respawn(light);
		}
	}
}

void FloatingLights::Draw()
{
	// 加算合成にする。重なった所ほど明るくなり、光っているように見える
	Renderer::SetBlendState(BS_ADDITIVE);

	const Vector3 rotation(0.0f, 0.0f, 0.0f);

	for (const Light& light : lights)
	{
		// 生まれてから消えるまでを 0〜1 にして、sin の山を1つだけ使う。
		// 0 と 1 で濃さ 0、真ん中で一番明るい＝ふわっと現れて、ふわっと消える
		const float lifeProgress = light.ageSec / light.lifeSec;
		const float alpha        = light.peakAlpha * sinf(PI * lifeProgress);

		// 左右の揺れ。光る枠と同じ「中心 + 振れ幅 × sin」
		const float x = light.centerX + light.swayAmplitudePx * sinf((2.0f * PI / light.swayCycleSec) * light.ageSec);

		// 色はそのまま、濃さだけ粒ごとに変える
		MATERIAL material{};
		material.Diffuse       = Color(light.color.x, light.color.y, light.color.z, alpha);
		material.TextureEnable = TRUE;
		sprite->ModifyMtrl(material);

		const float scale = light.sizePx / LIGHT_DOT_SIZE_PX;
		sprite->Draw(Vector3(scale, scale, 1.0f), rotation, Vector3(x, light.y, 0.0f));
	}

	// ほかの絵はふつうの重ね方（透明度で混ぜる）で描くので、元に戻しておく
	Renderer::SetBlendState(BS_ALPHABLEND);
}

void FloatingLights::Dispose()
{
	// unique_ptr が消すのは CSprite そのものだけ。中の GPU の画像は Dispose で明示的に手放す
	sprite->Dispose();
}

void FloatingLights::Respawn(Light& light)
{
	light.centerX           = RandomRange(0.0f, static_cast<float>(SCREEN_WIDTH));
	light.y                 = RandomRange(SCREEN_HEIGHT * SPAWN_TOP_RATIO, static_cast<float>(SCREEN_HEIGHT));
	light.riseSpeedPxPerSec = RandomRange(MIN_RISE_SPEED_PX_PER_SEC, MAX_RISE_SPEED_PX_PER_SEC);
	light.swayAmplitudePx   = RandomRange(MIN_SWAY_AMPLITUDE_PX, MAX_SWAY_AMPLITUDE_PX);
	light.swayCycleSec      = RandomRange(MIN_SWAY_CYCLE_SEC, MAX_SWAY_CYCLE_SEC);
	light.sizePx            = RandomRange(MIN_SIZE_PX, MAX_SIZE_PX);
	light.peakAlpha         = RandomRange(MIN_PEAK_ALPHA, MAX_PEAK_ALPHA);
	light.lifeSec           = RandomRange(MIN_LIFE_SEC, MAX_LIFE_SEC);
	light.ageSec            = 0.0f;
	light.color             = LIGHT_COLORS[RandomEngine::tls().uniformInt(0, LIGHT_COLOR_COUNT - 1)];
}
