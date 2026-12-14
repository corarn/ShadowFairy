//----------------------------------------------------------------------------
//! @file  Enemy.cpp
//! @brief プレイヤーを追いかけて攻撃する敵 Enemy の実装
//----------------------------------------------------------------------------
#include "Enemy.h"
#include <cmath>
#include <iostream>
#include "Player.h"
#include "RingWeapon.h"
#include "system/meshmanager.h"
#include "system/renderer.h"
#include "game/common/Units.h"
#include "game/collision/Collision.h"
#include "game/common/FlatVector.h"
#include "system/CShader.h"
#include "game/common/ShaderKeys.h"
#include "game/debug/DebugWindow.h"
#include "system/CylinderDrawer.h"

namespace
{
	//============================================================================
	//! @name 動き
	//============================================================================
	//!@{

	//! プレイヤーまでこれより近いと、向きが決まらないため振り向かない（メートル）
	constexpr float MIN_TARGET_DISTANCE = 0.01f;

	constexpr float MOVE_SPEED_PER_SECOND = 3.0f;    //!< 追いかける速さ（メートル毎秒）

	//! 倒れて飛ぶ勢いがこれより遅くなったら消す（メートル毎秒）。float は == 0 で比べないため
	constexpr float MIN_KNOCKBACK_SPEED_PER_SECOND = 0.5f;

	//!@}
	//============================================================================
	//! @name モデルの向きと大きさ
	//============================================================================
	//!@{

	//! モデルの正面が -Z を向いているため、180 度回して +Z を正面にする
	constexpr float MODEL_FACING_OFFSET_DEGREES = 180.0f;
	constexpr float MODEL_SCALE                 = 1.0f;    //!< モデルの大きさの倍率。1.0 でモデルのまま
	constexpr float MODEL_PITCH_DEGREES         = 0.0f;    //!< モデルを前に倒す角度。0 で倒さない

	//!@}
	//============================================================================
	//! @name HP
	//============================================================================
	//!@{

	constexpr int MAX_HP = 30;    //!< リングの1回の当たりで減る量は RingWeapon::DAMAGE

	//!@}
	//============================================================================
	//! @name 攻撃の段階の長さ
	//============================================================================
	//!@{

	//! 予告の円を出して溜める時間。数字は仮の値で、遊んでから調整する
	constexpr uint64_t WINDUP_DURATION_MICROSECONDS   = 1000 * MICROSECONDS_PER_MILLISECOND;
	constexpr uint64_t ACTIVE_DURATION_MICROSECONDS   = 200  * MICROSECONDS_PER_MILLISECOND;    //!< 当たり判定が出ている時間
	constexpr uint64_t COOLDOWN_DURATION_MICROSECONDS = 500  * MICROSECONDS_PER_MILLISECOND;    //!< 攻撃の後のすき。この間は追いかけない
	constexpr int      ATTACK_DAMAGE                  = 1;                                      //!< 共有 HP から減らす量

	//!@}
	//============================================================================
	//! @name 攻撃の予告の円
	//============================================================================
	//!@{

	constexpr float WARNING_CIRCLE_HEIGHT = 0.02f;                            //!< 円柱を薄い板にする高さ（メートル）
	const Color     WARNING_RANGE_COLOR   = Color(1.0f, 0.6f, 0.0f, 0.2f);    //!< 外枠。攻撃が届く範囲
	const Color     WARNING_FILL_COLOR    = Color(1.0f, 0.3f, 0.0f, 0.2f);    //!< 中。溜まり具合

	//!@}
	//============================================================================
	//! @name ヒットストップ
	//============================================================================
	//!@{

	//! 倒した一撃は、ふつうの当たりの何倍止めるか。倒したことが伝わるように長く止める
	//! ふつうの当たりで止める時間と、白く光る時間は、DebugWindow のつまみで決める
	constexpr uint64_t FINISH_HIT_STOP_RATIO = 2;

	//!@}

}    // namespace

// .h で宣言した static メンバー変数の実体
Microsoft::WRL::ComPtr<ID3D11DepthStencilState> Enemy::m_warningDepthState;

//----------------------------------------------------------------------------
//! 予告の円を描くときの深度の設定を作る。シーンの読み込みで1回だけ呼ぶ
//----------------------------------------------------------------------------
void Enemy::CreateWarningDepthState()
{
	D3D11_DEPTH_STENCIL_DESC depthStencilDesc;
	ZeroMemory(&depthStencilDesc, sizeof(depthStencilDesc));
	depthStencilDesc.DepthEnable    = TRUE;                           // 奥行きを比べ、ステージやプレイヤーの後ろには隠れる
	depthStencilDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;    // 奥行きを書き込まない。重なった円のちらつきを防ぐ
	depthStencilDesc.DepthFunc      = D3D11_COMPARISON_LESS_EQUAL;    // Renderer のふだんの設定と同じ
	depthStencilDesc.StencilEnable  = FALSE;                          // ステンシル（型抜き）は使わない

	const HRESULT result = Renderer::GetDevice()->CreateDepthStencilState(&depthStencilDesc, m_warningDepthState.GetAddressOf());
	if (FAILED(result))
	{
		std::cout << "予告の円の深度設定を作れなかった" << std::endl;
	}
}

//----------------------------------------------------------------------------
//! 所有者のシーンを指定した生成
//----------------------------------------------------------------------------
Enemy::Enemy(SceneBase* scene)
	: GameObject(scene)
	, m_hp(MAX_HP)
{

}

//----------------------------------------------------------------------------
//! モデルを取り出し、大きさと傾きを決める
//----------------------------------------------------------------------------
void Enemy::Init()
{
	// シーンで MeshManager に登録したモデルを取り出す
	m_meshRenderer = MeshManager::getRenderer<CMeshRenderer>(MESH_KEY);

	m_srt.scale = Vector3(MODEL_SCALE, MODEL_SCALE, MODEL_SCALE);
	m_srt.rot.x = RADIANS_PER_DEGREE * MODEL_PITCH_DEGREES;
}

//----------------------------------------------------------------------------
//! 1フレームぶん、追いかける・攻撃する・飛ぶのどれかを進める
//----------------------------------------------------------------------------
void Enemy::Update(uint64_t deltaTimeMicroseconds)
{
	//--------------------------------------------------------------
	// 演出はヒットストップで止めずに進める
	//--------------------------------------------------------------
	m_hpBarMotion.Update(GetHpRatio(), deltaTimeMicroseconds);

	if (deltaTimeMicroseconds >= m_hitFlashRemainingMicroseconds)
	{
		m_hitFlashRemainingMicroseconds = 0;
	}
	else
	{
		m_hitFlashRemainingMicroseconds -= deltaTimeMicroseconds;
	}

	//--------------------------------------------------------------
	// ヒットストップの間は、残りの時間を減らすだけで動かない
	//--------------------------------------------------------------
	if (m_hitStopRemainingMicroseconds > 0)
	{
		// uint64_t で 0 より下まで引くと巨大な数になるため、先に比べる
		if (deltaTimeMicroseconds >= m_hitStopRemainingMicroseconds)
		{
			m_hitStopRemainingMicroseconds = 0;
		}
		else
		{
			m_hitStopRemainingMicroseconds -= deltaTimeMicroseconds;
		}
		return;
	}

	//--------------------------------------------------------------
	// 状態ごとの動き
	//--------------------------------------------------------------
	switch (m_state)
	{
	case EnemyState::Alive:
		if (DebugWindow::GetValues().m_isEnemyAiEnabled)
		{
			UpdateAttackPhase(deltaTimeMicroseconds);
		}
		else
		{
			// カカシ：動かず攻撃もせず、プレイヤーのほうを向くだけ
			LookAtTarget();

			// AI をオンに戻した瞬間に、溜めの続きから攻撃が来ないよう、追いかける段階に戻す
			// 毎フレーム戻すと std::cout が毎フレーム出るため、段階が違うときだけ戻す
			if (m_attackPhase != EnemyAI::Chase)
			{
				ChangeAttackPhase(EnemyAI::Chase);
			}
		}
		break;

	case EnemyState::Dying:
		// ヒットストップの間はここに来ないため、止まり終わってから飛ぶ
		UpdateKnockback(deltaTimeMicroseconds);
		break;
	}

	m_damageTimerMicroseconds += deltaTimeMicroseconds;
}

//----------------------------------------------------------------------------
//! 体と、攻撃の予告の円を描く
//----------------------------------------------------------------------------
void Enemy::Draw(uint64_t deltaTimeMicroseconds)
{
	// モデルを取り出せなかったときは描かない。プログラムが止まるより、原因を調べやすい
	if (m_meshRenderer == nullptr)
	{
		return;
	}

	//---- 体。リングが当たった直後だけ、白く光らせる ----
	// m_srt は進む向きにも使うため、見た目だけを回すときはコピーを回す
	SRT drawSrt = m_srt;
	drawSrt.rot.y += RADIANS_PER_DEGREE * MODEL_FACING_OFFSET_DEGREES;

	Matrix4x4 worldMatrix = drawSrt.GetMatrix();
	Renderer::SetWorldMatrix(&worldMatrix);
	const bool isHitFlashing = (m_hitFlashRemainingMicroseconds > 0);

	// 光っている間だけ、白く塗るシェーダーに切り替える
	if (isHitFlashing == true)
	{
		ShaderManager::getShader<CShader>(HIT_FLASH_SHADER_KEY)->SetGPU();
	}

	m_meshRenderer->Draw();

	// 元のシェーダーに戻さないと、この後に描くプレイヤーやリングまで白くなる
	if (isHitFlashing == true)
	{
		ShaderManager::getShader<CShader>(SHADER_3D_KEY)->SetGPU();
	}

	//--------------------------------------------------------------
	// 攻撃の予告の円
	//--------------------------------------------------------------
	// 倒れている間は、溜めの途中で倒されていても出さない
	const bool isWindingUp = (m_state == EnemyState::Alive) && (m_attackPhase == EnemyAI::Windup);
	if (isWindingUp == true)
	{
		const Vector3 position = GetSRT().pos;    // 円の真ん中。敵の足元に置く
		// 0.0 が溜め始め、1.0 で攻撃
		const float windupRatio = static_cast<float>(m_attackPhaseTimerMicroseconds) / static_cast<float>(WINDUP_DURATION_MICROSECONDS);

		// 円を描く間だけ、奥行きを書き込まない設定にする
		Renderer::GetDeviceContext()->OMSetDepthStencilState(m_warningDepthState.Get(), 0);

		// 外枠：最初から、攻撃が届く大きさで出す。円柱の底を y=0 に置く
		CylinderDrawerDraw
		(
			ATTACK_RADIUS,
			WARNING_CIRCLE_HEIGHT,
			WARNING_RANGE_COLOR,
			position.x, 0.0f, position.z
		);
		// 中：外枠の大きさに届いた瞬間に攻撃する
		// 外枠と同じ高さだと、重なってちらつくため、外枠の上に乗せる
		CylinderDrawerDraw
		(
			ATTACK_RADIUS * windupRatio,
			WARNING_CIRCLE_HEIGHT,
			WARNING_FILL_COLOR,
			position.x, WARNING_CIRCLE_HEIGHT, position.z
		);
		// CylinderDrawerDraw の中で専用のシェーダーに切り替わるため、元に戻す
		ShaderManager::getShader<CShader>(SHADER_3D_KEY)->SetGPU();
		// 戻さないと、この後に描く敵やプレイヤーが奥行きを書き込まず、前後が逆に見える
		Renderer::SetDepthEnable(true);
	}
}

//----------------------------------------------------------------------------
//! 何もしない。モデルの持ち主は MeshManager
//----------------------------------------------------------------------------
void Enemy::Dispose()
{

}

//----------------------------------------------------------------------------
//! 追いかける候補の2体を指定する
//----------------------------------------------------------------------------
void Enemy::SetPlayers(Player* left, Player* right)
{
	m_leftPlayer  = left;
	m_rightPlayer = right;
}

//----------------------------------------------------------------------------
//! リングが当たっているかを毎フレーム指定し、体に入った瞬間だけ HP を減らす
//----------------------------------------------------------------------------
void Enemy::UpdateRingHit(bool isRingHit, Vector3 ringWeaponPos)
{
	// 倒れた敵にもう一度当たると、倒したことが2回になる
	if (m_state == EnemyState::Dying)
	{
		return;
	}

	// 体に入った瞬間は、今は当たっていて、前のフレームは当たっていなかったとき
	const bool isRingReachIn = (isRingHit == true) && (m_isRingHitLastFrame == false);

	if (isRingReachIn && m_damageTimerMicroseconds >= DAMAGE_INTERVAL_MICROSECONDS)
	{
		//---- HP を減らし、当たった敵だけを止めて光らせる ----
		m_hp.Damage(RingWeapon::DAMAGE);
		m_hpBarMotion.StartChipHold();
		m_damageTimerMicroseconds       = 0;
		// つまみの値はミリ秒の int なので、マイクロ秒の uint64_t に直す
		const DebugValues& values = DebugWindow::GetValues();
		const uint64_t hitStopMicroseconds = static_cast<uint64_t>(values.m_enemyHitStopMilliseconds) * MICROSECONDS_PER_MILLISECOND;
		// ヒットストップとヒットフラッシュは、当たった敵だけにかける
		m_hitStopRemainingMicroseconds  = hitStopMicroseconds;
		m_hitFlashRemainingMicroseconds = static_cast<uint64_t>(values.m_enemyHitFlashMilliseconds) * MICROSECONDS_PER_MILLISECOND;
		std::cout << "敵にダメージ" << std::endl;

		//---- HP がなくなったら、リングから離れる向きへ飛ばす ----
		if (m_hp.IsEmpty())
		{
			std::cout << "敵を倒した" << std::endl;
			m_state = EnemyState::Dying;
			// リングの中心から敵への向きに飛ばす
			Vector3 ringToEnemy = ComputeFlatVector(ringWeaponPos, GetSRT().pos);
			// リングから遠くても近くても、同じ強さで飛ばすため、長さを 1 にそろえる
			ringToEnemy.Normalize();
			m_knockbackVelocity = ringToEnemy * values.m_enemyKnockbackSpeedPerSecond;
			// ふつうの当たりで入れたヒットストップの時間を、倒した一撃の長さで上書きする
			m_hitStopRemainingMicroseconds = FINISH_HIT_STOP_RATIO * hitStopMicroseconds;
		}
	}

	m_isRingHitLastFrame = isRingHit;
}

//----------------------------------------------------------------------------
//! HP の残りの割合
//----------------------------------------------------------------------------
float Enemy::GetHpRatio() const
{
	return m_hp.GetRatio();
}

//----------------------------------------------------------------------------
//! 倒れて飛んでいる途中かを判定する。HP バーを出さないために使う
//----------------------------------------------------------------------------
bool Enemy::IsDying() const
{
	return m_state == EnemyState::Dying;
}

//----------------------------------------------------------------------------
//! HP バーに見せる赤と白の長さ。EnemyHpBar で読む
//----------------------------------------------------------------------------
const HpBarMotion& Enemy::GetHpBarMotion() const
{
	return m_hpBarMotion;
}

//----------------------------------------------------------------------------
//! 左右のプレイヤーのうち、近いほう
//----------------------------------------------------------------------------
Player* Enemy::FindNearestPlayer() const
{
	if (m_leftPlayer == nullptr || m_rightPlayer == nullptr)
	{
		return nullptr;
	}

	const Vector3 enemyPos = GetSRT().pos;

	// プレイヤーは浮いて上下しているだけなので、高さを除いた距離で比べる
	const Vector3 toLeft  = ComputeFlatVector(enemyPos, m_leftPlayer->GetSRT().pos);
	const Vector3 toRight = ComputeFlatVector(enemyPos, m_rightPlayer->GetSRT().pos);

	if (toLeft.Length() <= toRight.Length())
	{
		return m_leftPlayer;
	}
	return m_rightPlayer;
}

//----------------------------------------------------------------------------
//! 近いほうのプレイヤーへ、すぐに向く
//----------------------------------------------------------------------------
void Enemy::LookAtTarget()
{
	// 追いかける相手がいなければ、今の向きのままにする
	Player* target = FindNearestPlayer();
	if (target == nullptr)
	{
		return;
	}

	const Vector3 toTarget = ComputeFlatVector(GetSRT().pos, target->GetSRT().pos);

	// 重なっていると向きが決まらず、毎フレーム向きが大きく変わるため、今の向きのままにする
	if (toTarget.Length() < MIN_TARGET_DISTANCE)
	{
		return;
	}

	m_srt.rot.y = std::atan2(toTarget.x, toTarget.z);
}

//----------------------------------------------------------------------------
//! 今向いているほうへ進む。体がプレイヤーにくっついたら止まる
//----------------------------------------------------------------------------
void Enemy::UpdateMove(uint64_t deltaTimeMicroseconds)
{
	Player* target = FindNearestPlayer();
	if (target == nullptr)
	{
		return;
	}

	const Vector3 toTarget = ComputeFlatVector(GetSRT().pos, target->GetSRT().pos);
	const float stopDistance = BODY_RADIUS + Player::BODY_RADIUS;    // 体のふちどうしが触れる距離
	if (toTarget.Length() <= stopDistance)
	{
		return;
	}

	// +Z が正面なので、角度 θ を向いたときの前は (sinθ, 0, cosθ)
	const Vector3 forward(std::sin(m_srt.rot.y), 0.0f, std::cos(m_srt.rot.y));
	const float deltaTimeSeconds = deltaTimeMicroseconds / MICROSECONDS_PER_SECOND;
	m_srt.pos += forward * MOVE_SPEED_PER_SECOND * deltaTimeSeconds;
}

//----------------------------------------------------------------------------
//! 攻撃の段階を進める。生きている間だけ呼ぶ
//----------------------------------------------------------------------------
void Enemy::UpdateAttackPhase(uint64_t deltaTimeMicroseconds)
{
	m_attackPhaseTimerMicroseconds += deltaTimeMicroseconds;

	switch (m_attackPhase)
	{
	case EnemyAI::Chase:
		LookAtTarget();
		UpdateMove(deltaTimeMicroseconds);
		if (IsOverlappingAnyPlayer())
		{
			ChangeAttackPhase(EnemyAI::Windup);
		}
		break;

	case EnemyAI::Windup:
		if (m_attackPhaseTimerMicroseconds >= WINDUP_DURATION_MICROSECONDS)
		{
			ChangeAttackPhase(EnemyAI::Active);
		}
		break;

	case EnemyAI::Active:
		// 当たり判定が出ている間に円へ入ってきたプレイヤーにも当たる。HP を減らすのは1回の攻撃で1回だけ
		if (!m_isAttackLanded && IsAnyPlayerInAttackRange())
		{
			Player::DamageSharedHp(ATTACK_DAMAGE);
			m_isAttackLanded = true;
			std::cout << "プレイヤーにダメージ" << std::endl;
		}
		if (m_attackPhaseTimerMicroseconds >= ACTIVE_DURATION_MICROSECONDS)
		{
			ChangeAttackPhase(EnemyAI::Cooldown);
		}
		break;

	case EnemyAI::Cooldown:
		if (m_attackPhaseTimerMicroseconds >= COOLDOWN_DURATION_MICROSECONDS)
		{
			ChangeAttackPhase(EnemyAI::Chase);
		}
		break;
	}
}

//----------------------------------------------------------------------------
//! 攻撃の段階を変え、段階の時間を 0 から数え直す
//----------------------------------------------------------------------------
void Enemy::ChangeAttackPhase(EnemyAI nextPhase)
{
	m_attackPhase                  = nextPhase;
	m_attackPhaseTimerMicroseconds = 0;
	m_isAttackLanded               = false;

	// コンソールに出る数字は、0 が Chase、1 が Windup、2 が Active、3 が Cooldown
	std::cout << "攻撃の段階：" << static_cast<int>(nextPhase) << std::endl;
}

//----------------------------------------------------------------------------
//! 倒れて飛ぶ。倒れてから消えるまでだけ呼ぶ
//----------------------------------------------------------------------------
void Enemy::UpdateKnockback(uint64_t deltaTimeMicroseconds)
{
	const float deltaTimeSeconds = deltaTimeMicroseconds / MICROSECONDS_PER_SECOND;

	m_srt.pos += m_knockbackVelocity * deltaTimeSeconds;

	// 毎フレーム 0.9 倍にすると、FPS によって飛ぶ距離が変わる
	// exp で、このフレームで勢いを残す割合を出すと、FPS に関係なく同じ距離を飛ぶ
	const float decayPerSecond = DebugWindow::GetValues().m_enemyKnockbackDecayPerSecond;
	const float keepRatio = std::exp(-decayPerSecond * deltaTimeSeconds);    // 0〜1。フレームが長いほど小さい
	m_knockbackVelocity *= keepRatio;

	if (m_knockbackVelocity.Length() < MIN_KNOCKBACK_SPEED_PER_SECOND)
	{
		// 消す印を付ける。実際に消えるのは次のフレーム
		Destroy();
	}
}

//----------------------------------------------------------------------------
//! 左右のプレイヤーのどちらかに、体が重なっているかを判定する
//----------------------------------------------------------------------------
bool Enemy::IsOverlappingAnyPlayer()
{
	const bool isOverlappingLeft  = IsEnemyOverlappingPlayer(this, m_leftPlayer);
	const bool isOverlappingRight = IsEnemyOverlappingPlayer(this, m_rightPlayer);
	return isOverlappingLeft || isOverlappingRight;
}

//----------------------------------------------------------------------------
//! 左右のプレイヤーのどちらかが、攻撃の円に触れているかを判定する
//----------------------------------------------------------------------------
bool Enemy::IsAnyPlayerInAttackRange()
{
	const bool isLeftInRange  = IsPlayerInEnemyAttackRange(this, m_leftPlayer);
	const bool isRightInRange = IsPlayerInEnemyAttackRange(this, m_rightPlayer);
	return isLeftInRange || isRightInRange;
}
