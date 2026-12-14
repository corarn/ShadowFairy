//----------------------------------------------------------------------------
//! @file  Enemy.h
//! @brief プレイヤーを追いかけて攻撃する敵 Enemy の宣言
//----------------------------------------------------------------------------
#pragma once
#include "gameobject/gameobject.h"    // 基底クラス GameObject
#include "game/common/Hp.h"           // 値メンバーの型 Hp
#include "game/common/Units.h"        // メンバーの最初の値に使う MICROSECONDS_PER_MILLISECOND
#include "game/ui/HpBarMotion.h"      // 値メンバーの型 HpBarMotion
#include <d3d11.h>                    // static メンバーの型 ID3D11DepthStencilState
#include <wrl/client.h>               // static メンバーの型 Microsoft::WRL::ComPtr

//! 追いかける相手。ポインタで持つだけなので、完全な定義は Player.h にある
class Player;

//! 描画に使うモデル。ポインタで持つだけなので、完全な定義は system/CMeshRenderer.h にある
class CMeshRenderer;

//============================================================================
//! プレイヤーを追いかけて攻撃する敵
//! @detail 近いほうのプレイヤーへ向いて進み、重なると、予兆・攻撃・すきの順に攻撃します。
//!         リングが体に入るたびに HP が減り、0 になると倒れて飛び、消えます。
//============================================================================
class Enemy : public GameObject
{
public:
	//--------------------------------------------------------------
	//! @name 初期化
	//--------------------------------------------------------------
	//!@{

	//  所有者のシーンを指定した生成
	//! @param [in] scene この敵の所有者であるシーン。GameObject の決まりで親クラスに渡す
	explicit Enemy(SceneBase* scene);

	//!@}
	//--------------------------------------------------------------
	//! @name GameObject の継承関数
	//--------------------------------------------------------------
	//!@{

	//  モデルを取り出し、大きさと傾きを決める
	void Init() override;

	//  1フレームぶん、追いかける・攻撃する・飛ぶのどれかを進める
	//! @param [in] deltaTimeMicroseconds 前のフレームからの経過時間（マイクロ秒）
	void Update(uint64_t deltaTimeMicroseconds) override;

	//  体と、攻撃の予告の円を描く
	//! @param [in] deltaTimeMicroseconds 使わない
	void Draw(uint64_t deltaTimeMicroseconds) override;

	//  何もしない。モデルの持ち主は MeshManager
	void Dispose() override;

	//!@}
	//--------------------------------------------------------------
	//! @name 設定
	//--------------------------------------------------------------
	//!@{

	//  追いかける候補の2体を指定する
	//! @param [in] left  左のプレイヤー。持ち主はシーン
	//! @param [in] right 右のプレイヤー。持ち主はシーン
	void SetPlayers(Player* left, Player* right);

	//  リングが当たっているかを毎フレーム指定し、体に入った瞬間だけ HP を減らす
	//! @param [in] isRingHit     リングが今、体に触れているか
	//! @param [in] ringWeaponPos リングの位置。倒したときに飛ばす向きの計算に使う
	void UpdateRingHit(bool isRingHit, Vector3 ringWeaponPos);

	//!@}
	//--------------------------------------------------------------
	//! @name 取得
	//--------------------------------------------------------------
	//!@{

	//  HP の残りの割合
	//! @return 0.0〜1.0
	float GetHpRatio() const;

	//  HP バーに見せる赤と白の長さ。EnemyHpBar で読む
	const HpBarMotion& GetHpBarMotion() const;

	//  倒れて飛んでいる途中かを判定する。HP バーを出さないために使う
	//! @retval true  倒れて飛んでいる途中
	//! @retval false 生きている
	bool IsDying() const;

	//!@}
	//--------------------------------------------------------------
	//! @name 共有する値
	//--------------------------------------------------------------
	//!@{

	static constexpr const char* MESH_KEY             = "Enemy";    //!< モデルの登録名

	//! リングが当たった瞬間に、体を白く塗るシェーダーの登録名
	static constexpr const char* HIT_FLASH_SHADER_KEY = "ShaderHitFlash";

	static constexpr float BODY_RADIUS   = 0.5f;    //!< 当たり判定の半径（メートル）
	static constexpr float ATTACK_RADIUS = 1.5f;    //!< 攻撃が届く半径（メートル）。予告として足元に出す円も、この大きさで描く

	//!@}
	//--------------------------------------------------------------
	//! @name 描画の準備
	//--------------------------------------------------------------
	//!@{

	//  予告の円を描くときの深度の設定を作る。シーンの読み込みで1回だけ呼ぶ
	static void CreateWarningDepthState();

	//!@}

private:
	//--------------------------------------------------------------
	//! 敵の生き死にの状態
	//--------------------------------------------------------------
	enum class EnemyState
	{
		Alive,         //!< 生きている
		Dying,         //!< 倒れて飛んでいる
		NUM_OF_TYPE    //!< 状態の数
	};

	//--------------------------------------------------------------
	//! 生きている間の攻撃の段階。倒れたら使わない
	//--------------------------------------------------------------
	enum class EnemyAI
	{
		Chase,       //!< 追いかける
		Windup,      //!< 止まって溜める（予兆）
		Active,      //!< 当たり判定が出ている
		Cooldown,    //!< 攻撃の後のすき
	};

	//--------------------------------------------------------------
	//! @name 借りている部品
	//--------------------------------------------------------------
	//!@{

	CMeshRenderer* m_meshRenderer  = nullptr;    //!< 描画に使うモデル。持ち主は MeshManager

	Player* m_leftPlayer  = nullptr;    //!< 追いかける候補の左のプレイヤー。持ち主はシーン
	Player* m_rightPlayer = nullptr;    //!< 追いかける候補の右のプレイヤー。持ち主はシーン

	//!@}
	//--------------------------------------------------------------
	//! @name 状態値
	//--------------------------------------------------------------
	//!@{

	//! 前のフレームでリングが当たっていたか。体に入った瞬間だけダメージにするために持つ
	bool m_isRingHitLastFrame = false;

	Hp m_hp;                      //!< 1体ずつの HP
	HpBarMotion m_hpBarMotion;    //!< HP バーに見せる長さ。本当の HP は m_hp

	EnemyState m_state = EnemyState::Alive;    //!< 今の状態

	//! 倒れて飛ぶ勢い（向き × 速さ、メートル毎秒）。歩く速さとは別に持つ
	Vector3 m_knockbackVelocity = Vector3(0.0f, 0.0f, 0.0f);

	//! 前にダメージを受けてからの時間（マイクロ秒）。最初の1回は待たずに受けられるよう、間隔の値で始める
	uint64_t m_damageTimerMicroseconds       = DAMAGE_INTERVAL_MICROSECONDS;

	//! ヒットストップの残りの時間（マイクロ秒）。0 より大きい間は動かない
	uint64_t m_hitStopRemainingMicroseconds  = 0;

	//! 白く光る残りの時間（マイクロ秒）。0 より大きい間は白く描く
	uint64_t m_hitFlashRemainingMicroseconds = 0;

	EnemyAI  m_attackPhase                  = EnemyAI::Chase;    //!< m_state とは別に進む
	uint64_t m_attackPhaseTimerMicroseconds = 0;                 //!< 段階が変わるたびに 0 から数え直す

	//! 今の攻撃でもう HP を減らしたか。1回の攻撃で減らすのは1回だけにする
	bool     m_isAttackLanded               = false;

	//!@}
	//--------------------------------------------------------------
	//! @name 敵の全員で使うリソース
	//--------------------------------------------------------------
	//!@{

	//! 予告の円を描くときの深度の設定。奥行きは比べるが、書き込まない
	//! 書き込むと、重なった円どうしで奥行きを取り合い、ちらつく。敵の全員で1つを使う
	static Microsoft::WRL::ComPtr<ID3D11DepthStencilState> m_warningDepthState;

	//!@}
	//--------------------------------------------------------------
	//! @name 内部処理
	//--------------------------------------------------------------
	//!@{

	//  左右のプレイヤーのうち、近いほう
	//! @return 近いほうのプレイヤー。2体がそろうまでは nullptr
	Player* FindNearestPlayer() const;

	//  近いほうのプレイヤーへ、すぐに向く
	void LookAtTarget();

	//  今向いているほうへ進む。体がプレイヤーにくっついたら止まる
	//! @param [in] deltaTimeMicroseconds 前のフレームからの経過時間（マイクロ秒）
	void UpdateMove(uint64_t deltaTimeMicroseconds);

	//  攻撃の段階を進める。生きている間だけ呼ぶ
	//! @param [in] deltaTimeMicroseconds 前のフレームからの経過時間（マイクロ秒）
	void UpdateAttackPhase(uint64_t deltaTimeMicroseconds);

	//  攻撃の段階を変え、段階の時間を 0 から数え直す
	//! @param [in] nextPhase 次の段階
	void ChangeAttackPhase(EnemyAI nextPhase);

	//  倒れて飛ぶ。倒れてから消えるまでだけ呼ぶ
	//! @param [in] deltaTimeMicroseconds 前のフレームからの経過時間（マイクロ秒）
	void UpdateKnockback(uint64_t deltaTimeMicroseconds);

	//  左右のプレイヤーのどちらかに、体が重なっているかを判定する
	//! @retval true  どちらかに重なっている
	//! @retval false どちらにも重なっていない
	bool IsOverlappingAnyPlayer();

	//  左右のプレイヤーのどちらかが、攻撃の円に触れているかを判定する
	//! @retval true  どちらかが触れている
	//! @retval false どちらも触れていない
	bool IsAnyPlayerInAttackRange();

	//!@}
	//--------------------------------------------------------------
	//! @name 定数
	//--------------------------------------------------------------
	//!@{

	//! ダメージを受けられる間隔。リングが折り返しで体に入り直しても、2回のダメージにしないため
	//! ヒットフラッシュと同じ長さ。メンバーの最初の値（宣言の = ）に使うため、.h に置く
	static constexpr uint64_t DAMAGE_INTERVAL_MICROSECONDS = 100 * MICROSECONDS_PER_MILLISECOND;

	//!@}
};
