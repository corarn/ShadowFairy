#pragma once
#include <vector>
#include <d3d11.h>
#include <wrl/client.h>
#include "system/CommonTypes.h"
#include "system/CTexture.h"

// 光の粒を漂わせる。消えたら別の場所で生まれ直すので、数は変わらない
// 出し方は Settings で渡すので、背景の粒も羽のまわりの粒も同じクラスで作れる
// 全部の粒をインスタンシングで1回の命令にまとめて描く
class FloatingLights
{
public:
	// 粒の出し方。min〜max から、生まれるたびに乱数で選ぶ
	struct Settings
	{
		int count = 0;

		// 生まれる場所（この楕円の中、画面のピクセル）
		float spawnCenterX = 0.0f;
		float spawnCenterY = 0.0f;
		float spawnRadiusX = 0.0f;
		float spawnRadiusY = 0.0f;

		float minRiseSpeedPxPerSec = 0.0f;
		float maxRiseSpeedPxPerSec = 0.0f;
		float minSwayAmplitudePx   = 0.0f;
		float maxSwayAmplitudePx   = 0.0f;
		float minSwayCycleSec      = 1.0f;
		float maxSwayCycleSec      = 1.0f;
		float minSizePx            = 0.0f;
		float maxSizePx            = 0.0f;
		float minPeakAlpha         = 0.0f;
		float maxPeakAlpha         = 0.0f;
		float minLifeSec           = 1.0f;
		float maxLifeSec           = 1.0f;
	};

	void Init(const Settings& lightSettings);
	void Update(float deltaSeconds);
	void Draw(float opacity = 1.0f);  // opacity は全部の粒に掛ける濃さ（下の絵と一緒に消すとき用）
	void Dispose();

private:
	// 粒1つ。動き方は生まれるときに乱数で決める
	struct Light
	{
		float centerX = 0.0f;  // 揺れの中心の横位置（ピクセル）
		float y       = 0.0f;

		float riseSpeedPxPerSec = 0.0f;
		float swayAmplitudePx   = 0.0f;
		float swayCycleSec      = 0.0f;
		float sizePx            = 0.0f;

		float peakAlpha = 0.0f;  // 一生の真ん中で一番明るくなる濃さ

		float ageSec  = 0.0f;
		float lifeSec = 0.0f;

		Color color;
	};

	// GPU に渡す粒1つぶん（floatingLightsVS.hlsl の LightInstance と同じ並び・大きさ）
	struct InstanceData
	{
		float centerX;
		float centerY;
		float sizePx;
		float padding;      // 16バイトにそろえるための空き
		Color color;        // 色と濃さ
	};

	Settings settings;

	CTexture texture;  // 光の点の画像1枚を全部の粒で使い回す

	std::vector<Light> lights;           // 数は Settings で決まるので vector
	std::vector<InstanceData> instances;  // 毎フレーム作り直さないよう持っておく

	// インスタンシング用（借り物の CShader は頂点バッファがある前提なので自分で持つ）
	Microsoft::WRL::ComPtr<ID3D11VertexShader>       vertexShader;
	Microsoft::WRL::ComPtr<ID3D11PixelShader>        pixelShader;
	Microsoft::WRL::ComPtr<ID3D11Buffer>             instanceBuffer;
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> instanceView;

	void Respawn(Light& light);  // 乱数で決め直して生まれたばかりに戻す
	void CreateGpuResources();
};
