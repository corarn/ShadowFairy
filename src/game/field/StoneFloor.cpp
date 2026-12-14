//----------------------------------------------------------------------------
//! @file  StoneFloor.cpp
//! @brief 広場の大理石の床 StoneFloor の実装
//----------------------------------------------------------------------------
#include "StoneFloor.h"
#include <cassert>
#include "system/renderer.h"
#include "system/meshmanager.h"
#include "system/CShader.h"
#include "game/common/ShaderKeys.h"
#include "Field.h"

namespace
{
	//============================================================================
	//! @name 床の画像
	//============================================================================
	//!@{

	//! スクリプトで作った、つなぎ目なく並ぶ大理石の画像
	//! 暗い石畳では黒いプレイヤーが床に溶け込んで見えなかったため、明るい大理石にした
	//! PNG ではミップマップが作られず、遠くの模様がちらつくため、ミップマップ付きの BC1 の DDS にした
	constexpr const char* MARBLE_FLOOR_PATH = "assets/texture/field/marble_floor.dds";

	//!@}

}    // namespace

//----------------------------------------------------------------------------
//! 所有者のシーンを指定した生成
//----------------------------------------------------------------------------
StoneFloor::StoneFloor(SceneBase* scene)
	: GameObject(scene)
{
}

//----------------------------------------------------------------------------
//! 床の板と大理石の画像を用意し、上の面が y=0 に来る高さに置く
//----------------------------------------------------------------------------
void StoneFloor::Init()
{
	m_meshRenderer = MeshManager::getRenderer<CMeshRenderer>(Field::FLOOR_MESH_KEY);

	// 円柱のモデルは y=0 から上に伸びるため、上の面が y=0 に来るよう、厚みのぶん下げる
	m_srt.pos = Vector3(0.0f, -Field::FLOOR_THICKNESS, 0.0f);

	const bool isTextureLoaded = m_texture.Load(MARBLE_FLOOR_PATH);
	assert(isTextureLoaded);
}

//----------------------------------------------------------------------------
//! 何もしない。床は動かない
//----------------------------------------------------------------------------
void StoneFloor::Update(uint64_t /*deltaTimeMicroseconds*/)
{
}

//----------------------------------------------------------------------------
//! 床のシェーダーで、大理石の画像を敷いた床を描く
//----------------------------------------------------------------------------
void StoneFloor::Draw(uint64_t /*deltaTimeMicroseconds*/)
{
	if (m_meshRenderer == nullptr)
	{
		return;
	}

	ShaderManager::getShader<CShader>(FLOOR_SHADER_KEY)->SetGPU();
	m_texture.SetGPU();

	Matrix4x4 worldMatrix = m_srt.GetMatrix();
	Renderer::SetWorldMatrix(&worldMatrix);
	m_meshRenderer->Draw();

	// 元のシェーダーに戻さないと、この後に描く敵やプレイヤーまで、床のシェーダーで描かれる
	ShaderManager::getShader<CShader>(SHADER_3D_KEY)->SetGPU();
}

//----------------------------------------------------------------------------
//! 何もしない
//----------------------------------------------------------------------------
void StoneFloor::Dispose()
{
}
