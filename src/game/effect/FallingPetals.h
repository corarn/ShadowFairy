//----------------------------------------------------------------------------
//! @file  FallingPetals.h
//! @brief 広場の上から落ちてくる花びら FallingPetals の宣言
//----------------------------------------------------------------------------
#pragma once
#include <vector>              // 値メンバーの型 std::vector
#include "WorldParticles.h"    // 基底クラス WorldParticles

//============================================================================
//! 広場の上から落ちてくる花びら
//! @detail 横に揺れながら、くるくる回り、ひらひら裏返ります。
//!         光ではないため、明るい床の上でも色が白く飛ばないよう、ふつうに重ねて描きます。
//============================================================================
class FallingPetals : public WorldParticles
{
public:
	//--------------------------------------------------------------
	//! 花びらの出し方
	//! @detail min〜max の範囲から、花びらを出すたびにランダムに選びます。
	//--------------------------------------------------------------
	struct Settings
	{
		int m_count = 0;    //!< 花びらの数

		//! 花びらを出す円柱の、真ん中の X（メートル）。この円柱の中に出す
		float m_spawnCenterX   = 0.0f;
		float m_spawnCenterZ   = 0.0f;    //!< 円柱の真ん中の Z（メートル）
		float m_spawnRadius    = 0.0f;    //!< 円柱の半径（メートル）
		float m_minSpawnHeight = 0.0f;    //!< 出す高さの下限（メートル）
		float m_maxSpawnHeight = 0.0f;    //!< 出す高さの上限（メートル）

		float m_minFallSpeedPerSecond   = 0.0f;    //!< 落ちる速さ（メートル毎秒）
		float m_maxFallSpeedPerSecond   = 0.0f;
		float m_minSwayAmplitude        = 0.0f;    //!< 横に揺れる幅（メートル）
		float m_maxSwayAmplitude        = 0.0f;
		float m_minSwayCycleSeconds     = 1.0f;    //!< 横に1往復する時間（秒）
		float m_maxSwayCycleSeconds     = 1.0f;
		float m_minSpinRadiansPerSecond = 0.0f;    //!< 回る速さ（ラジアン毎秒）。右回りか左回りかはランダムに決める
		float m_maxSpinRadiansPerSecond = 0.0f;
		float m_minFlipCycleSeconds     = 1.0f;    //!< 裏返って元に戻るまでの時間（秒）
		float m_maxFlipCycleSeconds     = 1.0f;
		float m_minSize                 = 0.0f;    //!< 花びらの大きさ。四角形の1辺（メートル）
		float m_maxSize                 = 0.0f;
		float m_minPeakAlpha            = 0.0f;    //!< 一番濃いときの濃さ
		float m_maxPeakAlpha            = 0.0f;

		//! 寿命（秒）。床に着く前に消えるよう、Respawn で短くすることがある
		float m_minLifeSeconds          = 1.0f;
		float m_maxLifeSeconds          = 1.0f;
	};

	//--------------------------------------------------------------
	//! @name 初期化
	//--------------------------------------------------------------
	//!@{

	//  花びらを作り、全部の花びらを出す
	//! @param [in] petalSettings 花びらの出し方
	void Init(const Settings& petalSettings);

	//!@}

private:
	//--------------------------------------------------------------
	//! 花びらだけで使う値。基底クラスの粒と同じ番号で並べる
	//--------------------------------------------------------------
	struct Motion
	{
		Vector3 m_swayCenter    = Vector3(0.0f, 0.0f, 0.0f);    //!< 揺れの中心。落ちていく
		Vector3 m_swayDirection = Vector3(1.0f, 0.0f, 0.0f);    //!< 揺れる向き。地面に平行で、長さ 1

		float m_fallSpeedPerSecond   = 0.0f;    //!< 落ちる速さ（メートル毎秒）
		float m_swayAmplitude        = 0.0f;    //!< 横に揺れる幅（メートル）
		float m_swayCycleSeconds     = 1.0f;    //!< 横に1往復する時間（秒）
		float m_spinRadiansPerSecond = 0.0f;    //!< 回る速さ（ラジアン毎秒）。マイナスなら逆回り
		float m_flipCycleSeconds     = 1.0f;    //!< 裏返って元に戻るまでの時間（秒）

		float m_peakAlpha = 0.0f;    //!< 一番濃いときの濃さ
	};

	//--------------------------------------------------------------
	//! @name 状態値
	//--------------------------------------------------------------
	//!@{

	Settings m_settings;    //!< 花びらの出し方

	std::vector<Motion> m_motions;    //!< 花びらごとの動き方

	//!@}
	//--------------------------------------------------------------
	//! @name WorldParticles の継承関数
	//--------------------------------------------------------------
	//!@{

	//  index 番目を、出たばかりの花びらにする
	//! @param [in] index 花びらの番号
	void Respawn(int index) override;

	//  index 番目を1フレームぶん落とし、揺らし、回し、裏返す
	//! @param [in] index            花びらの番号
	//! @param [in] deltaTimeSeconds 前のフレームからの経過時間（秒）
	void Move(int index, float deltaTimeSeconds) override;

	//!@}
};
