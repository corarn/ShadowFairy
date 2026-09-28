#pragma once
#include <vector>
#include <d3d11.h>
#include <wrl/client.h>
#include "system/CommonTypes.h"
#include "system/CTexture.h"

// 画面に小さな光の粒を漂わせる。ふわっと現れて、漂って、消える。
// 消えたら別の場所で生まれ直すので、粒の数は増えも減りもしない。
// どこに・どんな粒を・何個出すかは Settings で外から渡すので、
// 「背景全体にゆっくり漂う粒」と「羽のまわりで細かくまたたく粒」を同じクラスで作れる。
//
// 描くときは、全部の粒を「インスタンシング」で1回の命令にまとめる。
// 粒ごとの位置・大きさ・色を1つのバッファに書き込み、GPU に「同じ四角形をこの数だけ描いて」と頼む
class FloatingLights
{
public:
	// 粒の出し方。min〜max の範囲から、粒が生まれるたびに乱数で選ぶ
	struct Settings
	{
		int count = 0;

		// 生まれる場所。この楕円の中のどこか（画面のピクセル）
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
	// opacity は全部の粒にまとめて掛ける濃さ。下の絵と一緒に消したいときに使う（1 ならそのまま）
	void Draw(float opacity = 1.0f);
	void Dispose();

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

	// GPU に渡す、粒1つぶんの描く情報。シェーダー（floatingLightsVS.hlsl）の LightInstance と同じ並び・同じ大きさにする
	struct InstanceData
	{
		float centerX;
		float centerY;
		float sizePx;
		float padding;      // 16バイトにそろえるための空き
		Color color;        // 色と濃さ
	};

	Settings settings;

	// 光の点の画像は1枚だけ読み込み、全部の粒で使い回す
	CTexture texture;

	// 粒の数は Settings で決まるので、数を後から決められる vector にした
	std::vector<Light> lights;

	// 毎フレーム、ここに描く情報を並べてから GPU へまとめて送る。毎フレーム作り直さないように持っておく
	std::vector<InstanceData> instances;

	// ---インスタンシング用。借り物の CShader は頂点バッファがある前提なので、自分で持つ---
	Microsoft::WRL::ComPtr<ID3D11VertexShader>       vertexShader;
	Microsoft::WRL::ComPtr<ID3D11PixelShader>        pixelShader;
	Microsoft::WRL::ComPtr<ID3D11Buffer>             instanceBuffer;
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> instanceView;

	// 動き方を乱数で決め直して、生まれたばかりの状態にする
	void Respawn(Light& light);

	// シェーダーと、粒の情報を入れるバッファを作る。Init から呼ぶ
	void CreateGpuResources();
};
