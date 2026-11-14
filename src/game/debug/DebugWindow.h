#pragma once
#include <cstdint>

// DebugWindow のつまみで動かす数字。最初の値は、つまみで遊んで決めた数字
struct DebugValues
{
	float m_cameraMinDistance       = 14.7f;  // FollowCamera::Update：いちばん寄ったときの距離
	float m_cameraMaxDistance       = 22.9f;  // FollowCamera::Update：いちばん引いたときの距離
	float m_cameraElevationDegrees  = 38.7f;  // FollowCamera::Update：真上から測る（見下ろし角 = 90 - これ）
	float m_cameraSpringConstant    = 8.8f;   // FollowCamera::Update：回る速さ（ばねの強さ）。4倍にすると追いつく時間が半分
	bool  m_isCameraRotationEnabled = true;   // FollowCamera::Update：false だと今の向きで止まる

	int   m_enemyHitStopMilliseconds     = 50;     // Enemy::UpdateRingHit：当たった敵が止まる時間（倒した一撃はこの2倍）
	int   m_enemyHitFlashMilliseconds    = 100;    // Enemy::UpdateRingHit：白く光る時間
	float m_enemyKnockbackSpeedPerSecond = 16.0f;  // Enemy::UpdateRingHit：倒した瞬間に飛ぶ速さ
	float m_enemyKnockbackDecayPerSecond = 7.0f;   // Enemy::UpdateKnockback：勢いを減らす強さ。大きいほど早く止まる
	bool  m_isEnemyAiEnabled             = true;   // Enemy::Update：false だとカカシ（動かず攻撃もせず、プレイヤーのほうを向くだけ）
};

// 遊びながら数字を決めるための ImGui のウィンドウ。毎フレーム呼ぶのは先生の DebugUI::Render
class DebugWindow
{
public:
	static void Register();                              // PlayScene::Init で呼ぶ。2回目からは何もしない
	static const DebugValues& GetValues();               // 読むだけ。書き換えるのは Draw のつまみだけ
	static void SetLoadTime(uint64_t loadMicroseconds);  // PlayScene::Init が、測ったロード時間を渡す

private:
	static void Draw();

	static bool        m_isRegistered;      // DebugUI には登録を消す関数がないので、2回登録しないための印
	static DebugValues m_values;
	static bool        m_isVisible;         // F1 で切り替える
	static uint64_t    m_loadMicroseconds;  // 表示するだけ。つまみではないので DebugValues に入れない
};
