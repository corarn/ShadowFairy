//----------------------------------------------------------------------------
//! @file  FloatingLights.h
//! @brief 画面の中に光の粒を漂わせるクラス FloatingLights の宣言
//----------------------------------------------------------------------------
#pragma once
#include <vector>                  // 値メンバーの型 std::vector
#include <d3d11.h>                 // 値メンバーの型 ID3D11VertexShader など
#include <wrl/client.h>            // 値メンバーの型 Microsoft::WRL::ComPtr
#include "system/CommonTypes.h"    // 値メンバーの型 Color
#include "system/CTexture.h"       // 値メンバーの型 CTexture

//============================================================================
//! 画面の中（ピクセルの座標）に光の粒を漂わせるクラス
//! @detail 消えた粒は別の場所で出し直すため、粒の数は変わりません。
//!         出し方は Settings で指定するため、背景の粒も羽のまわりの粒も同じクラスで作れます。
//!         全部の粒を、インスタンシングで1回の命令にまとめて描きます。
//============================================================================
class FloatingLights
{
public:
	//--------------------------------------------------------------
	//! 粒の出し方
	//! @detail min〜max の範囲から、粒を出すたびにランダムに選びます。
	//--------------------------------------------------------------
	struct Settings
	{
		int m_count = 0;    //!< 粒の数

		//! 粒を出す楕円の、真ん中の X（ピクセル）。この楕円の中に出す
		float m_spawnCenterX = 0.0f;
		float m_spawnCenterY = 0.0f;    //!< 楕円の真ん中の Y（ピクセル）
		float m_spawnRadiusX = 0.0f;    //!< 楕円の横の半径（ピクセル）
		float m_spawnRadiusY = 0.0f;    //!< 楕円の縦の半径（ピクセル）

		float m_minRiseSpeedPixelsPerSecond = 0.0f;    //!< 上る速さ（ピクセル毎秒）
		float m_maxRiseSpeedPixelsPerSecond = 0.0f;
		float m_minSwayAmplitudePixels      = 0.0f;    //!< 左右に揺れる幅（ピクセル）
		float m_maxSwayAmplitudePixels      = 0.0f;
		float m_minSwayCycleSeconds         = 1.0f;    //!< 左右に1往復する時間（秒）
		float m_maxSwayCycleSeconds         = 1.0f;
		float m_minSizePixels               = 0.0f;    //!< 粒の大きさ。四角形の1辺（ピクセル）
		float m_maxSizePixels               = 0.0f;
		float m_minPeakAlpha                = 0.0f;    //!< 一番明るいときの濃さ
		float m_maxPeakAlpha                = 0.0f;
		float m_minLifeSeconds              = 1.0f;    //!< 寿命（秒）
		float m_maxLifeSeconds              = 1.0f;
	};

	//--------------------------------------------------------------
	//! @name 初期化と後片付け
	//--------------------------------------------------------------
	//!@{

	//  粒と GPU に送る準備を作り、全部の粒を出す
	//! @param [in] lightSettings 粒の出し方
	void Init(const Settings& lightSettings);

	//!@}
	//--------------------------------------------------------------
	//! @name 更新と描画
	//--------------------------------------------------------------
	//!@{

	//  全部の粒を上らせ、寿命が来た粒を出し直す
	//! @param [in] deltaTimeSeconds 前のフレームからの経過時間（秒）
	void Update(float deltaTimeSeconds);

	//  全部の粒を、インスタンシングで1回の命令にまとめて描く
	//! @param [in] opacity 全部の粒に掛ける濃さ。下の絵と一緒に消すときに使う
	void Draw(float opacity = 1.0f);

	//!@}
	//--------------------------------------------------------------
	//! @name 初期化と後片付け
	//--------------------------------------------------------------
	//!@{

	//  GPU に作ったものを手放す
	void Dispose();

	//!@}

private:
	//--------------------------------------------------------------
	//! 粒1つ。動き方は、出すときにランダムに決める
	//--------------------------------------------------------------
	struct Light
	{
		float m_centerX = 0.0f;    //!< 左右の揺れの中心（ピクセル）
		float m_y       = 0.0f;    //!< 縦の位置（ピクセル）

		float m_riseSpeedPixelsPerSecond = 0.0f;    //!< 上る速さ（ピクセル毎秒）
		float m_swayAmplitudePixels      = 0.0f;    //!< 左右に揺れる幅（ピクセル）
		float m_swayCycleSeconds         = 0.0f;    //!< 左右に1往復する時間（秒）
		float m_sizePixels               = 0.0f;    //!< 粒の大きさ。四角形の1辺（ピクセル）

		float m_peakAlpha = 0.0f;    //!< 寿命の真ん中で一番明るくなるときの濃さ

		float m_ageSeconds  = 0.0f;    //!< 出てからの時間（秒）
		float m_lifeSeconds = 0.0f;    //!< 寿命（秒）

		Color m_color;    //!< 粒の色
	};

	//--------------------------------------------------------------
	//! GPU に送る粒1つぶんの値
	//! @detail floatingLightsVS.hlsl の LightInstance と同じ並び・大きさです。
	//--------------------------------------------------------------
	struct InstanceData
	{
		float m_centerX;       //!< 中心の X（ピクセル）
		float m_centerY;       //!< 中心の Y（ピクセル）
		float m_sizePixels;    //!< 粒の大きさ。四角形の1辺（ピクセル）
		float m_padding;       //!< 16 バイトにそろえるための空き
		Color m_color;         //!< 色と濃さ
	};

	//--------------------------------------------------------------
	//! @name 粒と画像
	//--------------------------------------------------------------
	//!@{

	Settings m_settings;    //!< 粒の出し方

	CTexture m_texture;    //!< 光の点の画像。1枚を全部の粒で使う

	std::vector<Light> m_lights;              //!< 全部の粒。数は Settings で決まるため vector にする
	std::vector<InstanceData> m_instances;    //!< 毎フレーム作り直さないよう、持っておく

	//!@}
	//--------------------------------------------------------------
	//! @name 所有する Direct3D のリソース
	//--------------------------------------------------------------
	//!@{

	//! インスタンシングで描く頂点シェーダー
	//! CShader では頂点バッファを使う前提なので、シェーダーとバッファは自分で持つ
	Microsoft::WRL::ComPtr<ID3D11VertexShader>       m_vertexShader;
	Microsoft::WRL::ComPtr<ID3D11PixelShader>        m_pixelShader;       //!< インスタンシングで描くピクセルシェーダー
	Microsoft::WRL::ComPtr<ID3D11Buffer>             m_instanceBuffer;    //!< 全部の粒の値を入れて GPU に送るバッファ
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_instanceView;      //!< シェーダーから m_instanceBuffer を読むためのビュー

	//!@}
	//--------------------------------------------------------------
	//! @name 内部処理
	//--------------------------------------------------------------
	//!@{

	//  ランダムに決め直して、出たばかりの粒に戻す
	//! @param [in,out] light 出し直す粒
	void Respawn(Light& light);

	//  シェーダーとバッファを作る
	void CreateGpuResources();

	//!@}
};
