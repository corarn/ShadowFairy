#include "Player.h"
#include <cmath>  // std::sin, std::sqrt, std::atan2
#include "system/Inputmanager.h"
#include "system/meshmanager.h"
#include "system/CStaticMeshRenderer.h"
#include "system/renderer.h"
#include "game/common/Units.h"

// static メンバーの実体（クラスの中は宣言だけ）
Hp Player::sharedHp{ SHARED_MAX_HP };

Player::Player(SceneBase* scene)
	: gameobject(scene)
{

}

void Player::init()
{
	// PlayScene が MeshManager に預けたモデルを借りる
	meshRenderer      = MeshManager::getRenderer<CStaticMeshRenderer>(MESH_KEY);
	wingLeftRenderer  = MeshManager::getRenderer<CStaticMeshRenderer>(WING_LEFT_MESH_KEY);
	wingRightRenderer = MeshManager::getRenderer<CStaticMeshRenderer>(WING_RIGHT_MESH_KEY);

	m_srt.scale = Vector3(MODEL_SCALE, MODEL_SCALE, MODEL_SCALE);
	m_srt.rot.x = RADIANS_PER_DEG * MODEL_PITCH_DEG;
}

void Player::update(uint64_t deltatime)
{
	Move(deltatime);
	Hover(deltatime);
}

void Player::draw(uint64_t deltatime)
{
	// 借りそこねたら描かない（落ちるより原因を追いやすい）
	if (meshRenderer == nullptr)
	{
		return;
	}

	Matrix4x4 worldMatrix = m_srt.GetMatrix();

	Renderer::SetWorldMatrix(&worldMatrix);   // 自分がどこにいるかをGPUへ
	meshRenderer->Draw();

	DrawWings(worldMatrix);
}

void Player::dispose()
{

}

void Player::SetMoveKeys(int up, int down, int left, int right)
{
	upKey    = up;
	downKey  = down;
	leftKey  = left;
	rightKey = right;
}

void Player::SetCameraDirections(const Vector3& forward, const Vector3& right)
{
	screenForward = forward;
	screenRight   = right;
}

void Player::RefillSharedHp()
{
	sharedHp.Refill();
}

void Player::Move(uint64_t deltatime)
{
	CInputManager& input = CInputManager::GetInstance();

	// 画面の奥へ何歩・右へ何歩か（反対のキーは打ち消し合う）
	float stepsForward = 0.0f;
	float stepsRight   = 0.0f;

	if (input.IsKeyPressed(upKey))
	{
		stepsForward += 1.0f;
	}
	if (input.IsKeyPressed(downKey))
	{
		stepsForward -= 1.0f;
	}
	if (input.IsKeyPressed(leftKey))
	{
		stepsRight -= 1.0f;
	}
	if (input.IsKeyPressed(rightKey))
	{
		stepsRight += 1.0f;
	}

	// 止まっていたら何もしない（0 で割れない・向きも変えない）
	if (stepsForward == 0.0f && stepsRight == 0.0f)
	{
		return;
	}

	// 斜めでも速くならないよう長さを1にする
	const float length = std::sqrt(stepsForward * stepsForward + stepsRight * stepsRight);
	stepsForward /= length;
	stepsRight   /= length;

	// 画面の向きをワールドの向きに直す
	const float worldX = stepsForward * screenForward.x + stepsRight * screenRight.x;
	const float worldZ = stepsForward * screenForward.z + stepsRight * screenRight.z;

	// 進む方向へ体を向ける
	m_srt.rot.y = std::atan2(worldX, worldZ) + RADIANS_PER_DEG * MODEL_FACING_OFFSET_DEG;

	// フレームの長さが変わっても同じ速さにする
	const float deltaSeconds = deltatime / MICROSECONDS_PER_SEC;
	const float distance     = MOVE_SPEED_PER_SEC * deltaSeconds;

	m_srt.pos.x += worldX * distance;
	m_srt.pos.z += worldZ * distance;
}

void Player::Hover(uint64_t deltatime)
{
	elapsedSeconds += deltatime / MICROSECONDS_PER_SEC;

	// HOVER_CYCLE_SEC で sin が1周する
	const float angleRad = (2.0f * PI / HOVER_CYCLE_SEC) * elapsedSeconds;

	m_srt.pos.y = HOVER_CENTER_M + HOVER_AMPLITUDE_M * std::sin(angleRad);
}

void Player::DrawWings(const Matrix4x4& bodyMatrix)
{
	if (wingLeftRenderer == nullptr || wingRightRenderer == nullptr)
	{
		return;
	}

	// FLAP_CYCLE_SEC で sin が1周する
	const float flapPhaseRad = (2.0f * PI / FLAP_CYCLE_SEC) * elapsedSeconds;
	const float flapRad      = RADIANS_PER_DEG * (FLAP_CENTER_DEG + FLAP_AMPLITUDE_DEG * std::sin(flapPhaseRad));

	// 付け根で回す → 付け根の位置へ運ぶ → 体と一緒に動かす（右は X と回す向きが逆）
	Matrix4x4 leftMatrix =
		Matrix4x4::CreateRotationZ(flapRad) *
		Matrix4x4::CreateTranslation(WING_ROOT_X_M, WING_ROOT_Y_M, WING_ROOT_Z_M) *
		bodyMatrix;

	Matrix4x4 rightMatrix =
		Matrix4x4::CreateRotationZ(-flapRad) *
		Matrix4x4::CreateTranslation(-WING_ROOT_X_M, WING_ROOT_Y_M, WING_ROOT_Z_M) *
		bodyMatrix;

	Renderer::SetWorldMatrix(&leftMatrix);
	wingLeftRenderer->Draw();

	Renderer::SetWorldMatrix(&rightMatrix);
	wingRightRenderer->Draw();
}
