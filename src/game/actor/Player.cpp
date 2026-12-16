//----------------------------------------------------------------------------
//! @file  Player.cpp
//! @brief 左右の手で1体ずつ動かすプレイヤー Player の実装
//----------------------------------------------------------------------------
#include "Player.h"
#include <cmath>
#include "system/meshmanager.h"
#include "system/renderer.h"
#include "game/common/Units.h"
#include "system/CShader.h"
#include "game/common/ShaderKeys.h"

namespace
{
	//============================================================================
	//! @name HP と進む速さ
	//============================================================================
	//!@{

	constexpr int SHARED_MAX_HP = 10;    //!< 2体で共有する HP の最大

	constexpr float MOVE_SPEED_PER_SECOND = 6.0f;    //!< 進む速さ（メートル毎秒）。敵の2倍

	//!@}

	//============================================================================
	//! @name モデルの向きと大きさ
	//============================================================================
	//!@{

	//! モデルの正面が -Z を向いているため、180 度回して +Z を正面にする
	constexpr float MODEL_FACING_OFFSET_DEGREES = 180.0f;
	constexpr float MODEL_SCALE                 = 0.01f;   //!< Viola は Maya の cm のまま。骨と動きを cm のまま使うため、変換ではなくここで m にする
	constexpr float MODEL_PITCH_DEGREES         = 0.0f;    //!< モデルは最初から Y が上

	//!@}
	//============================================================================
	//! @name 浮く動き
	//============================================================================
	//!@{

	constexpr float HOVER_CENTER        = 0.4f;    //!< 地面からの高さ（メートル）
	constexpr float HOVER_AMPLITUDE     = 0.2f;    //!< 上下に揺れる幅（メートル）
	constexpr float HOVER_CYCLE_SECONDS = 2.0f;    //!< 上下に1往復する時間（秒）

	//!@}
	//============================================================================
	//! @name 左の羽の付け根
	//============================================================================
	//!@{

	//! 左の羽で、付け根の x。体のモデルで原点からの距離（メートル）。右の羽は X だけを反対にする
	//! 左右の付け根は 3 ミリメートルしか違わないため、鏡に映した位置で足りる
	constexpr float WING_ROOT_X =  0.167f;
	constexpr float WING_ROOT_Y =  0.571f;    //!< 体のモデルで、原点からの高さ（メートル）
	constexpr float WING_ROOT_Z = -0.067f;    //!< Maya では +。assimp で左手系に直すときに反対になる

	//!@}
	//============================================================================
	//! @name 羽ばたき
	//============================================================================
	//!@{

	//! 羽が1往復する時間（秒）。浮く動きより速くして、羽で浮いているように見せる
	constexpr float FLAP_CYCLE_SECONDS     = 0.5f;
	constexpr float FLAP_CENTER_DEGREES    = 17.5f;    //!< 羽は -15 度から 50 度の間で動かす。その真ん中
	constexpr float FLAP_AMPLITUDE_DEGREES = 32.5f;    //!< 真ん中から -15 度と 50 度までの幅

	//!@}

}    // namespace

// .h で宣言した static メンバー変数の実体
Hp Player::m_sharedHp(SHARED_MAX_HP);

//----------------------------------------------------------------------------
//! 所有者のシーンを指定した生成
//----------------------------------------------------------------------------
Player::Player(SceneBase* scene)
	: GameObject(scene)
{
}

//----------------------------------------------------------------------------
//! 体と羽のモデルを取り出し、大きさと傾きを決める
//----------------------------------------------------------------------------
void Player::Init()
{
	m_meshRenderer      = MeshManager::getRenderer<CMeshRenderer>(MESH_KEY);
	m_wingLeftRenderer  = MeshManager::getRenderer<CMeshRenderer>(WING_LEFT_MESH_KEY);
	m_wingRightRenderer = MeshManager::getRenderer<CMeshRenderer>(WING_RIGHT_MESH_KEY);

	m_srt.scale = Vector3(MODEL_SCALE, MODEL_SCALE, MODEL_SCALE);
	m_srt.rot.x = RADIANS_PER_DEGREE * MODEL_PITCH_DEGREES;
}

//----------------------------------------------------------------------------
//! 入力で進み、上下に揺れて浮く
//----------------------------------------------------------------------------
void Player::Update(uint64_t deltaTimeMicroseconds)
{
	Move(deltaTimeMicroseconds);
	Hover(deltaTimeMicroseconds);
}

//----------------------------------------------------------------------------
//! 体と羽を、ふちが光るシェーダーで描く
//----------------------------------------------------------------------------
void Player::Draw(uint64_t deltaTimeMicroseconds)
{
	// モデルを取り出せなかったときは描かない。プログラムが止まるより、原因を調べやすい
	if (m_meshRenderer == nullptr)
	{
		return;
	}

	ShaderManager::getShader<CShader>(RIM_LIGHT_SHADER_KEY)->SetGPU();

	Matrix4x4 worldMatrix = m_srt.GetMatrix();

	Renderer::SetWorldMatrix(&worldMatrix);
	m_meshRenderer->Draw();

	DrawWings(worldMatrix);
	// 元のシェーダーに戻さないと、この後に描く敵やリングまで、ふちが光る
	ShaderManager::getShader<CShader>(SHADER_3D_KEY)->SetGPU();
}

//----------------------------------------------------------------------------
//! 何もしない。モデルの持ち主は MeshManager
//----------------------------------------------------------------------------
void Player::Dispose()
{
}

//----------------------------------------------------------------------------
//! 左右のどちらの手で動かすかを指定する。生成の後にシーンから呼ぶ
//----------------------------------------------------------------------------
void Player::SetSide(PlayerSide side)
{
	m_side = side;
}

//----------------------------------------------------------------------------
//! 画面の奥と右の、ワールドでの向きを指定する。カメラが回っても、入力した画面の奥へ進むため
//----------------------------------------------------------------------------
void Player::SetCameraDirections(const Vector3& forward, const Vector3& right)
{
	m_screenForward = forward;
	m_screenRight   = right;
}

//----------------------------------------------------------------------------
//! 共有 HP を満タンに戻す。static の値は前のプレイから残るため、シーンの初期化で呼ぶ
//----------------------------------------------------------------------------
void Player::RefillSharedHp()
{
	m_sharedHp.Refill();
}

//----------------------------------------------------------------------------
//! 共有 HP が 0 かを判定する。シーンでゲームオーバーにするかを決めるときに使う
//----------------------------------------------------------------------------
bool Player::IsSharedHpEmpty()
{
	return m_sharedHp.IsEmpty();
}

//----------------------------------------------------------------------------
//! 共有 HP を減らす。攻撃が当たったときに、攻撃した側から呼ぶ
//----------------------------------------------------------------------------
void Player::DamageSharedHp(int amount)
{
	// HP を 0 より下にしない処理は、Hp::Damage の中にある
	m_sharedHp.Damage(amount);
}

//----------------------------------------------------------------------------
//! 共有 HP の残りの割合。HpBar の長さに使う
//----------------------------------------------------------------------------
float Player::GetSharedHpRatio()
{
	return m_sharedHp.GetRatio();
}

//----------------------------------------------------------------------------
//! 入力した向きへ進み、進む向きへ体を向ける
//----------------------------------------------------------------------------
void Player::Move(uint64_t deltaTimeMicroseconds)
{
	// 画面の奥と右へ、どれだけ進むか。キーとスティックの違いは InputLayer::GetMove の中で吸収している
	const Vector2 move = InputLayer::GetInstance().GetMove(m_side);
	float stepsForward = move.y;
	float stepsRight   = move.x;

	// 入力がないときは、0 で割らないように、また向きも変えないように、何もしない
	if (stepsForward == 0.0f && stepsRight == 0.0f)
	{
		return;
	}

	// 長さが 1 より長いとき（キーで斜めに入れたとき）だけ 1 にそろえる
	// スティックを半分倒したときは、半分の速さのままにする
	const float length = std::sqrt(stepsForward * stepsForward + stepsRight * stepsRight);    // スティックを倒しきると 1。キーで斜めは約 1.41
	if (length > 1.0f)
	{
		stepsForward /= length;
		stepsRight   /= length;
	}

	// 画面の向きを、ワールドの向きに直す
	const float worldX = stepsForward * m_screenForward.x + stepsRight * m_screenRight.x;    // ワールドの X へ進む割合
	const float worldZ = stepsForward * m_screenForward.z + stepsRight * m_screenRight.z;    // ワールドの Z へ進む割合

	m_srt.rot.y = std::atan2(worldX, worldZ) + RADIANS_PER_DEGREE * MODEL_FACING_OFFSET_DEGREES;

	const float deltaTimeSeconds = deltaTimeMicroseconds / MICROSECONDS_PER_SECOND;
	const float distance         = MOVE_SPEED_PER_SECOND * deltaTimeSeconds;    // このフレームで進む距離（メートル）

	m_srt.pos.x += worldX * distance;
	m_srt.pos.z += worldZ * distance;
}

//----------------------------------------------------------------------------
//! 上下に揺らし、浮いているように見せる
//----------------------------------------------------------------------------
void Player::Hover(uint64_t deltaTimeMicroseconds)
{
	m_elapsedSeconds += deltaTimeMicroseconds / MICROSECONDS_PER_SECOND;

	// HOVER_CYCLE_SECONDS で sin が1周する
	const float angleRadians = (2.0f * PI / HOVER_CYCLE_SECONDS) * m_elapsedSeconds;

	m_srt.pos.y = HOVER_CENTER + HOVER_AMPLITUDE * std::sin(angleRadians);
}

//----------------------------------------------------------------------------
//! 羽を付け根で回し、体にくっつけて描く
//----------------------------------------------------------------------------
void Player::DrawWings(const Matrix4x4& bodyMatrix)
{
	if (m_wingLeftRenderer == nullptr || m_wingRightRenderer == nullptr)
	{
		return;
	}

	// FLAP_CYCLE_SECONDS で sin が1周する
	const float flapPhaseRadians = (2.0f * PI / FLAP_CYCLE_SECONDS) * m_elapsedSeconds;
	const float flapRadians      = RADIANS_PER_DEGREE * (FLAP_CENTER_DEGREES + FLAP_AMPLITUDE_DEGREES * std::sin(flapPhaseRadians));    // -15〜50 度

	// 付け根で回し、付け根の位置へ動かし、体と一緒に動かす。右の羽は X と回す向きを左と反対にする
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
