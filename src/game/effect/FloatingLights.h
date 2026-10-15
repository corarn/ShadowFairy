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

		float m_minRiseSpeedPxPerSec = 0.0f;
		float m_maxRiseSpeedPxPerSec = 0.0f;
		float m_minSwayAmplitudePx   = 0.0f;
		float m_maxSwayAmplitudePx   = 0.0f;
		float m_minSwayCycleSec      = 1.0f;
		float m_maxSwayCycleSec      = 1.0f;
		float m_minSizePx            = 0.0f;
		float m_maxSizePx            = 0.0f;
		float m_minPeakAlpha         = 0.0f;
		float m_maxPeakAlpha         = 0.0f;
		float m_minLifeSec           = 1.0f;
		float m_maxLifeSec           = 1.0f;
	};

	void Init(const Settings& lightSettings);
	void Update(float deltaSeconds);
	void Draw(float opacity = 1.0f);  // opacity は全部の粒に掛ける濃さ（下の絵と一緒に消すとき用）
	void Dispose();

private:
	// 粒1つ。動き方は生まれるときに乱数で決める
	struct Light
	{
		float m_centerX = 0.0f;  // 揺れの中心の横位置（ピクセル）
		float m_y       = 0.0f;

		float m_riseSpeedPxPerSec = 0.0f;
		float m_swayAmplitudePx   = 0.0f;
		float m_swayCycleSec      = 0.0f;
		float m_sizePx            = 0.0f;

		float m_peakAlpha = 0.0f;  // 一生の真ん中で一番明るくなる濃さ

		float m_ageSec  = 0.0f;
		float m_lifeSec = 0.0f;

		Color m_color;
	};

	// GPU に渡す粒1つぶん（floatingLightsVS.hlsl の LightInstance と同じ並び・大きさ）
	struct InstanceData
	{
		float m_centerX;
		float m_centerY;
		float m_sizePx;
		float m_padding;      // 16バイトにそろえるための空き
		Color m_color;        // 色と濃さ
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
