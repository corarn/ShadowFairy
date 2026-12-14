//----------------------------------------------------------------------------
//! @file  FieldProp.h
//! @brief ステージに置く部品 FieldProp の宣言
//----------------------------------------------------------------------------
#pragma once
#include "gameobject/gameobject.h"    // 基底クラス GameObject

//! 描画に使うモデル。ポインタで持つだけなので、完全な定義は system/CMeshRenderer.h にある
class CMeshRenderer;

//============================================================================
//! ステージに置く、動かない部品
//! @detail Field で作り、Place でモデルと位置を決めます。
//!         月の光で照らすか、自分で光るかで、使うシェーダーを替えます。
//============================================================================
class FieldProp : public GameObject
{
public:
	//--------------------------------------------------------------
	//! @name 初期化
	//--------------------------------------------------------------
	//!@{

	//  所有者のシーンを指定した生成
	//! @param [in] scene この部品の所有者であるシーン
	explicit FieldProp(SceneBase* scene);

	//!@}
	//--------------------------------------------------------------
	//! @name GameObject の継承関数
	//--------------------------------------------------------------
	//!@{

	//  何もしない。モデルは Place で決める
	void Init() override;

	//  何もしない。置いた部品は動かない
	//! @param [in] deltaTimeMicroseconds 使わない
	void Update(uint64_t deltaTimeMicroseconds) override;

	//  照らし方に合ったシェーダーで、モデルを描く
	//! @param [in] deltaTimeMicroseconds 使わない
	void Draw(uint64_t deltaTimeMicroseconds) override;

	//  何もしない。モデルの持ち主は MeshManager
	void Dispose() override;

	//!@}
	//--------------------------------------------------------------
	//! @name 設定
	//--------------------------------------------------------------
	//!@{

	//  モデルと、位置・向き・大きさを決める
	//! @param [in] meshKey    モデルの登録名
	//! @param [in] position   置く位置
	//! @param [in] yawRadians Y 軸まわりの向き
	//! @param [in] scale      大きさの倍率
	//! @detail AddGameObject の中で Init が先に呼ばれるため、Init ではまだモデルが決まりません。作った後にこの関数を呼びます。
	void Place(const char* meshKey, const Vector3& position, float yawRadians, float scale);

	//  X の向きの長さだけを伸ばす。手すりを、円に沿ってすき間なく並べるため
	//! @param [in] ratio 今の長さに掛ける倍率
	void StretchX(float ratio);

	//  自分で光るかを決める
	//! @param [in] isGlowing true で自分で光る。false で月の光で照らす
	void SetGlowing(bool isGlowing);

	//!@}
	//--------------------------------------------------------------
	//! @name シェーダーの登録名
	//--------------------------------------------------------------
	//!@{

	static constexpr const char* STAGE_SHADER_KEY      = "StageShader";        //!< 月の光で照らす
	static constexpr const char* STAGE_GLOW_SHADER_KEY = "StageGlowShader";    //!< 自分で光る。光を受けない

	//!@}

private:
	//--------------------------------------------------------------
	//! @name 借りている部品
	//--------------------------------------------------------------
	//!@{

	CMeshRenderer* m_meshRenderer = nullptr;    //!< 描画に使うモデル。持ち主は MeshManager

	//!@}
	//--------------------------------------------------------------
	//! @name 状態値
	//--------------------------------------------------------------
	//!@{

	bool m_isGlowing = false;    //!< 自分で光るか

	//!@}
};
