#pragma once

// DebugWindow のつまみで動かす数字。最初の値は、つまみを作る前の定数と同じ
struct DebugValues
{
	float m_cameraMinDistance      = 10.0f;  // FollowCamera::Update：いちばん寄ったときの距離
	float m_cameraMaxDistance      = 30.0f;  // FollowCamera::Update：いちばん引いたときの距離
	float m_cameraElevationDegrees = 35.0f;  // FollowCamera::Update：真上から測る（見下ろし角 = 90 - これ）
};

// 遊びながら数字を決めるための ImGui のウィンドウ。毎フレーム呼ぶのは先生の DebugUI::Render
class DebugWindow
{
public:
	static void Register();                 // PlayScene::Init で呼ぶ。2回目からは何もしない
	static const DebugValues& GetValues();  // 読むだけ。書き換えるのは Draw のつまみだけ

private:
	static void Draw();

	static bool        m_isRegistered;  // DebugUI には登録を消す関数がないので、2回登録しないための印
	static DebugValues m_values;
};
