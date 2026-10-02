#include "Player.h"
#include "system/Inputmanager.h"
#include "system/meshmanager.h"
#include "system/CStaticMeshRenderer.h"
#include "system/renderer.h"
#include "game/common/Units.h"

// static のメンバーは、クラスの中では「ある」と言っただけ。実体はここで1回だけ作る
Hp Player::sharedHp{ SHARED_MAX_HP };

void Player::RefillSharedHp()
{
	sharedHp.Refill();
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
	// 借りそこねていたら描かない。落ちるより、出ないほうが原因を追いやすい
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

void Player::Move(uint64_t deltatime)
{
	CInputManager& input = CInputManager::GetInstance();

	// 画面の奥へ何歩・右へ何歩か。反対のキーを同時に押したら打ち消し合って0になる
	float stepsForward = 0.0f;
	float stepsRight   = 0.0f;

	if (input.IsKeyPressed(upKey))    stepsForward += 1.0f;
	if (input.IsKeyPressed(downKey))  stepsForward -= 1.0f;
	if (input.IsKeyPressed(leftKey))  stepsRight   -= 1.0f;
	if (input.IsKeyPressed(rightKey)) stepsRight   += 1.0f;

	// 止まっているなら何もしない。長さ0で割れないし、向きも変えたくない
	if (stepsForward == 0.0f && stepsRight == 0.0f)
	{
		return;
	}

	// 斜めでも速くならないように、方向の長さを1にそろえる
	const float length = sqrtf(stepsForward * stepsForward + stepsRight * stepsRight);
	stepsForward /= length;
	stepsRight   /= length;

	// 画面の「奥へ何歩・右へ何歩」を、ワールドで進む向きに組み立てる
	const float worldX = stepsForward * screenForward.x + stepsRight * screenRight.x;
	const float worldZ = stepsForward * screenForward.z + stepsRight * screenRight.z;

	// 進む方向へ体を向ける
	m_srt.rot.y = atan2f(worldX, worldZ) + RADIANS_PER_DEG * MODEL_FACING_OFFSET_DEG;

	// フレームの長さが変わっても同じ速さで動くよう、経過した時間を掛ける
	const float deltaSeconds = deltatime / MICROSECONDS_PER_SEC;
	const float distance     = MOVE_SPEED_PER_SEC * deltaSeconds;

	m_srt.pos.x += worldX * distance;
	m_srt.pos.z += worldZ * distance;
}

void Player::Hover(uint64_t deltatime)
{
	elapsedSeconds += deltatime / MICROSECONDS_PER_SEC;

	// HOVER_CYCLE_SEC で sin が1周(2π)するように角度を作る
	const float angleRad = (2.0f * PI / HOVER_CYCLE_SEC) * elapsedSeconds;

	m_srt.pos.y = HOVER_CENTER_M + HOVER_AMPLITUDE_M * sinf(angleRad);
}

void Player::DrawWings(const Matrix4x4& bodyMatrix)
{
	if (wingLeftRenderer == nullptr || wingRightRenderer == nullptr)
	{
		return;
	}

	// 浮遊と同じ経過秒を使う。FLAP_CYCLE_SEC で sin が1周する
	const float flapPhaseRad = (2.0f * PI / FLAP_CYCLE_SEC) * elapsedSeconds;
	const float flapRad      = RADIANS_PER_DEG * (FLAP_CENTER_DEG + FLAP_AMPLITUDE_DEG * sinf(flapPhaseRad));

	// 掛ける順番 = ①付け根で回す → ②体の付け根の位置へ運ぶ → ③体と一緒に動かす
	// 右の羽は左の鏡なので、位置の X と回す向きが反対になる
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
