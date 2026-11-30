#pragma once
#include <vector>
#include <d3d11.h>
#include <wrl/client.h>
#include "system/CommonTypes.h"
#include "system/CTexture.h"

// 光の粒を広場（世界の座標・メートル）に浮かべる。画面のピクセルで持つ FloatingLights と違い、景色と一緒に回る
// 消えたら別の場所で生まれ直すので、数は変わらない。出し方は Settings で渡す（FloatingLights と同じ形）
// カメラは知らない。粒をカメラに向けるためのビュー行列は、シーンが Draw に渡す
// 全部の粒をインスタンシングで1回の命令にまとめて描く
class WorldFloatingLights
{
public:
	// 粒の出し方。min〜max から、生まれるたびに乱数で選ぶ
	struct Settings
	{
		int m_count = 0;

		// 生まれる場所（この円柱の中）
		float m_spawnCenterX   = 0.0f;
		float m_spawnCenterZ   = 0.0f;
		float m_spawnRadius    = 0.0f;
		float m_minSpawnHeight = 0.0f;
		float m_maxSpawnHeight = 0.0f;

		float m_minRiseSpeedPerSecond = 0.0f;  // マイナスなら下がる
		float m_maxRiseSpeedPerSecond = 0.0f;
		float m_minSwayAmplitude      = 0.0f;
		float m_maxSwayAmplitude      = 0.0f;
		float m_minSwayCycleSeconds   = 1.0f;
		float m_maxSwayCycleSeconds   = 1.0f;
		float m_minSize               = 0.0f;
		float m_maxSize               = 0.0f;
		float m_minPeakAlpha          = 0.0f;
		float m_maxPeakAlpha          = 0.0f;
		float m_minLifeSeconds        = 1.0f;
		float m_maxLifeSeconds        = 1.0f;
	};

	void Init(const Settings& lightSettings);
	void Update(float deltaTimeSeconds);
	void Draw(const Matrix4x4& viewMatrix);  // 建物に隠れるよう、3D の物を描いて深さが決まった後に呼ぶ
	void Dispose();

private:
	// 粒1つ。動き方は生まれるときに乱数で決める
	struct Light
	{
		Vector3 m_swayCenter    = Vector3(0.0f, 0.0f, 0.0f);  // 揺れの中心。上がっていく
		Vector3 m_swayDirection = Vector3(1.0f, 0.0f, 0.0f);  // 揺れる向き（地面に平行・長さ1）

		float m_riseSpeedPerSecond = 0.0f;
		float m_swayAmplitude      = 0.0f;
		float m_swayCycleSeconds   = 0.0f;
		float m_size               = 0.0f;

		float m_peakAlpha = 0.0f;  // 一生の真ん中で一番明るくなる濃さ

		float m_ageSeconds  = 0.0f;
		float m_lifeSeconds = 0.0f;

		Color m_color = Color(1.0f, 1.0f, 1.0f, 1.0f);
	};

	// GPU に渡す粒1つぶん（worldFloatingLightsVS.hlsl の LightInstance と同じ並び・32バイト）
	struct InstanceData
	{
		Vector3 m_center = Vector3(0.0f, 0.0f, 0.0f);
		float   m_size   = 0.0f;                           // 四角の一辺
		Color   m_color  = Color(1.0f, 1.0f, 1.0f, 1.0f);  // 色と濃さ
	};

	Settings m_settings;

	CTexture m_texture;  // FloatingLights と同じ光の点の画像

	std::vector<Light> m_lights;            // 数は Settings で決まるので vector
	std::vector<InstanceData> m_instances;  // 毎フレーム作り直さないよう持っておく

	// インスタンシング用（借り物の CShader は頂点バッファがある前提なので自分で持つ）
	Microsoft::WRL::ComPtr<ID3D11VertexShader>       m_vertexShader;
	Microsoft::WRL::ComPtr<ID3D11PixelShader>        m_pixelShader;
	Microsoft::WRL::ComPtr<ID3D11Buffer>             m_instanceBuffer;
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_instanceView;

	// 深さは比べるが書かない（書くと、手前の粒の透明なすみが奥の粒を四角く消す）
	Microsoft::WRL::ComPtr<ID3D11DepthStencilState> m_depthTestOnlyState;

	void Respawn(Light& light);  // 乱数で決め直して生まれたばかりに戻す
	void CreateGpuResources();
};
