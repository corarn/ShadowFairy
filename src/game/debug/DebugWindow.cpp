#include "DebugWindow.h"
#include "system/DebugUI.h"

namespace
{
	// つまみの端
	constexpr float CAMERA_DISTANCE_SLIDER_MIN          = 5.0f;
	constexpr float CAMERA_DISTANCE_SLIDER_MAX          = 60.0f;
	constexpr float CAMERA_ELEVATION_SLIDER_MIN_DEGREES = 10.0f;  // 0 だと真上から見て「画面の奥」が決まらず、プレイヤーが動けない
	constexpr float CAMERA_ELEVATION_SLIDER_MAX_DEGREES = 80.0f;  // 90 だと真横から見て、地面が線になる
}

// static メンバーの実体（クラスの中は宣言だけ）
bool        DebugWindow::m_isRegistered = false;
DebugValues DebugWindow::m_values;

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

const DebugValues& DebugWindow::GetValues()
{
	return m_values;
}

void DebugWindow::Draw()
{
	ImGui::Begin("Debug Window");

	ImGui::SeparatorText("Camera");

	// 寄る限界と引く限界が逆にならないように、お互いの値を相手のつまみの端にする（逆だと std::clamp が止まる）
	// AlwaysClamp：Ctrl+クリックで数字を打ったときも、端の外に出さない
	ImGui::SliderFloat("Min Distance", &m_values.m_cameraMinDistance, CAMERA_DISTANCE_SLIDER_MIN, m_values.m_cameraMaxDistance, "%.1f", ImGuiSliderFlags_AlwaysClamp);
	ImGui::SliderFloat("Max Distance", &m_values.m_cameraMaxDistance, m_values.m_cameraMinDistance, CAMERA_DISTANCE_SLIDER_MAX, "%.1f", ImGuiSliderFlags_AlwaysClamp);
	ImGui::SliderFloat("Elevation (deg)", &m_values.m_cameraElevationDegrees, CAMERA_ELEVATION_SLIDER_MIN_DEGREES, CAMERA_ELEVATION_SLIDER_MAX_DEGREES, "%.1f", ImGuiSliderFlags_AlwaysClamp);

	ImGui::End();
}
