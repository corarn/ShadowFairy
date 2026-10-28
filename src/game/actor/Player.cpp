#include "Player.h"
#include <cmath>  // std::sin, std::sqrt, std::atan2
#include "system/Inputmanager.h"
#include "system/meshmanager.h"
#include "system/CStaticMeshRenderer.h"
#include "system/renderer.h"
#include "game/common/Units.h"

// static メンバーの実体（クラスの中は宣言だけ）
Hp Player::m_sharedHp(SHARED_MAX_HP);

Player::Player(SceneBase* scene)
	: GameObject(scene)
{
}

void Player::Init()
{
	// PlayScene が MeshManager に預けたモデルを借りる
	m_meshRenderer      = MeshManager::getRenderer<CStaticMeshRenderer>(MESH_KEY);
	m_wingLeftRenderer  = MeshManager::getRenderer<CStaticMeshRenderer>(WING_LEFT_MESH_KEY);
	m_wingRightRenderer = MeshManager::getRenderer<CStaticMeshRenderer>(WING_RIGHT_MESH_KEY);

	m_srt.scale = Vector3(MODEL_SCALE, MODEL_SCALE, MODEL_SCALE);
	m_srt.rot.x = RADIANS_PER_DEG * MODEL_PITCH_DEG;
}

void Player::Update(uint64_t deltaTimeUs)
{
	Move(deltaTimeUs);
	Hover(deltaTimeUs);
}

void Player::Draw(uint64_t deltaTimeUs)
{
	// 借りそこねたら描かない（落ちるより原因を追いやすい）
	if (m_meshRenderer == nullptr)
	{
		return;
	}

	Matrix4x4 worldMatrix = m_srt.GetMatrix();

	Renderer::SetWorldMatrix(&worldMatrix);   // 自分がどこにいるかをGPUへ
	m_meshRenderer->Draw();

	DrawWings(worldMatrix);
}

void Player::Dispose()
{
}

void Player::SetMoveKeys(int up, int down, int left, int right)
{
	m_upKey    = up;
	m_downKey  = down;
	m_leftKey  = left;
	m_rightKey = right;
}

void Player::SetCameraDirections(const Vector3& forward, const Vector3& right)
{
	m_screenForward = forward;
	m_screenRight   = right;
}

void Player::RefillSharedHp()
{
	m_sharedHp.Refill();
}

bool Player::IsSharedHpEmpty()
{
	return m_sharedHp.IsEmpty();  // 空かどうかはHPが知ってる
}

void Player::DamageSharedHp(int amount)
{
	m_sharedHp.Damage(amount);   // HPを0より下にしない処理は Hp::Damage の中にある
}

void Player::Move(uint64_t deltaTimeUs)
{
	CInputManager& input = CInputManager::GetInstance();

	// 画面の奥へ何歩・右へ何歩か（反対のキーは打ち消し合う）
	float stepsForward = 0.0f;
	float stepsRight   = 0.0f;

	if (input.IsKeyPressed(m_upKey))
	{
		stepsForward += 1.0f;
	}
	if (input.IsKeyPressed(m_downKey))
	{
		stepsForward -= 1.0f;
	}
	if (input.IsKeyPressed(m_leftKey))
	{
		stepsRight -= 1.0f;
	}
	if (input.IsKeyPressed(m_rightKey))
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
	const float worldX = stepsForward * m_screenForward.x + stepsRight * m_screenRight.x;
	const float worldZ = stepsForward * m_screenForward.z + stepsRight * m_screenRight.z;

	// 進む方向へ体を向ける
	m_srt.rot.y = std::atan2(worldX, worldZ) + RADIANS_PER_DEG * MODEL_FACING_OFFSET_DEG;

	// フレームの長さが変わっても同じ速さにする
	const float deltaTimeSec = deltaTimeUs / MICROSECONDS_PER_SEC;
	const float distance     = MOVE_SPEED_PER_SEC * deltaTimeSec;

	m_srt.pos.x += worldX * distance;
	m_srt.pos.z += worldZ * distance;
}

void Player::Hover(uint64_t deltaTimeUs)
{
	m_elapsedSec += deltaTimeUs / MICROSECONDS_PER_SEC;

	// HOVER_CYCLE_SEC で sin が1周する
	const float angleRad = (2.0f * PI / HOVER_CYCLE_SEC) * m_elapsedSec;

	m_srt.pos.y = HOVER_CENTER + HOVER_AMPLITUDE * std::sin(angleRad);
}

void Player::DrawWings(const Matrix4x4& bodyMatrix)
{
	if (m_wingLeftRenderer == nullptr || m_wingRightRenderer == nullptr)
	{
		return;
	}

	// FLAP_CYCLE_SEC で sin が1周する
	const float flapPhaseRad = (2.0f * PI / FLAP_CYCLE_SEC) * m_elapsedSec;
	const float flapRad      = RADIANS_PER_DEG * (FLAP_CENTER_DEG + FLAP_AMPLITUDE_DEG * std::sin(flapPhaseRad));

	// 付け根で回す → 付け根の位置へ運ぶ → 体と一緒に動かす（右は X と回す向きが逆）
	Matrix4x4 leftMatrix =
		Matrix4x4::CreateRotationZ(flapRad) *
		Matrix4x4::CreateTranslation(WING_ROOT_X, WING_ROOT_Y, WING_ROOT_Z) *
		bodyMatrix;

	Matrix4x4 rightMatrix =
		Matrix4x4::CreateRotationZ(-flapRad) *
		Matrix4x4::CreateTranslation(-WING_ROOT_X, WING_ROOT_Y, WING_ROOT_Z) *
		bodyMatrix;

	Renderer::SetWorldMatrix(&leftMatrix);
	m_wingLeftRenderer->Draw();

	Renderer::SetWorldMatrix(&rightMatrix);
	m_wingRightRenderer->Draw();
}
