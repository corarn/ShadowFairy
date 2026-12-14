//----------------------------------------------------------------------------
//! @file  StoneFloor.h
//! @brief 広場の大理石の床 StoneFloor の宣言
//----------------------------------------------------------------------------
#pragma once
#include "gameobject/gameobject.h"    // 基底クラス GameObject
#include "system/CTexture.h"          // 値メンバーの型 CTexture

//! 床の円い板のモデル。ポインタで持つだけなので、完全な定義は system/CMeshRenderer.h にある
class CMeshRenderer;

//============================================================================
//! 広場の大理石の床
//! @detail 床の円い板（シーンで作って MeshManager に登録する）に、大理石の画像を広場の座標で敷きつめます。
//!         月の光の当て方は FieldProp と同じです。FieldProp と分けたのは、床だけ画像を使い、画像を読むシェーダーに替えるためです。
//============================================================================
class StoneFloor : public GameObject
{
public:
	//--------------------------------------------------------------
	//! @name 初期化
	//--------------------------------------------------------------
	//!@{

	//  所有者のシーンを指定した生成
	//! @param [in] scene この床の所有者であるシーン
	explicit StoneFloor(SceneBase* scene);

	//!@}
	//--------------------------------------------------------------
	//! @name GameObject の継承関数
	//--------------------------------------------------------------
	//!@{

	//  床の板と大理石の画像を用意し、上の面が y=0 に来る高さに置く
	void Init() override;

	//  何もしない。床は動かない
	//! @param [in] deltaTimeMicroseconds 使わない
	void Update(uint64_t deltaTimeMicroseconds) override;

	//  床のシェーダーで、大理石の画像を敷いた床を描く
	//! @param [in] deltaTimeMicroseconds 使わない
	void Draw(uint64_t deltaTimeMicroseconds) override;

	//  何もしない
	void Dispose() override;

	//!@}

	//! 床のシェーダーの登録名。月の光で照らし、大理石の画像を読む
	static constexpr const char* FLOOR_SHADER_KEY = "StageFloorShader";

private:
	//--------------------------------------------------------------
	//! @name 借りている部品
	//--------------------------------------------------------------
	//!@{

	CMeshRenderer* m_meshRenderer = nullptr;    //!< 床の円い板。持ち主は MeshManager

	//!@}
	//--------------------------------------------------------------
	//! @name 所有するリソース
	//--------------------------------------------------------------
	//!@{

	CTexture m_texture;    //!< 大理石の画像

	//!@}
};
