#include "FloatingLights.h"
#include "system/renderer.h"
#include "system/RandomEngine.h"
#include <cmath>                    // sinf / cosf / sqrtf を使うため

namespace
{
	constexpr const char* LIGHT_DOT_PATH = "assets/texture/effect/light_dot.png";

	// 光の点の画像の大きさ。粒の大きさは、これを拡大率で縮めて決める
	constexpr int LIGHT_DOT_SIZE_PX = 64;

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

void FloatingLights::Init(const Settings& lightSettings)
{
	settings = lightSettings;
	sprite   = std::make_unique<CSprite>(LIGHT_DOT_SIZE_PX, LIGHT_DOT_SIZE_PX, LIGHT_DOT_PATH);
	lights.resize(settings.count);

	for (Light& light : lights)
	{
		Respawn(light);

		// 全部の粒が同じ瞬間に生まれると、そろって現れてそろって消えてしまう。
		// 最初だけ、年齢をばらばらにしておく
		light.ageSec = RandomRange(0.0f, light.lifeSec);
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

void FloatingLights::Draw(float opacity)
{
	// 加算合成にする。重なった所ほど明るくなり、光っているように見える
	Renderer::SetBlendState(BS_ADDITIVE);

	const Vector3 rotation(0.0f, 0.0f, 0.0f);

	for (const Light& light : lights)
	{
		// 生まれてから消えるまでを 0〜1 にして、sin の山を1つだけ使う。
		// 0 と 1 で濃さ 0、真ん中で一番明るい＝ふわっと現れて、ふわっと消える
		const float lifeProgress = light.ageSec / light.lifeSec;
		const float alpha        = light.peakAlpha * sinf(PI * lifeProgress) * opacity;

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
	// 楕円の中に、むらなく散らばるように場所を選ぶ。
	// 半径をそのまま乱数にすると中心に集まりすぎるので、平方根をとって外側を増やす
	const float angleRad    = RandomRange(0.0f, 2.0f * PI);
	const float radiusRatio = sqrtf(RandomRange(0.0f, 1.0f));
	light.centerX = settings.spawnCenterX + settings.spawnRadiusX * radiusRatio * cosf(angleRad);
	light.y       = settings.spawnCenterY + settings.spawnRadiusY * radiusRatio * sinf(angleRad);

	light.riseSpeedPxPerSec = RandomRange(settings.minRiseSpeedPxPerSec, settings.maxRiseSpeedPxPerSec);
	light.swayAmplitudePx   = RandomRange(settings.minSwayAmplitudePx, settings.maxSwayAmplitudePx);
	light.swayCycleSec      = RandomRange(settings.minSwayCycleSec, settings.maxSwayCycleSec);
	light.sizePx            = RandomRange(settings.minSizePx, settings.maxSizePx);
	light.peakAlpha         = RandomRange(settings.minPeakAlpha, settings.maxPeakAlpha);
	light.lifeSec           = RandomRange(settings.minLifeSec, settings.maxLifeSec);
	light.ageSec            = 0.0f;
	light.color             = LIGHT_COLORS[RandomEngine::tls().uniformInt(0, LIGHT_COLOR_COUNT - 1)];
}
