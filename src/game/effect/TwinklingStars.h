//----------------------------------------------------------------------------
//! @file  TwinklingStars.h
//! @brief 広場の空中でまたたく星 TwinklingStars の宣言
//----------------------------------------------------------------------------
#pragma once
#include <vector>                // 値メンバーの型 std::vector
#include "WorldParticles.h"      // 基底クラス WorldParticles

//============================================================================
//! 広場の空中で、その場でまたたく星
//! @detail パッと明るくなってすぐ消え、光るときに少しふくらみます。
//============================================================================
class TwinklingStars : public WorldParticles
{
public:
	//--------------------------------------------------------------
	//! 星の出し方
	//! @detail min〜max の範囲から、星を出すたびにランダムに選びます。
	//--------------------------------------------------------------
	struct Settings
	{
		int m_count = 0;  //!< 星の数

		// 星を出す場所。この円柱の中に出す
		float m_spawnCenterX   = 0.0f;
		float m_spawnCenterZ   = 0.0f;
		float m_spawnRadius    = 0.0f;
		float m_minSpawnHeight = 0.0f;
		float m_maxSpawnHeight = 0.0f;

		float m_minSize        = 0.0f;  //!< 一番光ったときの大きさ
		float m_maxSize        = 0.0f;
		float m_minPeakAlpha   = 0.0f;  //!< 一番光ったときの濃さ
		float m_maxPeakAlpha   = 0.0f;
		float m_minLifeSeconds = 1.0f;  //!< 寿命
		float m_maxLifeSeconds = 1.0f;
	};

	//  星を作り、全部の星を出す
	//! @param [in] starSettings 星の出し方
	void Init(const Settings& starSettings);

private:
	//--------------------------------------------------------------
	//! 星だけで使う値。基底クラスの粒と同じ番号で並べる
	//--------------------------------------------------------------
	struct Motion
	{
		float m_peakSize  = 0.0f;  //!< 一番光ったときの大きさ
		float m_peakAlpha = 0.0f;  //!< 一番光ったときの濃さ
	};

	Settings m_settings;  //!< 星の出し方

	std::vector<Motion> m_motions;  //!< 星ごとの光り方

	//  index 番目を、出たばかりの星にする
	//! @param [in] index 星の番号
	void Respawn(int index) override;

	//  index 番目の明るさと大きさを変える。場所は動かさない
	//! @param [in] index            星の番号
	//! @param [in] deltaTimeSeconds 使わない
	void Move(int index, float deltaTimeSeconds) override;
};
