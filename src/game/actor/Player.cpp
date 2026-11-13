#include "Player.h"
#include <cmath>  // std::sin, std::sqrt, std::atan2
#include "system/meshmanager.h"
#include "system/CStaticMeshRenderer.h"
#include "system/renderer.h"
#include "game/common/Units.h"
#include "system/CShader.h"          // ShaderManager から取り出すシェーダーの形
#include "game/common/ShaderKeys.h"  // 元に戻すシェーダーの名前 SHADER_3D_KEY

namespace
{
	constexpr int SHARED_MAX_HP = 10;

	constexpr float MOVE_SPEED_PER_SECOND = 6.0f;

	// モデルの向き・大きさ
	constexpr float MODEL_FACING_OFFSET_DEGREES = 180.0f;  // モデルの正面が -Z なので反転
	constexpr float MODEL_SCALE                 = 1.0f;    // 最初から身長1.2m（1単位 = 1m）
	constexpr float MODEL_PITCH_DEGREES         = 0.0f;    // 最初から Y が上

	// 浮遊
	constexpr float HOVER_CENTER        = 0.4f;  // 地面からの高さ
	constexpr float HOVER_AMPLITUDE     = 0.2f;  // 上下の振れ幅
	constexpr float HOVER_CYCLE_SECONDS = 2.0f;  // 1往復の時間

	// 左の羽の付け根（右は X だけ反対。左右の差は3mmなので鏡で済ませる）
	constexpr float WING_ROOT_X =  0.167f;
	constexpr float WING_ROOT_Y =  0.571f;
	constexpr float WING_ROOT_Z = -0.067f;  // Maya では +。assimp の左手系変換で反転する

	// 羽ばたき（-15度〜50度）
	constexpr float FLAP_CYCLE_SECONDS     = 0.5f;   // 浮遊より速くして、羽で浮いて見せる
	constexpr float FLAP_CENTER_DEGREES    = 17.5f;
	constexpr float FLAP_AMPLITUDE_DEGREES = 32.5f;
}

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
	m_srt.rot.x = RADIANS_PER_DEGREE * MODEL_PITCH_DEGREES;
}

void Player::Update(uint64_t deltaTimeMicroseconds)
{
	Move(deltaTimeMicroseconds);
	Hover(deltaTimeMicroseconds);
}

void Player::Draw(uint64_t deltaTimeMicroseconds)
{
	// 借りそこねたら描かない（落ちるより原因を追いやすい）
	if (m_meshRenderer == nullptr)
	{
		return;
	}

	// 体も羽も、ふちを光らせるシェーダーで描く
	ShaderManager::getShader<CShader>(RIM_LIGHT_SHADER_KEY)->SetGPU();

	Matrix4x4 worldMatrix = m_srt.GetMatrix();

	Renderer::SetWorldMatrix(&worldMatrix);   // 自分がどこにいるかをGPUへ
	m_meshRenderer->Draw();

	DrawWings(worldMatrix);
	ShaderManager::getShader<CShader>(SHADER_3D_KEY)->SetGPU();  // 戻さないと、このあとに描く敵やリングまでふちが光る
}

void Player::Dispose()
{
}

void Player::SetSide(PlayerSide side)
{
	m_side = side;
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

float Player::GetSharedHpRatio()
{
	return m_sharedHp.GetRatio();
}

void Player::Move(uint64_t deltaTimeMicroseconds)
{
	// 画面の奥へ何歩・右へ何歩か（キーかスティックかは InputLayer::GetMove が知っている）
	const Vector2 move = InputLayer::GetInstance().GetMove(m_side);
	float stepsForward = move.y;
	float stepsRight   = move.x;

	// 止まっていたら何もしない（0 で割れない・向きも変えない）
	if (stepsForward == 0.0f && stepsRight == 0.0f)
	{
		return;
	}

	// 1より長いとき（キーの斜め）だけ1にする。スティックを半分倒したら半分の速さのまま
	const float length = std::sqrt(stepsForward * stepsForward + stepsRight * stepsRight);
	if (length > 1.0f)
	{
		stepsForward /= length;
		stepsRight   /= length;
	}

	// 画面の向きをワールドの向きに直す
	const float worldX = stepsForward * m_screenForward.x + stepsRight * m_screenRight.x;
	const float worldZ = stepsForward * m_screenForward.z + stepsRight * m_screenRight.z;

	// 進む方向へ体を向ける
	m_srt.rot.y = std::atan2(worldX, worldZ) + RADIANS_PER_DEGREE * MODEL_FACING_OFFSET_DEGREES;

	// フレームの長さが変わっても同じ速さにする
	const float deltaTimeSeconds = deltaTimeMicroseconds / MICROSECONDS_PER_SECOND;
	const float distance         = MOVE_SPEED_PER_SECOND * deltaTimeSeconds;

	m_srt.pos.x += worldX * distance;
	m_srt.pos.z += worldZ * distance;
}

void Player::Hover(uint64_t deltaTimeMicroseconds)
{
	m_elapsedSeconds += deltaTimeMicroseconds / MICROSECONDS_PER_SECOND;

	// HOVER_CYCLE_SECONDS で sin が1周する
	const float angleRadians = (2.0f * PI / HOVER_CYCLE_SECONDS) * m_elapsedSeconds;

	m_srt.pos.y = HOVER_CENTER + HOVER_AMPLITUDE * std::sin(angleRadians);
}

void Player::DrawWings(const Matrix4x4& bodyMatrix)
{
	if (m_wingLeftRenderer == nullptr || m_wingRightRenderer == nullptr)
	{
		return;
	}

	// FLAP_CYCLE_SECONDS で sin が1周する
	const float flapPhaseRadians = (2.0f * PI / FLAP_CYCLE_SECONDS) * m_elapsedSeconds;
	const float flapRadians      = RADIANS_PER_DEGREE * (FLAP_CENTER_DEGREES + FLAP_AMPLITUDE_DEGREES * std::sin(flapPhaseRadians));

	// 付け根で回す → 付け根の位置へ運ぶ → 体と一緒に動かす（右は X と回す向きが逆）
	Matrix4x4 leftMatrix =
		Matrix4x4::CreateRotationZ(flapRadians) *
		Matrix4x4::CreateTranslation
		(
			WING_ROOT_X,
			WING_ROOT_Y,
			WING_ROOT_Z
		) *
		bodyMatrix;

	Matrix4x4 rightMatrix =
		Matrix4x4::CreateRotationZ(-flapRadians) *
		Matrix4x4::CreateTranslation
		(
			-WING_ROOT_X, 
			WING_ROOT_Y,
			WING_ROOT_Z
		) *
		bodyMatrix;

	Renderer::SetWorldMatrix(&leftMatrix);
	m_wingLeftRenderer->Draw();

	Renderer::SetWorldMatrix(&rightMatrix);
	m_wingRightRenderer->Draw();
}
