//----------------------------------------------------------------------------
//! @file  WorldFloatingLights.h
//! @brief 広場を漂う丸い光の点 WorldFloatingLights の宣言
//----------------------------------------------------------------------------
#pragma once
#include <vector>              // 値メンバーの型 std::vector
#include "WorldParticles.h"    // 基底クラス WorldParticles

//============================================================================
//! 広場を漂う丸い光の点
//! @detail ゆっくり上がりながら横に揺れ、ふわっと現れて、ふわっと消えます。
//!         動き方はタイトルの FloatingLights（画面のピクセル）と同じで、単位だけをメートルにしています。
//============================================================================
class WorldFloatingLights : public WorldParticles
{
public:
	//--------------------------------------------------------------
	//! 光の点の出し方
	//! @detail min〜max の範囲から、光の点を出すたびにランダムに選びます。
	//--------------------------------------------------------------
	struct Settings
	{
		int m_count = 0;    //!< 光の点の数

		//! 光の点を出す円柱の、真ん中の X（メートル）。この円柱の中に出す
		float m_spawnCenterX   = 0.0f;
		float m_spawnCenterZ   = 0.0f;    //!< 円柱の真ん中の Z（メートル）
		float m_spawnRadius    = 0.0f;    //!< 円柱の半径（メートル）
		float m_minSpawnHeight = 0.0f;    //!< 出す高さの下限（メートル）
		float m_maxSpawnHeight = 0.0f;    //!< 出す高さの上限（メートル）

		float m_minRiseSpeedPerSecond = 0.0f;    //!< 上がる速さ（メートル毎秒）。マイナスなら下がる
		float m_maxRiseSpeedPerSecond = 0.0f;
		float m_minSwayAmplitude      = 0.0f;    //!< 横に揺れる幅（メートル）
		float m_maxSwayAmplitude      = 0.0f;
		float m_minSwayCycleSeconds   = 1.0f;    //!< 横に1往復する時間（秒）
		float m_maxSwayCycleSeconds   = 1.0f;
		float m_minSize               = 0.0f;    //!< 光の点の大きさ。四角形の1辺（メートル）
		float m_maxSize               = 0.0f;
		float m_minPeakAlpha          = 0.0f;    //!< 一番明るいときの濃さ
		float m_maxPeakAlpha          = 0.0f;
		float m_minLifeSeconds        = 1.0f;    //!< 寿命（秒）
		float m_maxLifeSeconds        = 1.0f;
	};

	//--------------------------------------------------------------
	//! @name 初期化
	//--------------------------------------------------------------
	//!@{

	//  光の点を作り、全部の光の点を出す
	//! @param [in] lightSettings 光の点の出し方
	void Init(const Settings& lightSettings);

	//!@}

private:
	//--------------------------------------------------------------
	//! 光の点だけで使う値。基底クラスの粒と同じ番号で並べる
	//--------------------------------------------------------------
	struct Motion
	{
		Vector3 m_swayCenter    = Vector3(0.0f, 0.0f, 0.0f);    //!< 揺れの中心。上がっていく
		Vector3 m_swayDirection = Vector3(1.0f, 0.0f, 0.0f);    //!< 揺れる向き。地面に平行で、長さ 1

		float m_riseSpeedPerSecond = 0.0f;    //!< 上がる速さ（メートル毎秒）
		float m_swayAmplitude      = 0.0f;    //!< 横に揺れる幅（メートル）
		float m_swayCycleSeconds   = 1.0f;    //!< 横に1往復する時間（秒）

		float m_peakAlpha = 0.0f;    //!< 寿命の真ん中で一番明るくなるときの濃さ
	};

	//--------------------------------------------------------------
	//! @name 状態値
	//--------------------------------------------------------------
	//!@{

	Settings m_settings;    //!< 光の点の出し方

	std::vector<Motion> m_motions;    //!< 光の点ごとの動き方

	//!@}
	//--------------------------------------------------------------
	//! @name WorldParticles の継承関数
	//--------------------------------------------------------------
	//!@{

	//  index 番目を、出たばかりの光の点にする
	//! @param [in] index 光の点の番号
	void Respawn(int index) override;

	//  index 番目を1フレームぶん上げ、揺らし、濃さを変える
	//! @param [in] index            光の点の番号
	//! @param [in] deltaTimeSeconds 前のフレームからの経過時間（秒）
	void Move(int index, float deltaTimeSeconds) override;

	//!@}
};
