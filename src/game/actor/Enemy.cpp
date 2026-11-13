#include "Enemy.h"
#include <cmath>      // std::atan2, std::sin, std::cos, std::exp
#include <iostream>   // std::cout
#include "Player.h"
#include "RingWeapon.h"
#include "system/meshmanager.h"
#include "system/CStaticMeshRenderer.h"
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
	// 振り向き
	constexpr float MIN_TARGET_DISTANCE = 0.01f;  // 近いと向きが決まらない

	// 進む・止まる
	constexpr float MOVE_SPEED_PER_SECOND = 3.0f;  // 速度

	// ノックバック
	constexpr float MIN_KNOCKBACK_SPEED_PER_SECOND = 0.5f;   // これより遅くなったら消す。float は == 0 で比べないので

	// モデルの向き・大きさ
	constexpr float MODEL_FACING_OFFSET_DEGREES = 180.0f;  // モデルの正面が -Z なので反転
	constexpr float MODEL_SCALE                 = 1.0f;
	constexpr float MODEL_PITCH_DEGREES         = 90.0f;   // 頭が -Zを向いているので起こす

	// HP
	constexpr int MAX_HP = 30;

	// 攻撃の段階の長さ（数字は仮。遊んでから調整する）
	constexpr uint64_t WINDUP_DURATION_MICROSECONDS   = 1000 * MICROSECONDS_PER_MILLISECOND;  // 予兆
	constexpr uint64_t ACTIVE_DURATION_MICROSECONDS   = 200  * MICROSECONDS_PER_MILLISECOND;  // 当たり判定が出ている
	constexpr uint64_t COOLDOWN_DURATION_MICROSECONDS = 500  * MICROSECONDS_PER_MILLISECOND;  // すき
	constexpr int      ATTACK_DAMAGE                  = 1;                                    // 共有HPから減らす量

	// 攻撃の予告の円
	constexpr float WARNING_CIRCLE_HEIGHT = 0.02f;                          // 薄い板にする
	const Color     WARNING_RANGE_COLOR   = Color(1.0f, 0.6f, 0.0f, 0.2f);  // 外枠：届く範囲
	const Color     WARNING_FILL_COLOR    = Color(1.0f, 0.3f, 0.0f, 0.2f);  // 中：溜まり具合

	// ヒットストップ（普通の当たりの時間とフラッシュの時間は DebugWindow のつまみで決める）
	constexpr uint64_t FINISH_HIT_STOP_RATIO = 2;  // 倒した一撃は「倒した」と伝わるように、普通の何倍止めるか
}

// .h で宣言した static メンバの本体。ここで1つだけ作られる
Microsoft::WRL::ComPtr<ID3D11DepthStencilState> Enemy::m_warningDepthState;

void Enemy::CreateWarningDepthState()
{
	D3D11_DEPTH_STENCIL_DESC depthStencilDesc;
	ZeroMemory(&depthStencilDesc, sizeof(depthStencilDesc));
	depthStencilDesc.DepthEnable    = TRUE;                         // 比べる：ステージやプレイヤーの後ろには隠れる
	depthStencilDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;  // 書き込まない：これがチラつき対策の本体
	depthStencilDesc.DepthFunc      = D3D11_COMPARISON_LESS_EQUAL;  // Renderer の普段の設定と同じ
	depthStencilDesc.StencilEnable  = FALSE;

	const HRESULT result = Renderer::GetDevice()->CreateDepthStencilState(&depthStencilDesc, m_warningDepthState.GetAddressOf());
	if (FAILED(result))
	{
		std::cout << "予告の円の深度設定を作れなかった" << std::endl;
	}
}

Enemy::Enemy(SceneBase* scene)
	: GameObject(scene)
	, m_hp(MAX_HP)
{

}

void Enemy::Init()
{
	// PlayScene が MeshManager に預けたモデルを借りる
	m_meshRenderer = MeshManager::getRenderer<CStaticMeshRenderer>(MESH_KEY);

	m_srt.scale = Vector3(MODEL_SCALE, MODEL_SCALE, MODEL_SCALE);
	m_srt.rot.x = RADIANS_PER_DEGREE * MODEL_PITCH_DEGREES;
}

void Enemy::Update(uint64_t deltaTimeMicroseconds)
{
	// バーの動きは、ヒットストップで止まっていても進める（ゲームは止めても演出は止めない）
	m_hpBarMotion.Update(GetHpRatio(), deltaTimeMicroseconds);

	// 白く光る時間は、止まっていても減らす（ゲームは止めても演出は止めない）
	if (deltaTimeMicroseconds >= m_hitFlashRemainingMicroseconds)
	{
		m_hitFlashRemainingMicroseconds = 0;
	}
	else
	{
		m_hitFlashRemainingMicroseconds -= deltaTimeMicroseconds;
	}

	// ヒットストップ中は残りの時間を減らすだけで、動かない
	if (m_hitStopRemainingMicroseconds > 0)
	{
		// uint64_t は 0 より下まで引くと巨大な数になるので、先に比べる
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

			// オンに戻した瞬間に、溜めの続きから攻撃が来ないように。毎フレーム戻すと std::cout が毎フレーム出るので、違うときだけ戻す
			if (m_attackPhase != EnemyAI::Chase)
			{
				ChangeAttackPhase(EnemyAI::Chase);
			}
		}
		break;

	case EnemyState::Dying:
		UpdateKnockback(deltaTimeMicroseconds);  // ヒットストップ中はここに来ないので、止まって終わってから飛ぶ
		break;
	}

	// 前にダメージを受けてからの時間を進める
	m_damageTimerMicroseconds += deltaTimeMicroseconds;
}

void Enemy::Draw(uint64_t deltaTimeMicroseconds)
{
	// 借りそこねたら描かない（落ちるより原因を追いやすい）
	if (m_meshRenderer == nullptr)
	{
		return;
	}
	// 見た目だけ回す。m_srt は進む向きにも使うので、コピーを回す
	SRT drawSrt = m_srt;                                                // コピーを作る
	drawSrt.rot.y += RADIANS_PER_DEGREE * MODEL_FACING_OFFSET_DEGREES;  // コピーだけ 180° 回す

	Matrix4x4 worldMatrix = drawSrt.GetMatrix();  // コピーから行列を作る
	Renderer::SetWorldMatrix(&worldMatrix);       // それをGPUへ
	const bool isHitFlashing = (m_hitFlashRemainingMicroseconds > 0);

	// 光っているあいだだけ、白く塗るシェーダーに切り替える
	if (isHitFlashing == true)
	{
		ShaderManager::getShader<CShader>(HIT_FLASH_SHADER_KEY)->SetGPU();
	}

	m_meshRenderer->Draw();  // 描く

	// 戻さないと、このあとに描くプレイヤーやリングまで白くなる
	if (isHitFlashing == true)
	{
		ShaderManager::getShader<CShader>(SHADER_3D_KEY)->SetGPU();
	}

	// 死にかけ（Dying）のあいだは、溜めの途中で倒されても出さない
	const bool isWindingUp = (m_state == EnemyState::Alive) && (m_attackPhase == EnemyAI::Windup);
	if (isWindingUp == true)
	{
		const Vector3 position = GetSRT().pos;
		const float windupRatio = static_cast<float>(m_attackPhaseTimerMicroseconds) / static_cast<float>(WINDUP_DURATION_MICROSECONDS);  // 0.0＝溜め始め、1.0＝攻撃

		// 円を描くあいだだけ、奥行きを書かない設定にする
		Renderer::GetDeviceContext()->OMSetDepthStencilState(m_warningDepthState.Get(), 0);

		// 外枠：最初から最後の大きさで出す
		CylinderDrawerDraw
		(
			ATTACK_RADIUS,
			WARNING_CIRCLE_HEIGHT,
			WARNING_RANGE_COLOR,
			position.x, 0.0f, position.z  // 円柱の底が y=0 になる
		);
		// 中：外枠に届いた瞬間に攻撃。外枠と同じ高さだと重なってチラつくので、外枠の上に乗せる
		CylinderDrawerDraw
		(
			ATTACK_RADIUS * windupRatio,
			WARNING_CIRCLE_HEIGHT,
			WARNING_FILL_COLOR,
			position.x, WARNING_CIRCLE_HEIGHT, position.z
		);
		ShaderManager::getShader<CShader>(SHADER_3D_KEY)->SetGPU();  // CylinderDrawerDraw が自分のシェーダーに切り替えるので戻す
		Renderer::SetDepthEnable(true);  // 戻さないと、このあとに描く敵やプレイヤーが奥行きを書かず、前後が逆に見える
	}
}

void Enemy::Dispose()
{

}

void Enemy::SetPlayers(Player* left, Player* right)
{
	// 2体を覚えておく
	m_leftPlayer  = left;
	m_rightPlayer = right;
}

void Enemy::UpdateRingHit(bool isRingHit, Vector3 ringWeaponPos)
{
	// 倒れた敵にもう一度当たると「倒した」が2回になる
	if (m_state == EnemyState::Dying)
	{
		return;
	}

	// 入った瞬間＝今は当たっていて、1フレーム前は当たっていなかった
	const bool isRingReachIn = (isRingHit == true) && (m_isRingHitLastFrame == false);

	if (isRingReachIn && m_damageTimerMicroseconds >= DAMAGE_INTERVAL_MICROSECONDS)
	{
		m_hp.Damage(RingWeapon::DAMAGE);
		m_hpBarMotion.StartChipHold();  // 減ったぶんを白く残す
		m_damageTimerMicroseconds       = 0;
		// つまみはミリ秒の int なので、マイクロ秒の uint64_t に直す
		const DebugValues& values = DebugWindow::GetValues();
		const uint64_t hitStopMicroseconds = static_cast<uint64_t>(values.m_enemyHitStopMilliseconds) * MICROSECONDS_PER_MILLISECOND;
		m_hitStopRemainingMicroseconds  = hitStopMicroseconds;                                                                       // 当たった敵だけ止める
		m_hitFlashRemainingMicroseconds = static_cast<uint64_t>(values.m_enemyHitFlashMilliseconds) * MICROSECONDS_PER_MILLISECOND;  // 当たった敵だけ白く光らせる
		std::cout << "敵にダメージ" << std::endl;

		if (m_hp.IsEmpty())
		{
			std::cout << "敵を倒した" << std::endl;
			m_state = EnemyState::Dying;
			// 飛ばす向き＝リングの中心 → 敵。高さは見ない
			Vector3 ringToEnemy = ComputeFlatVector(ringWeaponPos, GetSRT().pos);
			ringToEnemy.Normalize();                                                       // 長さを1にそろえる。遠くても近くても同じ強さで飛ばすため
			m_knockbackVelocity = ringToEnemy * values.m_enemyKnockbackSpeedPerSecond;     // 向き（長さ１）×速さ
			m_hitStopRemainingMicroseconds = FINISH_HIT_STOP_RATIO * hitStopMicroseconds;  // 普通の当たりの時間を上書きする
		}
	}

	m_isRingHitLastFrame = isRingHit;  // 次のフレームの「1フレーム前」になる
}

float Enemy::GetHpRatio() const
{
	return m_hp.GetRatio();
}

bool Enemy::IsDying() const
{
	return m_state == EnemyState::Dying;
}

const HpBarMotion& Enemy::GetHpBarMotion() const
{
	return m_hpBarMotion;
}

Player* Enemy::FindNearestPlayer() const
{
	// 2体がそろうまでは選べない
	if (m_leftPlayer == nullptr || m_rightPlayer == nullptr)
	{
		return nullptr;
	}

	const Vector3 enemyPos = GetSRT().pos;

	// 敵から左右のプレイヤーへの矢印。プレイヤーは浮いて上下しているだけなので、高さは見ない
	const Vector3 toLeft  = ComputeFlatVector(enemyPos, m_leftPlayer->GetSRT().pos);
	const Vector3 toRight = ComputeFlatVector(enemyPos, m_rightPlayer->GetSRT().pos);

	if (toLeft.Length() <= toRight.Length())
	{
		return m_leftPlayer;
	}
	return m_rightPlayer;
}

void Enemy::LookAtTarget()
{
	// 追いかける相手がおらんかったら今のまま
	Player* target = FindNearestPlayer();
	if (target == nullptr)
	{
		return;
	}

	// 敵からプレイヤーへの矢印
	const Vector3 toTarget = ComputeFlatVector(GetSRT().pos, target->GetSRT().pos);

	// 重なってるとき向きが決まらず暴れるから、今のまま
	if (toTarget.Length() < MIN_TARGET_DISTANCE)
	{
		return;
	}

	m_srt.rot.y = std::atan2(toTarget.x, toTarget.z);
}

void Enemy::UpdateMove(uint64_t deltaTimeMicroseconds)
{
	// 追う相手がいなければ止まる
	Player* target = FindNearestPlayer();
	if (target == nullptr)
	{
		return;
	}

	// 体どうしがくっつく距離まで来たら止まる
	const Vector3 toTarget = ComputeFlatVector(GetSRT().pos, target->GetSRT().pos);
	const float stopDistance = BODY_RADIUS + Player::BODY_RADIUS;
	if (toTarget.Length() <= stopDistance)
	{
		return;
	}

	// 今向いているほうへ進む（+Z が正面なので、角度 θ の前は (sinθ, 0, cosθ)）
	const Vector3 forward(std::sin(m_srt.rot.y), 0.0f, std::cos(m_srt.rot.y));
	const float deltaTimeSeconds = deltaTimeMicroseconds / MICROSECONDS_PER_SECOND;
	m_srt.pos += forward * MOVE_SPEED_PER_SECOND * deltaTimeSeconds;
}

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
		// 止まって溜める
		if (m_attackPhaseTimerMicroseconds >= WINDUP_DURATION_MICROSECONDS)
		{
			ChangeAttackPhase(EnemyAI::Active);
		}
		break;

	case EnemyAI::Active:
		// 当たり判定が出ているあいだに入ってきても当たる。1回の攻撃で１回だけ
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

void Enemy::ChangeAttackPhase(EnemyAI nextPhase)
{
	m_attackPhase                  = nextPhase;
	m_attackPhaseTimerMicroseconds = 0;
	m_isAttackLanded               = false;

	// 0=Chase 1=Windup 2=Active 3=Cooldown
	std::cout << "攻撃の段階：" << static_cast<int>(nextPhase) << std::endl;
}

void Enemy::UpdateKnockback(uint64_t deltaTimeMicroseconds)
{
	const float deltaTimeSeconds = deltaTimeMicroseconds / MICROSECONDS_PER_SECOND;

	// 勢いのぶんだけ進む
	m_srt.pos += m_knockbackVelocity * deltaTimeSeconds;

	// 毎フレーム × 0.9 にしないのは、FPS で飛ぶ距離が変わってしまうから
	const float decayPerSecond = DebugWindow::GetValues().m_enemyKnockbackDecayPerSecond;
	const float keepRatio = std::exp(-decayPerSecond * deltaTimeSeconds);  // このフレームで残す割合
	m_knockbackVelocity *= keepRatio;

	// 遅くなったら消す
	if (m_knockbackVelocity.Length() < MIN_KNOCKBACK_SPEED_PER_SECOND)
	{
		Destroy();  // 消す印。実際は次のフレームで消える
	}
}

bool Enemy::IsOverlappingAnyPlayer()
{
	const bool isOverlappingLeft  = IsEnemyOverlappingPlayer(this, m_leftPlayer);
	const bool isOverlappingRight = IsEnemyOverlappingPlayer(this, m_rightPlayer);
	return isOverlappingLeft || isOverlappingRight;
}

bool Enemy::IsAnyPlayerInAttackRange()
{
	const bool isLeftInRange  = IsPlayerInEnemyAttackRange(this, m_leftPlayer);
	const bool isRightInRange = IsPlayerInEnemyAttackRange(this, m_rightPlayer);
	return isLeftInRange || isRightInRange;
}