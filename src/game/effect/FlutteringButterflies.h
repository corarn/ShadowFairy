//----------------------------------------------------------------------------
//! @file  FlutteringButterflies.h
//! @brief 広場をふらふら飛ぶ光る蝶 FlutteringButterflies の宣言
//----------------------------------------------------------------------------
#pragma once
#include <vector>                // 値メンバーの型 std::vector
#include "WorldParticles.h"      // 基底クラス WorldParticles

//============================================================================
//! 広場をふらふら飛ぶ光る蝶
//! @detail 横幅を縮めて羽ばたきながら、向きを少しずつ変えて進み、手すりの外には出ません。
//!         光は画像に描き込み、ふつうに重ねて描きます。加算だと、明るい床の上で白く飛ぶためです。
//============================================================================
class FlutteringButterflies : public WorldParticles
{
public:
	//--------------------------------------------------------------
	//! 蝶の出し方
	//! @detail min〜max の範囲から、蝶を出すたびにランダムに選びます。
	//--------------------------------------------------------------
	struct Settings
	{
		int m_count = 0;  //!< 蝶の数

		// 蝶を出す場所。この円柱の中に出す。飛べる範囲も同じ円の中
		float m_spawnCenterX   = 0.0f;
		float m_spawnCenterZ   = 0.0f;
		float m_spawnRadius    = 0.0f;
		float m_minSpawnHeight = 0.0f;
		float m_maxSpawnHeight = 0.0f;

		float m_minSpeedPerSecond       = 0.0f;  //!< 横に進む速さ
		float m_maxSpeedPerSecond       = 0.0f;
		float m_minTurnRadiansPerSecond = 0.0f;  //!< 向きを変える一番の速さ
		float m_maxTurnRadiansPerSecond = 0.0f;
		float m_minTurnCycleSeconds     = 1.0f;  //!< 右へ曲がり、左へ曲がって戻るまでの時間
		float m_maxTurnCycleSeconds     = 1.0f;
		float m_minFlapCycleSeconds     = 1.0f;  //!< 羽を閉じて開くまでの時間
		float m_maxFlapCycleSeconds     = 1.0f;
		float m_minBobAmplitude         = 0.0f;  //!< 上下に浮き沈みする幅
		float m_maxBobAmplitude         = 0.0f;
		float m_minBobCycleSeconds      = 1.0f;  //!< 上下に1往復する時間
		float m_maxBobCycleSeconds      = 1.0f;
		float m_minSize                 = 0.0f;  //!< 蝶の大きさ
		float m_maxSize                 = 0.0f;
		float m_minPeakAlpha            = 0.0f;  //!< 一番濃いときの濃さ
		float m_maxPeakAlpha            = 0.0f;
		float m_minLifeSeconds          = 1.0f;  //!< 寿命
		float m_maxLifeSeconds          = 1.0f;
	};

	//  蝶を作り、全部の蝶を出す
	//! @param [in] butterflySettings 蝶の出し方
	void Init(const Settings& butterflySettings);

private:
	//--------------------------------------------------------------
	//! 蝶だけで使う値。基底クラスの粒と同じ番号で並べる
	//--------------------------------------------------------------
	struct Motion
	{
		float m_x              = 0.0f;  //!< 地面の上の位置。高さは浮き沈みで決める
		float m_z              = 0.0f;
		float m_baseHeight     = 0.0f;  //!< 浮き沈みの中心の高さ
		float m_headingRadians = 0.0f;  //!< 進む向き。x 軸から z 軸へ回る角度

		float m_speedPerSecond       = 0.0f;  //!< 横に進む速さ
		float m_turnRadiansPerSecond = 0.0f;  //!< 向きを変える一番の速さ
		float m_turnCycleSeconds     = 1.0f;  //!< 右へ曲がり、左へ曲がって戻るまでの時間
		float m_flapCycleSeconds     = 1.0f;  //!< 羽を閉じて開くまでの時間
		float m_bobAmplitude         = 0.0f;  //!< 上下に浮き沈みする幅
		float m_bobCycleSeconds      = 1.0f;  //!< 上下に1往復する時間

		float m_peakAlpha = 0.0f;  //!< 一番濃いときの濃さ
	};

	Settings m_settings;  //!< 蝶の出し方

	std::vector<Motion> m_motions;  //!< 蝶ごとの動き方

	//  index 番目を、出たばかりの蝶にする
	//! @param [in] index 蝶の番号
	void Respawn(int index) override;

	//  index 番目を1フレームぶん進め、羽ばたかせ、傾ける
	//! @param [in] index            蝶の番号
	//! @param [in] deltaTimeSeconds 前のフレームからの経過時間（秒）
	void Move(int index, float deltaTimeSeconds) override;

	//  飛べる円の外に出ていたら、円の中心へ向きを変える
	//! @param [in,out] motion           向きを変える蝶の動き方
	//! @param [in]     deltaTimeSeconds 前のフレームからの経過時間（秒）
	void SteerInsideArena(Motion& motion, float deltaTimeSeconds) const;
};
