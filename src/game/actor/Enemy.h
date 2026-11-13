#pragma once
#include "gameobject/gameobject.h"
#include "game/common/Hp.h"
#include "game/common/Units.h"
#include "game/ui/HpBarMotion.h"
#include <d3d11.h>       // ID3D11DepthStencilState
#include <wrl/client.h>  // Microsoft::WRL::ComPtr

class Player;
class CStaticMeshRenderer;

// 追いかけてくる敵。近いほうのプレイヤーへ向いて進み、リングが通ると HP が減る
class Enemy : public GameObject
{
public:
	// シーンから生成される。親に SceneBase* を渡すのは GameObject の決まり
	explicit Enemy(SceneBase* scene);

	void Init() override;
	void Update(uint64_t deltaTimeMicroseconds) override;
	void Draw(uint64_t deltaTimeMicroseconds) override;
	void Dispose() override;

	// 追いかける候補の2体をもらう
	void SetPlayers(Player* left, Player* right);

	// リングが今当たっているかと、リングの位置を毎フレームもらう（位置は倒したときに飛ばす向きに使う）
	void UpdateRingHit(bool isRingHit, Vector3 ringWeaponPos);

	// HPバーの長さ（0.0 〜 1.0）
	float GetHpRatio() const;
	const HpBarMotion& GetHpBarMotion() const;  // バーに見せる赤と白の長さ（EnemyHpBar が読む）

	// 倒れて飛んでいる途中か（HPバーを出さないために使う）
	bool IsDying() const;

	// 使うモデルの登録名
	static constexpr const char* MESH_KEY             = "Enemy";
	static constexpr const char* HIT_FLASH_SHADER_KEY = "ShaderHitFlash";  // 当たった瞬間に白く塗るシェーダーの登録名
	
	static constexpr float BODY_RADIUS   = 0.5f;  // 当たりの大きさ
	static constexpr float ATTACK_RADIUS = 1.5f;  // 足元の円もこの大きさで描く

	// 予告の円を描くときの設定を作る。PlayScene::LoadResources から1回だけ呼ぶ
	static void CreateWarningDepthState();

private:
	// 敵の状態
	enum class EnemyState
	{
		Alive,
		Dying,
		NUM_OF_TYPE
	};

	// 生きているあいだに何をしているか。倒れたら見ない
	enum class EnemyAI
	{
		Chase,     // 追跡
		Windup,    // 予兆
		Active,    // 当たり判定が出ている
		Cooldown,  // すき
	};

	// 描画に使うモデル。持ち主は MeshManager
	CStaticMeshRenderer* m_meshRenderer  = nullptr;

	// 追いかける候補の2体（持ち主はシーン）
	Player* m_leftPlayer  = nullptr;
	Player* m_rightPlayer = nullptr;

	bool m_isRingHitLastFrame = false;  // 入った瞬間だけダメージにするため

	Hp m_hp; // 1体ずつ自分のHP
	HpBarMotion m_hpBarMotion;  // バーに見せるための値。本当の HP は m_hp

	EnemyState m_state = EnemyState::Alive;  // 今の状態。同時に一つだけ

	Vector3 m_knockbackVelocity = Vector3(0.0f, 0.0f, 0.0f);  // 倒れて飛ぶ勢い(向き × 速さ)。歩く速さとは別に持つ

	// 前にダメージを受けてからの時間（マイクロ秒）。最初の1回は待たずに受けられるようにする
	uint64_t m_damageTimerMicroseconds       = DAMAGE_INTERVAL_MICROSECONDS;
	uint64_t m_hitStopRemainingMicroseconds  = 0;  // 0 より大きいあいだは動かない
	uint64_t m_hitFlashRemainingMicroseconds = 0;  // 0 より大きいあいだは白く描く

	// 攻撃段階
	EnemyAI  m_attackPhase                  = EnemyAI::Chase;  // 同時に一つだけ。m_state とは別に回る
	uint64_t m_attackPhaseTimerMicroseconds = 0;               // 段階が変わるたびに0から数えなおす
	bool     m_isAttackLanded               = false;           // 今の攻撃でもう減らしたか。1回の攻撃で1回だけにする

	// 重なった円どうしで奥行きを奪い合ってチラつかないように、奥行きは比べるが書き込まない。敵みんなで1つを使う
	static Microsoft::WRL::ComPtr<ID3D11DepthStencilState> m_warningDepthState;

	Player* FindNearestPlayer() const;  // 近いほうを選ぶ

	void LookAtTarget();                                     // 近いほうにすぐに向く
	void UpdateMove(uint64_t deltaTimeMicroseconds);         // 進む
	void UpdateAttackPhase(uint64_t deltaTimeMicroseconds);  // 生きているあいだだけ呼ぶ
	void ChangeAttackPhase(EnemyAI nextPhase);               // 段階を変えて、時間を0から数え直す
	void UpdateKnockback(uint64_t deltaTimeMicroseconds);    // 倒れてから消えるまでだけ呼ぶ
	bool IsOverlappingAnyPlayer();                           // 2体のどちらかに重なっているか
	bool IsAnyPlayerInAttackRange();                         // 2体のどちらかが攻撃の円に触れているか

	// メンバの最初の値（宣言の所の = ）に使うので .h に置く
	static constexpr uint64_t DAMAGE_INTERVAL_MICROSECONDS = 100 * MICROSECONDS_PER_MILLISECOND;  // 折り返しで入り直しても2回にしない。ヒットフラッシュと同じ長さ
};