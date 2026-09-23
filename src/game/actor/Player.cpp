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

	// フレームの長さが変わっても同じ速さで動くよう、経過した時間を掛ける
	const float deltaSeconds = deltatime / MICROSECONDS_PER_SEC;
	const float distance = MOVE_SPEED_PER_SEC * deltaSeconds;

	m_srt.pos.x += moveX * distance;
	m_srt.pos.z += moveZ * distance;
}