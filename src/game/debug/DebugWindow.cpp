//----------------------------------------------------------------------------
//! @file  DebugWindow.cpp
//! @brief 遊びながら数字を決めるためのウィンドウ DebugWindow の実装
//----------------------------------------------------------------------------
#include "DebugWindow.h"

#include "system/DebugUI.h"
#include "system/Inputmanager.h"

namespace
{
	//============================================================================
	//! @name カメラのつまみの端
	//============================================================================
	//!@{

	constexpr float CAMERA_DISTANCE_SLIDER_MIN          = 5.0f;     //!< カメラの距離のつまみで、一番小さい値（メートル）
	constexpr float CAMERA_DISTANCE_SLIDER_MAX          = 60.0f;    //!< カメラの距離のつまみで、一番大きい値（メートル）
	//! 0 度だと真上から見るため、画面の奥の向きが決まらず、プレイヤーが動けない
	constexpr float CAMERA_ELEVATION_SLIDER_MIN_DEGREES = 10.0f;
	//! 90 度だと真横から見るため、地面が線になる
	constexpr float CAMERA_ELEVATION_SLIDER_MAX_DEGREES = 80.0f;
	//! 0 だとばねが引かず、カメラが回らなくなる
	constexpr float CAMERA_SPRING_SLIDER_MIN            = 0.5f;
	constexpr float CAMERA_SPRING_SLIDER_MAX            = 25.0f;    //!< ばねの強さのつまみで、一番大きい値

	//!@}
	//============================================================================
	//! @name 敵のつまみの端
	//============================================================================
	//!@{

	constexpr int   ENEMY_HIT_STOP_SLIDER_MAX_MILLISECONDS  = 250;      //!< 敵が止まる時間のつまみで、一番大きい値
	constexpr int   ENEMY_HIT_FLASH_SLIDER_MAX_MILLISECONDS = 300;      //!< 敵が白く光る時間のつまみで、一番大きい値
	constexpr float ENEMY_KNOCKBACK_SPEED_SLIDER_MAX        = 40.0f;    //!< 敵が飛ぶ速さのつまみで、一番大きい値（メートル毎秒）
	//! 0 だと勢いが減らず、敵がいつまでも飛んで消えない
	constexpr float ENEMY_KNOCKBACK_DECAY_SLIDER_MIN        = 1.0f;
	constexpr float ENEMY_KNOCKBACK_DECAY_SLIDER_MAX        = 20.0f;    //!< 勢いが減る速さのつまみで、一番大きい値

	//!@}
	//============================================================================
	//! @name ウィンドウの見せ方
	//============================================================================
	//!@{

	constexpr int   TOGGLE_VISIBLE_KEY = DIK_F1;    //!< ウィンドウを見せる・隠すを切り替えるキー
	constexpr float VISIBLE_ALPHA      = 1.0f;      //!< ImGui 全体の不透明度。1 で見える
	constexpr float HIDDEN_ALPHA       = 0.0f;      //!< ImGui 全体の不透明度。0 で見えない

	constexpr uint64_t MICROSECONDS_PER_MILLISECOND = 1000;    //!< ロード時間を、マイクロ秒からミリ秒に直して出すため

	//!@}

}    // namespace

// static メンバー変数の実体。クラスの中には宣言しか書けない
bool        DebugWindow::m_isRegistered     = false;
DebugValues DebugWindow::m_values;
bool        DebugWindow::m_isVisible        = true;
uint64_t    DebugWindow::m_loadMicroseconds = 0;

//----------------------------------------------------------------------------
//! DebugUI に Draw を登録する。2回目からは何もしない
//----------------------------------------------------------------------------
void DebugWindow::Register()
{
	if (m_isRegistered)
	{
		return;
	}

	// [this] ではなく static の関数を渡す。PlayScene が作り直されても、消えたものを指さないため
	DebugUI::RedistDebugFunction(Draw);
	m_isRegistered = true;
}

//----------------------------------------------------------------------------
//! つまみの数字の取り出し
//----------------------------------------------------------------------------
const DebugValues& DebugWindow::GetValues()
{
	return m_values;
}

//----------------------------------------------------------------------------
//! ウィンドウに出すロード時間を入れる
//----------------------------------------------------------------------------
void DebugWindow::SetLoadTime(uint64_t loadMicroseconds)
{
	m_loadMicroseconds = loadMicroseconds;
}

//----------------------------------------------------------------------------
//! ウィンドウの描画。F1 キーで見せる・隠すを切り替える
//----------------------------------------------------------------------------
void DebugWindow::Draw()
{
	// DebugUI::Render から毎フレーム呼ばれるのはこの関数だけなので、キーの入力もここで読む
	if (CInputManager::GetInstance().IsKeyTriggered(TOGGLE_VISIBLE_KEY))
	{
		m_isVisible = !m_isVisible;
	}

	// ImGui 全体の不透明度を変えるため、DebugUI の Debug Information のウィンドウも一緒に消える
	// Debug Information はこのウィンドウより先に描かれるため、消えるのは次のフレームから
	if (m_isVisible)
	{
		ImGui::GetStyle().Alpha = VISIBLE_ALPHA;
	}
	else
	{
		ImGui::GetStyle().Alpha = HIDDEN_ALPHA;
	}

	ImGui::Begin("Debug Window");

	ImGui::SeparatorText("Camera");

	// 一番寄る距離と一番引く距離が逆にならないよう、お互いの値を相手のつまみの端にする。逆だと std::clamp で正しく止められない
	// ImGuiSliderFlags_AlwaysClamp は、Ctrl＋クリックで数字を打ったときも、端の外に出さないための指定
	ImGui::SliderFloat("Min Distance",    &m_values.m_cameraMinDistance,      CAMERA_DISTANCE_SLIDER_MIN,          m_values.m_cameraMaxDistance,        "%.1f", ImGuiSliderFlags_AlwaysClamp);
	ImGui::SliderFloat("Max Distance",    &m_values.m_cameraMaxDistance,      m_values.m_cameraMinDistance,        CAMERA_DISTANCE_SLIDER_MAX,          "%.1f", ImGuiSliderFlags_AlwaysClamp);
	ImGui::SliderFloat("Elevation (deg)", &m_values.m_cameraElevationDegrees, CAMERA_ELEVATION_SLIDER_MIN_DEGREES, CAMERA_ELEVATION_SLIDER_MAX_DEGREES, "%.1f", ImGuiSliderFlags_AlwaysClamp);
	ImGui::SliderFloat("Rotation Spring", &m_values.m_cameraSpringConstant,   CAMERA_SPRING_SLIDER_MIN,            CAMERA_SPRING_SLIDER_MAX,            "%.1f", ImGuiSliderFlags_AlwaysClamp);
	ImGui::Checkbox   ("Camera Rotation", &m_values.m_isCameraRotationEnabled);

	ImGui::SeparatorText("Enemy");
	ImGui::SliderInt  ("Hit Stop (ms)",   &m_values.m_enemyHitStopMilliseconds,        0, ENEMY_HIT_STOP_SLIDER_MAX_MILLISECONDS,                               "%d", ImGuiSliderFlags_AlwaysClamp);
	ImGui::SliderInt  ("Hit Flash (ms)",  &m_values.m_enemyHitFlashMilliseconds,       0, ENEMY_HIT_FLASH_SLIDER_MAX_MILLISECONDS,                              "%d", ImGuiSliderFlags_AlwaysClamp);
	ImGui::SliderFloat("Knockback Speed", &m_values.m_enemyKnockbackSpeedPerSecond, 0.0f, ENEMY_KNOCKBACK_SPEED_SLIDER_MAX,                                   "%.1f", ImGuiSliderFlags_AlwaysClamp);
	ImGui::SliderFloat("Knockback Decay", &m_values.m_enemyKnockbackDecayPerSecond,       ENEMY_KNOCKBACK_DECAY_SLIDER_MIN, ENEMY_KNOCKBACK_DECAY_SLIDER_MAX, "%.1f", ImGuiSliderFlags_AlwaysClamp);
	ImGui::Checkbox   ("Enemy AI",        &m_values.m_isEnemyAiEnabled);

	ImGui::SeparatorText("Load");
	// タイトルからゲームまでのロード全体の時間
	ImGui::Text("Load Time: %llu ms", m_loadMicroseconds / MICROSECONDS_PER_MILLISECOND);
	ImGui::End();
}
