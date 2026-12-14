//----------------------------------------------------------------------------
//! @file  DebugWindow.h
//! @brief 遊びながら数字を決めるためのウィンドウ DebugWindow の宣言
//----------------------------------------------------------------------------
#pragma once

#include <cstdint>    // 値メンバーの型 uint64_t

//--------------------------------------------------------------
//! DebugWindow のつまみで動かす数字
//! @detail 最初の値は、つまみを動かして遊び、決めた数字です。
//--------------------------------------------------------------
struct DebugValues
{
	//--------------------------------------------------------------
	//! @name カメラ（FollowCamera::Update で読む）
	//--------------------------------------------------------------
	//!@{

	float m_cameraMinDistance       = 14.7f;  //!< 一番寄ったときの距離（メートル）
	float m_cameraMaxDistance       = 22.9f;  //!< 一番引いたときの距離（メートル）

	//! 真上から測った角度（度）。見下ろす角度は 90 からこの値を引いた角度
	float m_cameraElevationDegrees  = 38.7f;

	//! 回る速さ（ばねの強さ）。4倍にすると、追いつくまでの時間が半分になる
	float m_cameraSpringConstant    = 8.8f;

	bool  m_isCameraRotationEnabled = true;   //!< false なら、今の向きで止める

	//!@}
	//--------------------------------------------------------------
	//! @name 敵（Enemy で読む）
	//--------------------------------------------------------------
	//!@{

	//! リングが当たった敵が止まる時間（ミリ秒）。倒した一撃では、この2倍止まる
	int   m_enemyHitStopMilliseconds     = 50;

	//! リングが当たった敵が白く光る時間（ミリ秒）
	int   m_enemyHitFlashMilliseconds    = 100;

	//! 倒した瞬間に敵が飛ぶ速さ（メートル毎秒）
	float m_enemyKnockbackSpeedPerSecond = 16.0f;

	//! 飛ぶ勢いを減らす強さ（1秒あたり）。大きいほど早く止まる
	float m_enemyKnockbackDecayPerSecond = 7.0f;

	//! false なら、敵は動かず攻撃もせず、プレイヤーのほうを向くだけになる
	bool  m_isEnemyAiEnabled             = true;

	//!@}
};

//============================================================================
//! 遊びながら数字を決めるための ImGui のウィンドウ
//! @detail 中身は static だけで、PlayScene が作り直されても値が残ります。
//!         毎フレームの描画は、DebugUI に登録した Draw の中で行います。
//============================================================================
class DebugWindow
{
public:
	//  DebugUI に Draw を登録する。2回目からは何もしない
	static void Register();

	//  つまみの数字の取り出し
	//! @return 読むだけの数字。書き換えるのは Draw のつまみだけ
	static const DebugValues& GetValues();

	//  ウィンドウに出すロード時間を入れる
	//! @param [in] loadMicroseconds タイトルからゲームまでのロードにかかった時間（マイクロ秒）
	static void SetLoadTime(uint64_t loadMicroseconds);

private:
	//  ウィンドウの描画。F1 キーで見せる・隠すを切り替える
	static void Draw();

	//! Register 済みなら true。DebugUI には登録を消す関数がないため、2回登録しないための印
	static bool        m_isRegistered;

	static DebugValues m_values;            //!< つまみで動かす数字
	static bool        m_isVisible;         //!< F1 キーで切り替える

	//! 表示するだけの時間（マイクロ秒）。つまみではないため DebugValues に入れない
	static uint64_t    m_loadMicroseconds;
};
