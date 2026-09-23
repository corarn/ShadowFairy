#include "Player.h"
#include "system/Inputmanager.h"
#include "system/meshmanager.h"
#include "system/CStaticMeshRenderer.h"
#include "system/renderer.h"

namespace
{
	// delta はマイクロ秒で渡ってくるので、秒に直すために割る
	constexpr float MICROSECONDS_PER_SEC = 1000000.0f;
}

void Player::init()
{
	// PlayScene が MeshManager に預けたモデルを借りる
	meshRenderer = MeshManager::getRenderer<CStaticMeshRenderer>(MESH_KEY);

	m_srt.scale = Vector3(MODEL_SCALE, MODEL_SCALE, MODEL_SCALE);
	m_srt.rot.x = (PI / 180.0f) * MODEL_PITCH_DEG;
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

void Player::Move(uint64_t deltatime)
{
	CInputManager& input = CInputManager::GetInstance();

	// 押された方向を足し合わせる。上下を同時に押したら打ち消し合って0になる
	float moveX = 0.0f;
	float moveZ = 0.0f;

	if (input.IsKeyPressed(upKey))    moveZ += 1.0f;
	if (input.IsKeyPressed(downKey))  moveZ -= 1.0f;
	if (input.IsKeyPressed(leftKey))  moveX -= 1.0f;
	if (input.IsKeyPressed(rightKey)) moveX += 1.0f;

	// 止まっている時は長さが０で割れないし、向きも変えたくない
	// どちらの都合も同じ条件なので、一つの if でまとめて弾く
	if (moveX != 0.0f || moveZ != 0.0f)
	{
		// 斜めでも速くならないように、方向の長さを1にそろえる
		const float length = sqrtf(moveX * moveX + moveZ * moveZ);
		moveX /= length;
		moveZ /= length;

		// 進む方向へ体を向ける
		m_srt.rot.y = atan2f(moveX, moveZ) + (PI / 180.0f) * MODEL_FACING_OFFSET_DEG;
	}

	// フレームの長さが変わっても同じ速さで動くよう、経過した時間を掛ける
	const float deltaSeconds = deltatime / MICROSECONDS_PER_SEC;
	const float distance = MOVE_SPEED_PER_SEC * deltaSeconds;

	m_srt.pos.x += moveX * distance;
	m_srt.pos.z += moveZ * distance;
}

void Player::Hover(uint64_t deltatime)
{
	elapsedSeconds += deltatime / MICROSECONDS_PER_SEC;

	// 2秒で sin が1周(2π)するように角度を作る
	const float angleRad = (2.0f * PI / HOVER_CYCLE_SEC) * elapsedSeconds;

	m_srt.pos.y = HOVER_CENTER_M + HOVER_AMPLITUDE_M * sinf(angleRad);
}