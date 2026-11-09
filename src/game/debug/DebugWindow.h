#pragma once

// 遊びながら数字を決めるための ImGui のウィンドウ。毎フレーム呼ぶのは先生の DebugUI::Render
class DebugWindow
{
public:
	static void Register();  // PlayScene::Init で呼ぶ。2回目からは何もしない

private:
	static void Draw();

	static bool m_isRegistered;  // DebugUI には登録を消す関数がないので、2回登録しないための印
};
