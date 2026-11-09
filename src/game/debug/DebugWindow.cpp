#include "DebugWindow.h"
#include "system/DebugUI.h"

// static メンバーの実体（クラスの中は宣言だけ）
bool DebugWindow::m_isRegistered = false;

void DebugWindow::Register()
{
	if (m_isRegistered)
	{
		return;
	}

	// [this] ではなく static の関数を渡すので、PlayScene が作り直されても消えたものを指さない
	DebugUI::RedistDebugFunction(Draw);
	m_isRegistered = true;
}

void DebugWindow::Draw()
{
	ImGui::Begin("Debug Window");
	ImGui::End();
}
