#include "Field.h"
#include "system/renderer.h"
#include "system/meshmanager.h"

namespace
{
	constexpr float STAGE_SCALE        = 1.0f;   // 月の広場は 1単位＝1m で作られている
	constexpr float STAGE_FLOOR_HEIGHT = 0.0f;   // モデルの中での床の高さ。この分だけ下げて床を y=0 に合わせる
}

Field::Field(SceneBase* scene)
	: GameObject(scene)
{
}

void Field::Init()
{
	// 床が y=0 に来るように下げる（プレイヤーも敵も y=0 を地面として動いている）
	m_srt.pos   = Vector3(0.0f, -STAGE_FLOOR_HEIGHT * STAGE_SCALE, 0.0f);
	m_srt.rot   = Vector3(0.0f, 0.0f, 0.0f);
	m_srt.scale = Vector3(STAGE_SCALE, STAGE_SCALE, STAGE_SCALE);

	// PlayScene が MeshManager に預けたモデルを借りる
	m_meshRenderer = MeshManager::getRenderer<CMeshRenderer>(MESH_KEY);
}

void Field::Update(uint64_t deltaTimeMicroseconds)
{
	// 地面は動かない
}

void Field::Draw(uint64_t deltaTimeMicroseconds)
{
	// 借りそこねたら描かない（落ちるより原因を追いやすい）
	if (m_meshRenderer == nullptr)
	{
		return;
	}

	Matrix4x4 worldMatrix = m_srt.GetMatrix();
	Renderer::SetWorldMatrix(&worldMatrix);

	// マテリアルとテクスチャは CGmdlMeshRenderer::Draw が自分で設定する
	m_meshRenderer->Draw();
}

void Field::Dispose()
{
}