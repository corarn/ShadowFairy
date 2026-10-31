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
		int m_count = 0;

		// 生まれる場所（この楕円の中、画面のピクセル）
		float m_spawnCenterX = 0.0f;
		float m_spawnCenterY = 0.0f;
		float m_spawnRadiusX = 0.0f;
		float m_spawnRadiusY = 0.0f;

		float m_minRiseSpeedPixelsPerSecond = 0.0f;
		float m_maxRiseSpeedPixelsPerSecond = 0.0f;
		float m_minSwayAmplitudePixels      = 0.0f;
		float m_maxSwayAmplitudePixels      = 0.0f;
		float m_minSwayCycleSeconds         = 1.0f;
		float m_maxSwayCycleSeconds         = 1.0f;
		float m_minSizePixels               = 0.0f;
		float m_maxSizePixels               = 0.0f;
		float m_minPeakAlpha                = 0.0f;
		float m_maxPeakAlpha                = 0.0f;
		float m_minLifeSeconds              = 1.0f;
		float m_maxLifeSeconds              = 1.0f;
	};

	void Init(const Settings& lightSettings);
	void Update(float deltaTimeSeconds);
	void Draw(float opacity = 1.0f);  // opacity は全部の粒に掛ける濃さ（下の絵と一緒に消すとき用）
	void Dispose();

private:
	// 粒1つ。動き方は生まれるときに乱数で決める
	struct Light
	{
		float m_centerX = 0.0f;  // 揺れの中心の横位置（ピクセル）
		float m_y       = 0.0f;

		float m_riseSpeedPixelsPerSecond = 0.0f;
		float m_swayAmplitudePixels      = 0.0f;
		float m_swayCycleSeconds         = 0.0f;
		float m_sizePixels               = 0.0f;

		float m_peakAlpha = 0.0f;  // 一生の真ん中で一番明るくなる濃さ

		float m_ageSeconds  = 0.0f;
		float m_lifeSeconds = 0.0f;

		Color m_color;
	};

	// GPU に渡す粒1つぶん（floatingLightsVS.hlsl の LightInstance と同じ並び・大きさ）
	struct InstanceData
	{
		float m_centerX;
		float m_centerY;
		float m_sizePixels;
		float m_padding;  // 16バイトにそろえるための空き
		Color m_color;    // 色と濃さ
	};

	Settings m_settings;

	CTexture m_texture;  // 光の点の画像1枚を全部の粒で使い回す

	std::vector<Light> m_lights;            // 数は Settings で決まるので vector
	std::vector<InstanceData> m_instances;  // 毎フレーム作り直さないよう持っておく

	// インスタンシング用（借り物の CShader は頂点バッファがある前提なので自分で持つ）
	Microsoft::WRL::ComPtr<ID3D11VertexShader>       m_vertexShader;
	Microsoft::WRL::ComPtr<ID3D11PixelShader>        m_pixelShader;
	Microsoft::WRL::ComPtr<ID3D11Buffer>             m_instanceBuffer;
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_instanceView;

	void Respawn(Light& light);  // 乱数で決め直して生まれたばかりに戻す
	void CreateGpuResources();
};
