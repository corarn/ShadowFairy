#include "StoneFloor.h"
#include <cassert>
#include "system/renderer.h"
#include "system/meshmanager.h"
#include "system/CShader.h"
#include "game/common/ShaderKeys.h"
#include "Field.h"

namespace
{
	// スクリプトで作った、つなぎ目なく並ぶ大理石（暗い石畳だと黒いプレイヤーが床に溶けたので、明るい大理石にした）
	// PNG だとミップマップが作られず遠くの模様がちらつくので、ミップマップ付きの BC1 の DDS にした
	constexpr const char* MARBLE_FLOOR_PATH = "assets/texture/field/marble_floor.dds";
}

StoneFloor::StoneFloor(SceneBase* scene)
	: GameObject(scene)
{
}

void StoneFloor::Init()
{
	m_meshRenderer = MeshManager::getRenderer<CMeshRenderer>(Field::FLOOR_MESH_KEY);

	// 上の面が y=0 に来るように、厚みのぶん下げる（先生の円柱は y=0 から上に伸びる）
	m_srt.pos = Vector3(0.0f, -Field::FLOOR_THICKNESS, 0.0f);

	const bool isTextureLoaded = m_texture.Load(MARBLE_FLOOR_PATH);
	assert(isTextureLoaded);
}

void StoneFloor::Update(uint64_t /*deltaTimeMicroseconds*/)
{
	// 床は動かない
}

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

	ShaderManager::getShader<CShader>(SHADER_3D_KEY)->SetGPU();  // 戻さないと、このあとに描く敵やプレイヤーまで床のシェーダーで描かれる
}

void StoneFloor::Dispose()
{
}
