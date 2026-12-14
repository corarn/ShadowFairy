//----------------------------------------------------------------------------
//! @file  Player.h
//! @brief 左右の手で1体ずつ動かすプレイヤー Player の宣言
//----------------------------------------------------------------------------
#pragma once
#include "gameobject/gameobject.h"     // 基底クラス GameObject
#include "game/common/Hp.h"            // 値メンバーの型 Hp
#include "game/common/InputLayer.h"    // 値メンバーの型 PlayerSide

//! 体と羽のモデル。ポインタで持つだけなので、完全な定義は system/CMeshRenderer.h にある
class CMeshRenderer;

//============================================================================
//! 左右の手で1体ずつ動かすプレイヤー
//! @detail 左右のどちらで動かすかを生成の後に指定するため、同じクラスから2体を別々に動かせます。
//!         HP は2体で1つを共有します。
//============================================================================
class Player : public GameObject
{
public:
	//--------------------------------------------------------------
	//! @name 初期化
	//--------------------------------------------------------------
	//!@{

	//  所有者のシーンを指定した生成
	//! @param [in] scene このプレイヤーの所有者であるシーン。GameObject の決まりで親クラスに渡す
	explicit Player(SceneBase* scene);

	//!@}
	//--------------------------------------------------------------
	//! @name GameObject の継承関数
	//--------------------------------------------------------------
	//!@{

	//  体と羽のモデルを取り出し、大きさと傾きを決める
	void Init() override;

	//  入力で進み、上下に揺れて浮く
	//! @param [in] deltaTimeMicroseconds 前のフレームからの経過時間（マイクロ秒）
	void Update(uint64_t deltaTimeMicroseconds) override;

	//  体と羽を、ふちが光るシェーダーで描く
	//! @param [in] deltaTimeMicroseconds 使わない
	void Draw(uint64_t deltaTimeMicroseconds) override;

	//  何もしない。モデルの持ち主は MeshManager
	void Dispose() override;

	//!@}
	//--------------------------------------------------------------
	//! @name 設定
	//--------------------------------------------------------------
	//!@{

	//  左右のどちらの手で動かすかを指定する。生成の後にシーンから呼ぶ
	//! @param [in] side 動かす手
	void SetSide(PlayerSide side);

	//  画面の奥と右の、ワールドでの向きを指定する。カメラが回っても、入力した画面の奥へ進むため
	//! @param [in] forward 画面の奥の向き
	//! @param [in] right   画面の右の向き
	void SetCameraDirections(const Vector3& forward, const Vector3& right);

	//!@}
	//--------------------------------------------------------------
	//! @name 2体で共有する HP
	//--------------------------------------------------------------
	//!@{

	//  共有 HP を満タンに戻す。static の値は前のプレイから残るため、シーンの初期化で呼ぶ
	static void RefillSharedHp();

	//  共有 HP が 0 かを判定する。シーンでゲームオーバーにするかを決めるときに使う
	//! @retval true  0
	//! @retval false まだ残っている
	static bool IsSharedHpEmpty();

	//  共有 HP を減らす。攻撃が当たったときに、攻撃した側から呼ぶ
	//! @param [in] amount 減らす量
	static void DamageSharedHp(int amount);

	//  共有 HP の残りの割合。HpBar の長さに使う
	//! @return 0.0〜1.0
	static float GetSharedHpRatio();

	//!@}
	//--------------------------------------------------------------
	//! @name 共有する値
	//--------------------------------------------------------------
	//!@{

	//! 体のモデルの登録名。羽は羽ばたかせるため、体と別のモデルにする
	static constexpr const char* MESH_KEY            = "player";
	static constexpr const char* WING_LEFT_MESH_KEY  = "playerWingLeft";     //!< 左の羽のモデルを登録する名前
	static constexpr const char* WING_RIGHT_MESH_KEY = "playerWingRight";    //!< 右の羽のモデルを登録する名前

	//! ふちを光らせるシェーダーの登録名
	static constexpr const char* RIM_LIGHT_SHADER_KEY = "ShaderRimLight";

	//! 当たり判定の半径（メートル）。キャラクターの大きさが変わったら見直す
	static constexpr float BODY_RADIUS = 0.33f;

	//!@}

private:
	//--------------------------------------------------------------
	//! @name 2体で共有する値
	//--------------------------------------------------------------
	//!@{

	static Hp m_sharedHp;    //!< 2体で共有する HP

	//!@}
	//--------------------------------------------------------------
	//! @name 設定値
	//--------------------------------------------------------------
	//!@{

	PlayerSide m_side = PlayerSide::Left;    //!< どちらの手で動かすか

	//!@}
	//--------------------------------------------------------------
	//! @name 借りている部品
	//--------------------------------------------------------------
	//!@{

	CMeshRenderer* m_meshRenderer      = nullptr;    //!< 体。持ち主は MeshManager
	CMeshRenderer* m_wingLeftRenderer  = nullptr;    //!< 左の羽。持ち主は MeshManager
	CMeshRenderer* m_wingRightRenderer = nullptr;    //!< 右の羽。持ち主は MeshManager

	//!@}
	//--------------------------------------------------------------
	//! @name 状態値
	//--------------------------------------------------------------
	//!@{

	float m_elapsedSeconds = 0.0f;    //!< 浮く動きと羽ばたきで、sin に入れる時間

	//! 画面の奥の、ワールドでの向き。最初の値は、始めたときのカメラ（-Z から +Z を見る）に合わせる
	Vector3 m_screenForward = Vector3(0.0f, 0.0f, 1.0f);
	Vector3 m_screenRight   = Vector3(1.0f, 0.0f, 0.0f);    //!< 画面の右の、ワールドでの向き。最初の値の決め方は奥と同じ

	//!@}
	//--------------------------------------------------------------
	//! @name 内部処理
	//--------------------------------------------------------------
	//!@{

	//  入力した向きへ進み、進む向きへ体を向ける
	//! @param [in] deltaTimeMicroseconds 前のフレームからの経過時間（マイクロ秒）
	void Move(uint64_t deltaTimeMicroseconds);

	//  上下に揺らし、浮いているように見せる
	//! @param [in] deltaTimeMicroseconds 前のフレームからの経過時間（マイクロ秒）
	void Hover(uint64_t deltaTimeMicroseconds);

	//  羽を付け根で回し、体にくっつけて描く
	//! @param [in] bodyMatrix 体のワールド行列
	void DrawWings(const Matrix4x4& bodyMatrix);

	//!@}
};
