//----------------------------------------------------------------------------
//! @file  RingWeapon.h
//! @brief 2体のプレイヤーを結ぶ線の上を往復する武器 RingWeapon の宣言
//----------------------------------------------------------------------------
#pragma once
#include "gameobject/gameobject.h"    // 基底クラス GameObject

class Player;
class CMeshRenderer;

//============================================================================
//! 2体のプレイヤーを結ぶ線の上を往復する武器
//! @detail プレイヤーは往復の途中も動くため、座標ではなく、左のプレイヤーからの距離と進む向きで持ちます。
//!         座標は毎フレーム、2体の今の位置から計算します。
//============================================================================
class RingWeapon : public GameObject
{
public:
	//--------------------------------------------------------------
	//! @name 初期化
	//--------------------------------------------------------------
	//!@{

	//  所有者のシーンを指定した生成
	//! @param [in] scene この武器の所有者であるシーン。GameObject の決まりで親クラスに渡す
	explicit RingWeapon(SceneBase* scene);

	//!@}
	//--------------------------------------------------------------
	//! @name GameObject の継承関数
	//--------------------------------------------------------------
	//!@{

	//  モデルを取り出し、大きさを決める
	void Init() override;

	//  線の上を進み、端に着いたら折り返す
	//! @param [in] deltaTimeMicroseconds 前のフレームからの経過時間（マイクロ秒）
	void Update(uint64_t deltaTimeMicroseconds) override;

	//  PBR のシェーダーで描く
	//! @param [in] deltaTimeMicroseconds 使わない
	void Draw(uint64_t deltaTimeMicroseconds) override;

	//  何もしない。モデルの持ち主は MeshManager
	void Dispose() override;

	//!@}
	//--------------------------------------------------------------
	//! @name 設定
	//--------------------------------------------------------------
	//!@{

	//  往復の両端になる2体を指定する
	//! @param [in] left  左のプレイヤー。持ち主はシーン
	//! @param [in] right 右のプレイヤー。持ち主はシーン
	//! @detail addGameObject では make_unique<T>(this) でしか作れないため、生成の後に呼びます。
	void SetPlayers(Player* left, Player* right);

	//!@}
	//--------------------------------------------------------------
	//! @name 共有する値
	//--------------------------------------------------------------
	//!@{

	//! モデルの登録名。シーンでこの名前でモデルを登録する
	static constexpr const char* MESH_KEY = "RingWeapon";

	//! PBR のシェーダーの登録名。シーンでこの名前で登録し、Draw で取り出す
	static constexpr const char* RING_PBR_SHADER_KEY = "ShaderRingPbr";

	static constexpr float HIT_RADIUS = 0.2f;              //!< 当たり判定の半径（メートル）

	static constexpr int DAMAGE = 10;                      //!< 敵の体を1回通ったときに減らす HP

	//!@}

private:
	// 往復の両端。持ち主はシーン
	Player* m_leftPlayer  = nullptr;
	Player* m_rightPlayer = nullptr;

	float m_distanceFromLeft = 0.0f;  //!< 左のプレイヤーからの距離（メートル）
	float m_direction        = 1.0f;  //!< 進む向き。+1 で右へ、-1 で左へ

	CMeshRenderer* m_meshRenderer = nullptr;  //!< 持ち主は MeshManager

	//  線の上を進み、端に着いたら折り返す
	//! @param [in] deltaTimeMicroseconds 前のフレームからの経過時間（マイクロ秒）
	void UpdateMovement(uint64_t deltaTimeMicroseconds);

	//  左のプレイヤーからの距離を、線の上の座標に直す
	//! @return 線の上の座標。両端がそろっていないときは今の位置、2体が重なっているときは左のプレイヤーの位置
	Vector3 ComputePosition() const;
};
