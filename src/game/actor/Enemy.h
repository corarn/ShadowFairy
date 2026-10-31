#pragma once
#include "gameobject/gameobject.h"
#include "game/common/Hp.h"
#include "game/common/Units.h"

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

	// リングが今当たっているかを毎フレームもらう
	void UpdateRingHit(bool isRingHit);

	// 使うモデルの登録名
	static constexpr const char* MESH_KEY = "Enemy";
	
	static constexpr float BODY_RADIUS = 0.5f;  // 当たりの大きさ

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

	EnemyState m_state = EnemyState::Alive;  // 今の状態。同時に一つだけ

	// 前にダメージを受けてからの時間（マイクロ秒）。最初の1回は待たずに受けられるようにする
	uint64_t m_damageTimerMicroseconds = DAMAGE_INTERVAL_MICROSECONDS;

	// 攻撃段階
	EnemyAI  m_attackPhase                  = EnemyAI::Chase;  // 同時に一つだけ。m_state とは別に回る
	uint64_t m_attackPhaseTimerMicroseconds = 0;               // 段階が変わるたびに0から数えなおす
	bool     m_isAttackLanded               = false;           // 今の攻撃でもう減らしたか。1回の攻撃で1回だけにする

	Player* FindNearestPlayer() const;  // 近いほうを選ぶ

	void LookAtTarget();                                     // 近いほうにすぐに向く
	void UpdateMove(uint64_t deltaTimeMicroseconds);         // 進む
	void UpdateAttackPhase(uint64_t deltaTimeMicroseconds);  // 生きているあいだだけ呼ぶ
	void ChangeAttackPhase(EnemyAI nextPhase);               // 段階を変えて、時間を0から数え直す
	bool IsOverlappingAnyPlayer();                           // 2体のどちらかに重なっているか

	// 振り向き
	static constexpr float MIN_TARGET_DISTANCE = 0.01f;  // 近いと向きが決まらない

	// 進む・止まる
	static constexpr float MOVE_SPEED_PER_SECOND = 3.0f;  // 速度

	// モデルの向き・大きさ
	static constexpr float MODEL_FACING_OFFSET_DEGREES = 180.0f;  // モデルの正面が -Z なので反転
	static constexpr float MODEL_SCALE                 = 1.0f;
	static constexpr float MODEL_PITCH_DEGREES         = 90.0f;   // 頭が -Zを向いているので起こす

	// HP
	static constexpr int MAX_HP = 30;
	static constexpr uint64_t DAMAGE_INTERVAL_MICROSECONDS = 100 * MICROSECONDS_PER_MILLISECOND;  // 折り返しで入り直しても2回にしない。ヒットフラッシュと同じ長さ


	// 攻撃の段階の長さ（数字は仮。遊んでから調整する）
	static constexpr uint64_t WINDUP_DURATION_MICROSECONDS   = 1000 * MICROSECONDS_PER_MILLISECOND;  // 予兆。このあいだに離れれば避けられる
	static constexpr uint64_t ACTIVE_DURATION_MICROSECONDS   = 200 * MICROSECONDS_PER_MILLISECOND;   // 当たり判定が出ている
	static constexpr uint64_t COOLDOWN_DURATION_MICROSECONDS = 500 * MICROSECONDS_PER_MILLISECOND;   // すき。倒しやすくする
	static constexpr int      ATTACK_DAMAGE                  = 1;                                    // 共有HPから減らす量
};